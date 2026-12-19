// SPDX-License-Identifier: GPL-3.0-or-later

// Caso 2 da seção 7: condutor cilíndrico com retorno coaxial, em malhas estruturadas com os nós
// sobre os círculos (DESIGN, D27).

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

constexpr azfem::test::Coaxial cable{
    .inner = 0.005, .outer_start = 0.010, .outer_end = 0.015, .current = 100.0};

azfem::Problem coaxial_problem() {
    azfem::Problem problem;
    problem.depth = 1.0; // a energia sai por metro, como a analítica
    problem.materials["air"] = {.magnetic = azfem::LinearMagnetic{.mu_r = 1.0}};
    for (const auto* region : {"inner", "gap", "return"}) {
        problem.regions[region].material = "air";
    }
    problem.regions["inner"].current_density =
        cable.current / (std::numbers::pi * cable.inner * cable.inner);
    problem.regions["return"].current_density =
        -cable.current / (std::numbers::pi * ((cable.outer_end * cable.outer_end) -
                                              (cable.outer_start * cable.outer_start)));
    problem.boundaries = {{.curves = {"rim"}, .potential = 0.0}};
    return problem;
}

} // namespace

TEST_CASE("caso 2: o cabo coaxial converge em A, B e energia", "[verification][case2]") {
    const auto problem = coaxial_problem();
    const double exact_energy = azfem::test::coaxial_energy(cable);
    std::array<double, 4> potential_errors{};
    std::array<double, 4> induction_errors{};
    std::array<double, 4> energy_errors{};
    for (std::size_t level = 0; level < potential_errors.size(); ++level) {
        const std::size_t rings = std::size_t{2} << level;
        const auto mesh = azfem::test::disc_mesh(
            {{.region = "inner", .radius = cable.inner, .rings = rings},
             {.region = "gap", .radius = cable.outer_start, .rings = rings},
             {.region = "return", .radius = cable.outer_end, .rings = rings}},
            std::size_t{16} << level);
        const auto solution = azfem::solve_magnetostatic(problem, mesh);
        potential_errors.at(level) =
            azfem::test::l2_error(mesh, solution.potential, [](azfem::Point point) {
                return azfem::test::coaxial_potential(cable, point);
            });
        induction_errors.at(level) = azfem::test::l2_error(
            mesh, azfem::flux_density(mesh, solution),
            [](azfem::Point point) { return azfem::test::coaxial_induction(cable, point); });
        energy_errors.at(level) =
            std::abs(azfem::magnetic_energy(problem, mesh, solution) - exact_energy) / exact_energy;
    }
    CHECK(azfem::test::observed_order(potential_errors.at(2), potential_errors.at(3)) >= 1.9);
    CHECK(azfem::test::observed_order(induction_errors.at(2), induction_errors.at(3)) >= 0.9);
    CHECK(azfem::test::observed_order(energy_errors.at(2), energy_errors.at(3)) >= 1.9);
}
