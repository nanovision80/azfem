// SPDX-License-Identifier: GPL-3.0-or-later

// Caso 6 da seção 7: o cabo coaxial com aço não linear no anel entre os condutores, resolvido
// pelos dois métodos (DESIGN, D36).

#include "exact_solutions.hpp"
#include "norms.hpp"
#include "structured_mesh.hpp"

#include "core/model/problem.hpp"
#include "core/post/fields.hpp"
#include "core/solve/magnetostatic.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

namespace {

// Com 300 A, H no anel vai de 4 800 a 9 500 A/m: o aço trabalha entre 1,6 T e 1,78 T, no joelho.
constexpr azfem::test::Coaxial cable{
    .inner = 0.005, .outer_start = 0.010, .outer_end = 0.015, .current = 300.0};

azfem::BhCurve steel() {
    return {.b = {0.0, 0.8, 1.2, 1.5, 1.8}, .h = {0.0, 120.0, 350.0, 1500.0, 11000.0}};
}

azfem::Problem nonlinear_coaxial_problem(azfem::NonlinearMethod method) {
    azfem::Problem problem;
    problem.depth = 1.0;
    problem.solver.nonlinear_method = method;
    problem.materials["air"] = {.magnetic = azfem::LinearMagnetic{.mu_r = 1.0}};
    problem.materials["steel"] = {.magnetic = steel()};
    problem.regions["inner"].material = "air";
    problem.regions["gap"].material = "steel";
    problem.regions["return"].material = "air";
    problem.regions["inner"].current_density =
        cable.current / (std::numbers::pi * cable.inner * cable.inner);
    problem.regions["return"].current_density =
        -cable.current / (std::numbers::pi * ((cable.outer_end * cable.outer_end) -
                                              (cable.outer_start * cable.outer_start)));
    problem.boundaries = {{.curves = {"rim"}, .potential = 0.0}};
    return problem;
}

} // namespace

TEST_CASE("caso 6: a tabela de referência é precisa", "[verification][case6]") {
    // A tabela contra outra regra, a do ponto médio com passo 20 vezes menor, num raio do meio do
    // anel. A regra do ponto médio não avalia B em r = b, onde o material muda. Com passo h, ela
    // erra cerca de h² (b − r) |d²B/dr²| / 24, perto de 10⁻¹⁴ Wb/m; a tolerância de 10⁻⁹ relativa,
    // cerca de 4·10⁻¹² Wb/m, cobre esse erro e o da tabela.
    const auto exact = azfem::test::nonlinear_coaxial(cable, steel());
    const azfem::Point middle{.x = 0.0075, .y = 0.0};
    constexpr int steps = 40000;
    const double step = (cable.outer_start - middle.x) / steps;
    double integral = 0.0;
    for (int k = 0; k < steps; ++k) {
        const azfem::Point sample{.x = middle.x + (step * (k + 0.5)), .y = 0.0};
        integral += step * azfem::test::nonlinear_coaxial_induction(exact, sample).y;
    }
    const double reference =
        azfem::test::coaxial_potential(cable, {.x = cable.outer_start, .y = 0.0}) + integral;
    CHECK(std::abs(azfem::test::nonlinear_coaxial_potential(exact, middle) - reference) <=
          1e-9 * std::abs(reference));
}

TEST_CASE("caso 6: o coaxial com aço converge com ordem 2 nos dois métodos",
          "[verification][case6]") {
    const auto exact = azfem::test::nonlinear_coaxial(cable, steel());
    for (const auto method :
         {azfem::NonlinearMethod::newton, azfem::NonlinearMethod::fixed_point}) {
        const auto problem = nonlinear_coaxial_problem(method);
        std::array<double, 4> potential_errors{};
        std::array<double, 4> induction_errors{};
        for (std::size_t level = 0; level < potential_errors.size(); ++level) {
            const std::size_t rings = std::size_t{2} << level;
            const auto mesh = azfem::test::disc_mesh(
                {{.region = "inner", .radius = cable.inner, .rings = rings},
                 {.region = "gap", .radius = cable.outer_start, .rings = rings},
                 {.region = "return", .radius = cable.outer_end, .rings = rings}},
                std::size_t{16} << level);
            const auto solution = azfem::solve_magnetostatic(problem, mesh);
            CHECK(solution.converged);
            potential_errors.at(level) =
                azfem::test::l2_error(mesh, solution.potential, [&exact](azfem::Point point) {
                    return azfem::test::nonlinear_coaxial_potential(exact, point);
                });
            induction_errors.at(level) = azfem::test::l2_error(
                mesh, azfem::flux_density(mesh, solution), [&exact](azfem::Point point) {
                    return azfem::test::nonlinear_coaxial_induction(exact, point);
                });
        }
        CHECK(azfem::test::observed_order(potential_errors.at(2), potential_errors.at(3)) >= 1.9);
        CHECK(azfem::test::observed_order(induction_errors.at(2), induction_errors.at(3)) >= 0.9);
    }
}

TEST_CASE("caso 6: Newton e ponto fixo chegam à mesma solução", "[verification][case6]") {
    // Critério do M3: diferença relativa abaixo de 1e-5 com tolerância 1e-8.
    const auto mesh =
        azfem::test::disc_mesh({{.region = "inner", .radius = cable.inner, .rings = 8},
                                {.region = "gap", .radius = cable.outer_start, .rings = 8},
                                {.region = "return", .radius = cable.outer_end, .rings = 8}},
                               64);
    auto problem = nonlinear_coaxial_problem(azfem::NonlinearMethod::newton);
    problem.solver.tolerance = 1e-8;
    const auto newton = azfem::solve_magnetostatic(problem, mesh);
    problem.solver.nonlinear_method = azfem::NonlinearMethod::fixed_point;
    const auto fixed_point = azfem::solve_magnetostatic(problem, mesh);
    REQUIRE(newton.converged);
    REQUIRE(fixed_point.converged);
    double difference = 0.0;
    double size = 0.0;
    for (std::size_t i = 0; i < newton.potential.size(); ++i) {
        const double delta = newton.potential.at(i) - fixed_point.potential.at(i);
        difference += delta * delta;
        size += newton.potential.at(i) * newton.potential.at(i);
    }
    CHECK(std::sqrt(difference / size) < 1e-5);
}
