// SPDX-License-Identifier: GPL-3.0-or-later

// Montagem, condições de Dirichlet, solução direta e pós-processamento (DESIGN, 4.2, D8 e D30).

#include "structured_mesh.hpp"

#include "core/fem/bh_interpolation.hpp"
#include "core/fem/material.hpp"
#include "core/model/constants.hpp"
#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/post/fields.hpp"
#include "core/solve/magnetostatic.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <vector>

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

// O aço do exemplo do formato: satura entre 1,5 T e 1,8 T.
azfem::BhCurve steel_curve() {
    return {.b = {0.0, 0.8, 1.2, 1.5, 1.8}, .h = {0.0, 120.0, 350.0, 1500.0, 11000.0}};
}

// Quadrado com triângulos alternados de aço e de ímã, para exercitar os dois termos novos.
struct SteelAndMagnet {
    azfem::Problem problem;
    azfem::Mesh mesh;
};

SteelAndMagnet steel_and_magnet() {
    SteelAndMagnet result;
    result.problem.depth = 1.0;
    result.problem.materials["steel"] = {.magnetic = steel_curve()};
    result.problem.materials["ndfeb"] = {.magnetic = azfem::Magnet{.remanence = 1.2, .mu_r = 1.05}};
    result.problem.regions["steel"].material = "steel";
    result.problem.regions["steel"].current_density = 2e6;
    result.problem.regions["magnet"].material = "ndfeb";
    result.problem.regions["magnet"].magnetization_direction = std::numbers::pi / 3.0;
    result.mesh = square_mesh(0.01, 4);
    result.mesh.regions = {"steel", "magnet"};
    for (std::size_t i = 0; i < result.mesh.triangle_regions.size(); ++i) {
        result.mesh.triangle_regions.at(i) = i % 2;
    }
    return result;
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

TEST_CASE("um problema linear converge em uma iteração, nos dois métodos", "[solve]") {
    for (const auto method :
         {azfem::NonlinearMethod::newton, azfem::NonlinearMethod::fixed_point}) {
        auto problem = square_problem(1e6);
        problem.solver.nonlinear_method = method;
        problem.boundaries = {{.curves = {"bottom", "right", "top", "left"}, .potential = 0.0}};
        const auto solution = azfem::solve_magnetostatic(problem, square_mesh(1.0, 4));
        CHECK(solution.converged);
        CHECK(solution.residual_history.size() == 2);
    }
}

TEST_CASE("a matriz tangente confere com diferenças finitas do resíduo", "[solve][tangent]") {
    // D37: diferenças centrais com passo de 10⁻⁶ relativo; o erro esperado fica perto de 10⁻¹⁰.
    const auto [problem, mesh] = steel_and_magnet();
    std::vector<double> potential;
    std::vector<double> direction;
    for (std::size_t i = 0; i < mesh.nodes.size(); ++i) {
        const auto& node = mesh.nodes.at(i);
        // ∇A de cerca de 1,6 T, com variação para que cada triângulo caia num ponto da curva.
        potential.push_back((1.6 * node.y) + (0.004 * std::sin(400.0 * node.x)));
        direction.push_back(1e-2 * std::sin(1.0 + static_cast<double>(i)));
    }
    constexpr double step = 1e-6;
    std::vector<double> forward = potential;
    std::vector<double> backward = potential;
    for (std::size_t i = 0; i < potential.size(); ++i) {
        forward.at(i) += step * direction.at(i);
        backward.at(i) -= step * direction.at(i);
    }
    const auto plus = azfem::magnetostatic_residual(problem, mesh, forward);
    const auto minus = azfem::magnetostatic_residual(problem, mesh, backward);
    const auto product = azfem::tangent_product(problem, mesh, potential, direction);
    double difference = 0.0;
    double size = 0.0;
    for (std::size_t i = 0; i < product.size(); ++i) {
        // K = −∂r/∂A, então K v ≈ −(r(A + εv) − r(A − εv)) / (2ε).
        const double centered = -(plus.at(i) - minus.at(i)) / (2.0 * step);
        difference += (centered - product.at(i)) * (centered - product.at(i));
        size += product.at(i) * product.at(i);
    }
    CHECK(std::sqrt(difference) <= 1e-6 * std::sqrt(size));
}

TEST_CASE("não convergir é um estado do resultado, e não um erro", "[solve]") {
    auto problem = square_problem(0.0);
    problem.materials["air"] = {.magnetic = steel_curve()};
    problem.regions["square"].current_density = 5e8; // satura o aço com folga
    problem.solver.max_iterations = 1;
    problem.boundaries = {{.curves = {"bottom", "right", "top", "left"}, .potential = 0.0}};
    azfem::Solution solution;
    REQUIRE_NOTHROW(solution = azfem::solve_magnetostatic(problem, square_mesh(0.01, 4)));
    CHECK_FALSE(solution.converged);
    CHECK(solution.residual_history.size() == 2);
}

TEST_CASE("a energia com curva B-H é a integral de H", "[solve][energy]") {
    // A = c·y dá B uniforme de c em todo o quadrado, em qualquer material: W = área · w(c).
    constexpr double slope = 1.6;
    auto problem = square_problem(0.0);
    problem.materials["air"] = {.magnetic = steel_curve()};
    problem.boundaries = {{.curves = {"bottom"}, .potential = 0.0},
                          {.curves = {"top"}, .potential = slope}};
    const auto mesh = square_mesh(1.0, 4);
    const auto solution = azfem::solve_magnetostatic(problem, mesh);
    REQUIRE(solution.converged);
    const double expected = azfem::energy_density(azfem::interpolate(steel_curve()), slope);
    // A tolerância de 10⁻⁸ do solver deixa um erro relativo dessa ordem em B e na energia.
    CHECK_THAT(azfem::magnetic_energy(problem, mesh, solution), WithinRel(expected, 1e-7));
}

TEST_CASE("a energia de problemas com ímã é recusada no M3", "[solve][energy]") {
    const auto [problem, mesh] = steel_and_magnet();
    azfem::Solution solution;
    solution.potential.assign(mesh.nodes.size(), 0.0);
    CHECK_THROWS_AS((void)azfem::magnetic_energy(problem, mesh, solution),
                    azfem::UnsupportedMaterial);
}
