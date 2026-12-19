// SPDX-License-Identifier: GPL-3.0-or-later

// Malha do exemplo pelo Gmsh (DESIGN, D7): áreas, orientação, curvas e conformidade.

#include "example.hpp"

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "io_json/io_json.hpp"
#include "mesher_gmsh/mesh_problem.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

using azfem::test::example_text;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

double signed_area(const azfem::Mesh& mesh, const std::array<std::size_t, 3>& triangle) {
    const auto& first = mesh.nodes.at(triangle.at(0));
    const auto& second = mesh.nodes.at(triangle.at(1));
    const auto& third = mesh.nodes.at(triangle.at(2));
    return (((second.x - first.x) * (third.y - first.y)) -
            ((third.x - first.x) * (second.y - first.y))) /
           2.0;
}

// Quantos triângulos usam cada aresta.
std::map<std::pair<std::size_t, std::size_t>, int> edge_uses(const azfem::Mesh& mesh) {
    std::map<std::pair<std::size_t, std::size_t>, int> uses;
    for (const auto& triangle : mesh.triangles) {
        for (std::size_t i = 0; i < 3; ++i) {
            ++uses[std::minmax(triangle.at(i), triangle.at((i + 1) % 3))];
        }
    }
    return uses;
}

const azfem::Mesh& example_mesh() {
    static const azfem::Mesh mesh = azfem::mesh_problem(azfem::read_problem(example_text()));
    return mesh;
}

} // namespace

TEST_CASE("a malha cobre cada região com a área exata", "[mesher]") {
    const auto& mesh = example_mesh();
    REQUIRE(mesh.triangle_regions.size() == mesh.triangles.size());
    std::map<std::string, double> area;
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        area[mesh.regions.at(mesh.triangle_regions.at(i))] +=
            signed_area(mesh, mesh.triangles.at(i));
    }
    // Regiões poligonais são cobertas sem erro geométrico: sobra o arredondamento da soma de
    // alguns milhares de áreas, abaixo de 1e-12 relativo.
    CHECK_THAT(area["box"], WithinRel((0.06 * 0.06) - (0.02 * 0.02), 1e-12));
    CHECK_THAT(area["bar"], WithinRel(0.02 * 0.02, 1e-12));
}

TEST_CASE("os triângulos estão no sentido anti-horário", "[mesher]") {
    const auto& mesh = example_mesh();
    CHECK(std::ranges::all_of(mesh.triangles, [&mesh](const auto& triangle) {
        return signed_area(mesh, triangle) > 0.0;
    }));
}

TEST_CASE("os nós de cada curva ficam sobre ela, com as extremidades", "[mesher]") {
    const auto& mesh = example_mesh();
    const auto& bottom = mesh.curve_nodes.at("c1"); // de (0, 0) a (60, 0) mm
    REQUIRE(bottom.size() >= 2);
    // 1e-12 da dimensão da peça: o Gmsh calcula a posição dos nós de borda por interpolação.
    for (const auto node : bottom) {
        CHECK_THAT(mesh.nodes.at(node).y, WithinAbs(0.0, 1e-12 * 0.06));
    }
    const auto [left, right] = std::ranges::minmax(
        bottom, {}, [&mesh](std::size_t node) { return mesh.nodes.at(node).x; });
    CHECK_THAT(mesh.nodes.at(left).x, WithinAbs(0.0, 1e-12 * 0.06));
    CHECK_THAT(mesh.nodes.at(right).x, WithinRel(0.06, 1e-12));
}

TEST_CASE("a malha é conforme: cada aresta interna é de dois triângulos", "[mesher]") {
    const auto& mesh = example_mesh();
    // Arestas usadas uma vez só podem estar no contorno externo, o quadrado de 60 mm.
    const auto on_outer_boundary = [&mesh](std::size_t node) {
        const auto& point = mesh.nodes.at(node);
        const double margin = 1e-12 * 0.06;
        return std::abs(point.x) < margin || std::abs(point.y) < margin ||
               std::abs(point.x - 0.06) < margin || std::abs(point.y - 0.06) < margin;
    };
    for (const auto& [edge, count] : edge_uses(mesh)) {
        CHECK(count <= 2);
        if (count == 1) {
            CHECK(on_outer_boundary(edge.first));
            CHECK(on_outer_boundary(edge.second));
        }
    }
}

TEST_CASE("gerar a malha duas vezes dá o mesmo resultado", "[mesher]") {
    const auto again = azfem::mesh_problem(azfem::read_problem(example_text()));
    CHECK(again.nodes.size() == example_mesh().nodes.size());
    CHECK(again.triangles == example_mesh().triangles);
}
