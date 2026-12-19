// SPDX-License-Identifier: GPL-3.0-or-later

// Gera as entradas do GetDP para a referência do caso 4 (DESIGN, D34), a partir do exemplo do
// formato: a malha do nosso malhador, no formato MSH 2.2, e os dados do problema, com a curva B-H
// da D33 numa tabela densa. Escreve só na saída padrão. O passo a passo está em case4/README.md:
//   case4_export mesh > case4/case4.msh
//   case4_export data > case4/case4_data.pro

#include "example_problem.hpp"

#include "core/fem/bh_interpolation.hpp"
#include "core/fem/material.hpp"
#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "io_json/io_json.hpp"
#include "mesher_gmsh/mesh_problem.hpp"

#include <cstddef>
#include <format>
#include <iostream>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr int exit_usage = 2;

// Passo da tabela B-H, em T. Entre os pontos, o GetDP interpola linearmente, com erro de segunda
// ordem no passo: no caso 4, a energia do GetDP difere da do AZFEM 2·10⁻⁵ relativo com este passo
// e 2·10⁻⁷ com um passo dez vezes menor, medido em 19/12/2026.
constexpr double table_step = 1e-3;

// Fim da tabela, em T, acima do B máximo do caso 4 (1,93 T). Além dele, o GetDP extrapola
// linearmente, o que só afeta as iterações intermediárias.
constexpr std::size_t table_points = 2501;

// Tags físicas da malha: as regiões na ordem de Mesh::regions, a partir de 1, e depois os nós com
// potencial imposto.
std::size_t region_tag(std::size_t region) { return region + 1; }

std::size_t dirichlet_tag(const azfem::Mesh& mesh) { return mesh.regions.size() + 1; }

// O GetDP recebe um só grupo de nós com potencial imposto, então todas as condições precisam ter
// o mesmo valor.
double dirichlet_potential(const azfem::Problem& problem) {
    if (problem.boundaries.empty()) {
        throw std::invalid_argument("o problema não tem condição de contorno");
    }
    const double potential = problem.boundaries.front().potential;
    for (const auto& boundary : problem.boundaries) {
        if (boundary.potential != potential) {
            throw std::invalid_argument("as condições de contorno têm valores diferentes");
        }
    }
    return potential;
}

void write_mesh(const azfem::Problem& problem, const azfem::Mesh& mesh) {
    std::set<std::size_t> fixed;
    for (const auto& boundary : problem.boundaries) {
        for (const auto& curve : boundary.curves) {
            const auto& nodes = mesh.curve_nodes.at(curve);
            fixed.insert(nodes.begin(), nodes.end());
        }
    }
    const std::size_t fixed_tag = dirichlet_tag(mesh);

    std::cout << "$MeshFormat\n2.2 0 8\n$EndMeshFormat\n";
    std::cout << "$PhysicalNames\n" << (mesh.regions.size() + 1) << '\n';
    for (std::size_t region = 0; region < mesh.regions.size(); ++region) {
        std::cout << std::format("2 {} \"{}\"\n", region_tag(region), mesh.regions.at(region));
    }
    std::cout << std::format("0 {} \"dirichlet\"\n", fixed_tag);
    std::cout << "$EndPhysicalNames\n";

    std::cout << "$Nodes\n" << mesh.nodes.size() << '\n';
    for (std::size_t node = 0; node < mesh.nodes.size(); ++node) {
        std::cout << std::format("{} {:.17g} {:.17g} 0\n", node + 1, mesh.nodes.at(node).x,
                                 mesh.nodes.at(node).y);
    }
    std::cout << "$EndNodes\n";

    // Um ponto (tipo 15) em cada nó com potencial imposto e os triângulos (tipo 2), com a tag
    // física repetida como tag elementar.
    std::cout << "$Elements\n" << (fixed.size() + mesh.triangles.size()) << '\n';
    std::size_t element = 0;
    for (const auto node : fixed) {
        std::cout << std::format("{} 15 2 {} {} {}\n", ++element, fixed_tag, fixed_tag, node + 1);
    }
    for (std::size_t triangle = 0; triangle < mesh.triangles.size(); ++triangle) {
        const auto& nodes = mesh.triangles.at(triangle);
        const std::size_t tag = region_tag(mesh.triangle_regions.at(triangle));
        std::cout << std::format("{} 2 2 {} {} {} {} {}\n", ++element, tag, tag, nodes.at(0) + 1,
                                 nodes.at(1) + 1, nodes.at(2) + 1);
    }
    std::cout << "$EndElements\n";
}

// ν em função de B², para que a tangente do GetDP, ν I + 2 dν/d(B²) B ⊗ B (DESIGN, 4.2), não
// divida por |B|. Em B = 0, ν é a inclinação inicial da curva.
void write_reluctivity_table(const std::string& name, const azfem::BhInterpolation& curve) {
    std::cout << name << "() = {\n";
    for (std::size_t point = 0; point < table_points; ++point) {
        const double induction = table_step * static_cast<double>(point);
        const double reluctivity = point == 0 ? azfem::differential_reluctivity(curve, 0.0)
                                              : azfem::field_strength(curve, induction) / induction;
        std::cout << std::format("  {:.17g}, {:.17g}{}\n", induction * induction, reluctivity,
                                 point + 1 < table_points ? "," : "");
    }
    std::cout << "};\n";
}

