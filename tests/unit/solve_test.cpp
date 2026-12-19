// SPDX-License-Identifier: GPL-3.0-or-later

// Montagem, condições de Dirichlet, solução direta e pós-processamento (DESIGN, 4.2, D8 e D30).

#include "structured_mesh.hpp"

#include "core/fem/reluctivity.hpp"
#include "core/model/constants.hpp"
#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/post/fields.hpp"
#include "core/solve/magnetostatic.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cstddef>
#include <string>

using azfem::test::square_mesh;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

// Um sistema pequeno e bem condicionado, resolvido por fatoração direta: o erro de arredondamento
// fica em algumas vezes 1e-16 vezes o número de condição, bem abaixo de 1e-12.
constexpr double tolerance = 1e-12;

// Quadrado unitário de ar, com fonte opcional e as condições dadas.
azfem::Problem square_problem(double current_density) {
    azfem::Problem problem;
    problem.depth = 1.0;
    problem.materials["air"] = {.magnetic = azfem::LinearMagnetic{.mu_r = 1.0}};
    problem.regions["square"].material = "air";
    if (current_density != 0.0) {
        problem.regions["square"].current_density = current_density;
    }
    return problem;
}

} // namespace

TEST_CASE("um potencial linear é reproduzido exatamente", "[solve]") {
    // A = c·y satisfaz −∇²A = 0, vale 0 embaixo e c em cima, e tem ∂A/∂n = 0 nas laterais,
    // que ficam com a condição natural. O P1 representa A exatamente.
    constexpr double slope = 0.3;
    auto problem = square_problem(0.0);
    problem.boundaries = {{.curves = {"bottom"}, .potential = 0.0},
                          {.curves = {"top"}, .potential = slope}};
    const auto mesh = square_mesh(1.0, 4);
    const auto solution = azfem::solve_magnetostatic(problem, mesh);
    REQUIRE(solution.potential.size() == mesh.nodes.size());
    for (std::size_t i = 0; i < mesh.nodes.size(); ++i) {
        CHECK_THAT(solution.potential.at(i), WithinAbs(slope * mesh.nodes.at(i).y, tolerance));
    }

    // B = (∂A/∂y, −∂A/∂x) = (c, 0) em todo triângulo.
    for (const auto& induction : azfem::flux_density(mesh, solution)) {
        CHECK_THAT(induction.x, WithinRel(slope, tolerance));
        CHECK_THAT(induction.y, WithinAbs(0.0, tolerance));
    }

    // W = profundidade · ½ ν c² · área.
    const double expected = 0.5 * slope * slope / azfem::vacuum_permeability;
    CHECK_THAT(azfem::magnetic_energy(problem, mesh, solution), WithinRel(expected, tolerance));
}

TEST_CASE("com fonte e potencial nulo no contorno, A é positivo por dentro", "[solve]") {
    // Princípio do máximo: com J > 0 e triângulos retângulos, nenhum nó fica abaixo da borda.
    auto problem = square_problem(1e6);
    problem.boundaries = {{.curves = {"bottom", "right", "top", "left"}, .potential = 0.0}};
    const auto mesh = square_mesh(1.0, 8);
    const auto solution = azfem::solve_magnetostatic(problem, mesh);
    CHECK(std::ranges::all_of(solution.potential, [](double value) { return value >= 0.0; }));
    CHECK(std::ranges::max(solution.potential) > 0.0);
}

TEST_CASE("material com curva B-H é recusado até o M3", "[solve]") {
    auto problem = square_problem(0.0);
    problem.materials["air"] = {.magnetic = azfem::BhCurve{.b = {0.0, 1.0}, .h = {0.0, 100.0}}};
    problem.boundaries = {{.curves = {"bottom"}, .potential = 0.0}};
    CHECK_THROWS_AS((void)azfem::solve_magnetostatic(problem, square_mesh(1.0, 2)),
                    azfem::UnsupportedMaterial);
}

TEST_CASE("curva de contorno fora da malha é erro", "[solve]") {
    auto problem = square_problem(0.0);
    problem.boundaries = {{.curves = {"missing"}, .potential = 0.0}};
    CHECK_THROWS_AS((void)azfem::solve_magnetostatic(problem, square_mesh(1.0, 2)),
                    azfem::SolveError);
}

TEST_CASE("nó com potenciais de contorno diferentes é erro", "[solve]") {
    // As curvas "bottom" e "left" dividem o canto (0, 0).
    auto problem = square_problem(0.0);
    problem.boundaries = {{.curves = {"bottom"}, .potential = 0.0},
                          {.curves = {"left"}, .potential = 1.0}};
    CHECK_THROWS_AS((void)azfem::solve_magnetostatic(problem, square_mesh(1.0, 2)),
                    azfem::SolveError);
}

TEST_CASE("condições diferentes com o mesmo potencial podem dividir um nó", "[solve]") {
    // O contorno dividido em dois grupos, ambos com A = 0, equivale a um grupo só (DESIGN, D32).
    auto split = square_problem(1e6);
    split.boundaries = {{.curves = {"bottom", "right"}, .potential = 0.0},
                        {.curves = {"top", "left"}, .potential = 0.0}};
    auto single = square_problem(1e6);
    single.boundaries = {{.curves = {"bottom", "right", "top", "left"}, .potential = 0.0}};
    const auto mesh = square_mesh(1.0, 4);
    const auto expected = azfem::solve_magnetostatic(single, mesh);
    const auto solution = azfem::solve_magnetostatic(split, mesh);
    const double scale = std::ranges::max(expected.potential);
    for (std::size_t i = 0; i < mesh.nodes.size(); ++i) {
        CHECK_THAT(solution.potential.at(i),
                   WithinAbs(expected.potential.at(i), tolerance * scale));
    }
}

TEST_CASE("parte do domínio sem potencial fixado é erro", "[solve]") {
    // Um triângulo solto, longe do quadrado, não encosta em nenhuma condição de Dirichlet.
    auto problem = square_problem(1e6);
    problem.boundaries = {{.curves = {"bottom"}, .potential = 0.0}};
    auto mesh = square_mesh(1.0, 2);
    const auto first = mesh.nodes.size();
    mesh.nodes.push_back({.x = 5.0, .y = 5.0});
    mesh.nodes.push_back({.x = 6.0, .y = 5.0});
    mesh.nodes.push_back({.x = 5.0, .y = 6.0});
    mesh.triangles.push_back({first, first + 1, first + 2});
    mesh.triangle_regions.push_back(0);
    CHECK_THROWS_AS((void)azfem::solve_magnetostatic(problem, mesh), azfem::SolveError);
}
