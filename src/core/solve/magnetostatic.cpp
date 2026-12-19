// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/solve/magnetostatic.hpp"

#include "core/fem/reluctivity.hpp"
#include "core/fem/triangle_p1.hpp"
#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/model/solution.hpp"

#include <Eigen/Sparse>
#include <Eigen/SparseCholesky>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

namespace azfem {

namespace {

// Um pivô da fatoração abaixo desta fração do maior indica sistema singular. Com Dirichlet, a
// matriz é simétrica positiva definida e seu número de condição cresce como 1/h², ficando longe
// de 10¹² nas malhas 2D; já uma parte sem potencial fixado deixa pivôs da ordem do arredondamento,
// cerca de 10⁻¹⁶ do maior.
constexpr double singular_pivot = 1e-12;

// Dois potenciais impostos ao mesmo nó são iguais se diferirem em até 10⁻¹² do maior valor
// absoluto: a conversão de unidade erra no máximo 1 ulp, e qualquer diferença com sentido físico
// fica muito acima disso (DESIGN, D32).
constexpr double same_potential = 1e-12;

// Potencial imposto em cada nó pelas condições de Dirichlet.
std::vector<std::optional<double>> fixed_nodes(const Problem& problem, const Mesh& mesh) {
    std::vector<std::optional<double>> fixed(mesh.nodes.size());
    for (const auto& condition : problem.boundaries) {
        for (const auto& curve : condition.curves) {
            const auto nodes = mesh.curve_nodes.find(curve);
            if (nodes == mesh.curve_nodes.end() || nodes->second.empty()) {
                throw SolveError("a curva \"" + curve +
                                 "\" tem condição de contorno, mas não faz parte da malha");
            }
            for (const auto node : nodes->second) {
                auto& entry = fixed.at(node);
                // Um nó comum a duas condições, como o canto entre duas curvas, só é aceito se
                // os potenciais forem iguais.
                if (entry.has_value() &&
                    std::abs(*entry - condition.potential) >
                        same_potential *
                            std::max(std::abs(*entry), std::abs(condition.potential))) {
                    throw SolveError(
                        "a curva \"" + curve +
                        "\" divide um ponto com outra condição de potencial diferente");
                }
                entry = condition.potential;
            }
        }
    }
    return fixed;
}

} // namespace

Solution solve_magnetostatic(const Problem& problem, const Mesh& mesh) {
    std::vector<double> region_reluctivity;
    std::vector<double> region_current;
    for (const auto& region : mesh.regions) {
        region_reluctivity.push_back(reluctivity(problem, region));
        region_current.push_back(problem.regions.at(region).current_density.value_or(0.0));
    }
    const auto fixed = fixed_nodes(problem, mesh);

    // Numeração das incógnitas: só os nós livres.
    std::vector<Eigen::Index> unknown(mesh.nodes.size(), -1);
    Eigen::Index unknowns = 0;
    for (std::size_t node = 0; node < mesh.nodes.size(); ++node) {
        if (!fixed.at(node).has_value()) {
            unknown.at(node) = unknowns++;
        }
    }

    // K_ff A_f = f_f − K_fd A_d: as linhas dos nós fixos saem, e suas colunas passam para o lado
    // direito. A matriz continua simétrica (DESIGN, 4.2).
    std::vector<Eigen::Triplet<double>> entries;
    Eigen::VectorXd right_side = Eigen::VectorXd::Zero(unknowns);
    for (std::size_t triangle = 0; triangle < mesh.triangles.size(); ++triangle) {
        const auto region = mesh.triangle_regions.at(triangle);
        const auto element = triangle_p1(vertices(mesh, triangle));
        const auto matrix = stiffness(element, region_reluctivity.at(region));
        const auto vector = load(element, region_current.at(region));
        const auto& nodes = mesh.triangles.at(triangle);
        for (std::size_t i = 0; i < 3; ++i) {
            const auto row = unknown.at(nodes.at(i));
            if (row < 0) {
                continue;
            }
            right_side(row) += vector.at(i);
            for (std::size_t j = 0; j < 3; ++j) {
                const auto& column_node = fixed.at(nodes.at(j));
                if (column_node.has_value()) {
                    right_side(row) -= matrix.at(i).at(j) * *column_node;
                } else {
                    entries.emplace_back(row, unknown.at(nodes.at(j)), matrix.at(i).at(j));
                }
            }
        }
    }

    Eigen::VectorXd free_potential = Eigen::VectorXd::Zero(unknowns);
    if (unknowns > 0) {
        Eigen::SparseMatrix<double> system(unknowns, unknowns);
        system.setFromTriplets(entries.begin(), entries.end());
        const Eigen::SimplicialLDLT<Eigen::SparseMatrix<double>> factorization(system);
        const auto pivots = factorization.vectorD();
        if (factorization.info() != Eigen::Success ||
            pivots.minCoeff() <= singular_pivot * pivots.cwiseAbs().maxCoeff()) {
            throw SolveError("o potencial não está fixado em alguma parte do domínio");
        }
        free_potential = factorization.solve(right_side);
    }

    Solution solution;
    solution.potential.reserve(mesh.nodes.size());
    for (std::size_t node = 0; node < mesh.nodes.size(); ++node) {
        const auto& entry = fixed.at(node);
        solution.potential.push_back(entry.has_value() ? *entry : free_potential(unknown.at(node)));
    }
    return solution;
}

} // namespace azfem