// w(B) = ∫₀ᴮ H db por Simpson em cada passo. A curva é cúbica entre os pontos dados (D33), e
// Simpson integra cúbicas exatamente: o valor não depende de azfem::energy_density, que fica
// conferida pela comparação.
void write_energy_table(const std::string& name, const azfem::BhInterpolation& curve) {
    std::cout << name << "() = {\n";
    double energy = 0.0;
    for (std::size_t point = 0; point < table_points; ++point) {
        const double induction = table_step * static_cast<double>(point);
        if (point > 0) {
            const double start = induction - table_step;
            energy += table_step / 6.0 *
                      (azfem::field_strength(curve, start) +
                       (4.0 * azfem::field_strength(curve, start + (table_step / 2.0))) +
                       azfem::field_strength(curve, induction));
        }
        std::cout << std::format("  {:.17g}, {:.17g}{}\n", induction, energy,
                                 point + 1 < table_points ? "," : "");
    }
    std::cout << "};\n";
}

std::string group_list(const std::vector<std::string>& regions) {
    std::string list;
    for (const auto& region : regions) {
        list += (list.empty() ? "" : ", ") + region;
    }
    return "Region[{" + list + "}]";
}

void write_data(const azfem::Problem& problem, const azfem::Mesh& mesh) {
    std::cout << "// SPDX-License-Identifier: GPL-3.0-or-later\n\n"
                 "// Gerado por case4_export a partir de "
                 "format/examples/conductor_in_steel_box.json.\n"
                 "// Não edite: rode o programa de novo (README.md).\n\n";
    std::cout << std::format("depth = {:.17g}; // m\n", problem.depth);
    std::cout << std::format("dirichlet_potential = {:.17g}; // Wb/m\n\n",
                             dirichlet_potential(problem));

    std::vector<std::string> nonlinear;
    std::vector<std::string> sources;
    std::cout << "Group {\n";
    for (std::size_t region = 0; region < mesh.regions.size(); ++region) {
        const auto& name = mesh.regions.at(region);
        std::cout << std::format("  {} = Region[{}];\n", name, region_tag(region));
        const auto model = azfem::region_model(problem, name);
        if (model.curve.has_value()) {
            nonlinear.push_back(name);
        }
        if (model.current_density != 0.0) {
            sources.push_back(name);
        }
    }
    std::cout << std::format("  dirichlet = Region[{}];\n", dirichlet_tag(mesh));
    std::cout << "  Domain = " << group_list(mesh.regions) << ";\n";
    std::cout << "  NonLinear = " << group_list(nonlinear) << ";\n";
    std::cout << "  Source = " << group_list(sources) << ";\n";
    std::cout << "}\n\n";

    for (const auto& name : mesh.regions) {
        const auto model = azfem::region_model(problem, name);
        if (model.curve.has_value()) {
            write_reluctivity_table("nu_table_" + name, model.curve.value());
            write_energy_table("w_table_" + name, model.curve.value());
            std::cout << '\n';
        }
    }

    std::cout << "Function {\n";
    for (const auto& name : mesh.regions) {
        const auto model = azfem::region_model(problem, name);
        if (model.magnet) {
            throw std::invalid_argument("ímãs não fazem parte do caso 4");
        }
        if (model.curve.has_value()) {
            std::cout << std::format(
                "  nu[{0}] = InterpolationLinear[SquNorm[$1]]{{ nu_table_{0}() }};\n"
                "  dnudb2[{0}] = dInterpolationLinear[SquNorm[$1]]{{ nu_table_{0}() }};\n"
                "  w[{0}] = InterpolationLinear[Norm[$1]]{{ w_table_{0}() }};\n",
                name);
        } else {
            std::cout << std::format("  nu[{0}] = {1:.17g};\n"
                                     "  w[{0}] = 0.5 * {1:.17g} * SquNorm[$1];\n",
                                     name, model.reluctivity);
        }
        if (model.current_density != 0.0) {
            std::cout << std::format("  js[{}] = Vector[0, 0, {:.17g}];\n", name,
                                     model.current_density);
        }
    }
    std::cout << "}\n";
}

} // namespace

// Uma exceção aqui indica entrada fora do caso 4 ou erro de programação: o término com a mensagem
// padrão basta para um programa rodado à mão.
// NOLINTNEXTLINE(bugprone-exception-escape)
int main(int argc, char** argv) {
    const std::span raw_arguments(argv, static_cast<std::size_t>(argc));
    const std::vector<std::string_view> arguments(raw_arguments.begin(), raw_arguments.end());
    if (arguments.size() != 2 || (arguments.at(1) != "mesh" && arguments.at(1) != "data")) {
        std::cerr << "uso: case4_export mesh|data\n";
        return exit_usage;
    }
    const auto problem = azfem::read_problem(azfem::embedded::example_problem);
    const auto mesh = azfem::mesh_problem(problem);
    if (arguments.at(1) == "mesh") {
        write_mesh(problem, mesh);
    } else {
        write_data(problem, mesh);
    }
    return 0;
}
