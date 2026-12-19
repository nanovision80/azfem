// SPDX-License-Identifier: GPL-3.0-or-later

// Caso 1 da seção 7: barra quadrada com J uniforme e A = 0 no contorno, em malhas estruturadas
// com refino exato (DESIGN, D27).

#include "exact_solutions.hpp"
#include "norms.hpp"
#include "structured_mesh.hpp"

#include "core/model/problem.hpp"
#include "core/solve/magnetostatic.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>

namespace {

// Barra de 1 m com 1 A/mm²; a série soma os termos ímpares até 401.
constexpr azfem::test::SquareBar bar{.side = 1.0, .current_density = 1e6, .last_term = 401};

azfem::Problem square_bar() {
    azfem::Problem problem;
    problem.depth = 1.0;
    problem.materials["air"] = {.magnetic = azfem::LinearMagnetic{.mu_r = 1.0}};
    problem.regions["square"].material = "air";
    problem.regions["square"].current_density = bar.current_density;
    problem.boundaries = {{.curves = {"bottom", "right", "top", "left"}, .potential = 0.0}};
    return problem;
}

} // namespace

TEST_CASE("caso 1: a barra quadrada converge com ordem 2 em L2", "[verification][case1]") {
    const auto problem = square_bar();
    const auto exact = [](azfem::Point point) {
        return azfem::test::square_bar_potential(bar, point);
    };
    std::array<double, 4> errors{};
    for (std::size_t level = 0; level < errors.size(); ++level) {
        const auto mesh = azfem::test::square_mesh(bar.side, std::size_t{8} << level);
        const auto solution = azfem::solve_magnetostatic(problem, mesh);
        errors.at(level) = azfem::test::l2_error(mesh, solution.potential, exact);
    }
    // A série tem de errar bem menos que a malha mais fina, para não contaminar a ordem.
    CHECK(azfem::test::square_bar_truncation(bar) <= errors.back() / 100.0);
    CHECK(azfem::test::observed_order(errors.at(0), errors.at(1)) > 0.0);
    CHECK(azfem::test::observed_order(errors.at(1), errors.at(2)) > 0.0);
    CHECK(azfem::test::observed_order(errors.at(2), errors.at(3)) >= 1.9);
}
