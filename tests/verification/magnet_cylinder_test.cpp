// SPDX-License-Identifier: GPL-3.0-or-later

// Caso 7 da seção 7: ímã cilíndrico com magnetização transversal e A = 0 na borda externa, com
// os nós da malha sobre os círculos (DESIGN, D36).

#include "exact_solutions.hpp"
#include "norms.hpp"
#include "structured_mesh.hpp"

#include "core/model/problem.hpp"
#include "core/post/fields.hpp"
#include "core/solve/magnetostatic.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>

namespace {

constexpr azfem::test::MagnetCylinder magnet{
    .radius = 0.005, .outer = 0.015, .remanence = 1.2, .mu_r = 1.05};

azfem::Problem magnet_problem() {
    azfem::Problem problem;
    problem.depth = 1.0;
    problem.materials["air"] = {.magnetic = azfem::LinearMagnetic{.mu_r = 1.0}};
    problem.materials["ndfeb"] = {
        .magnetic = azfem::Magnet{.remanence = magnet.remanence, .mu_r = magnet.mu_r}};
    problem.regions["magnet"].material = "ndfeb";
    problem.regions["magnet"].magnetization_direction = 0.0; // +x
    problem.regions["air"].material = "air";
    problem.boundaries = {{.curves = {"rim"}, .potential = 0.0}};
    return problem;
}

} // namespace

TEST_CASE("caso 7: o ímã cilíndrico converge em A e em B", "[verification][case7]") {
    const auto problem = magnet_problem();
    std::array<double, 4> potential_errors{};
    std::array<double, 4> induction_errors{};
    for (std::size_t level = 0; level < potential_errors.size(); ++level) {
        const std::size_t rings = std::size_t{2} << level;
        const auto mesh =
            azfem::test::disc_mesh({{.region = "magnet", .radius = magnet.radius, .rings = rings},
                                    {.region = "air", .radius = magnet.outer, .rings = 2 * rings}},
                                   std::size_t{16} << level);
        const auto solution = azfem::solve_magnetostatic(problem, mesh);
        CHECK(solution.converged);
        potential_errors.at(level) =
            azfem::test::l2_error(mesh, solution.potential, [](azfem::Point point) {
                return azfem::test::magnet_cylinder_potential(magnet, point);
            });
        induction_errors.at(level) = azfem::test::l2_error(
            mesh, azfem::flux_density(mesh, solution), [](azfem::Point point) {
                return azfem::test::magnet_cylinder_induction(magnet, point);
            });
    }
    CHECK(azfem::test::observed_order(potential_errors.at(2), potential_errors.at(3)) >= 1.9);
    CHECK(azfem::test::observed_order(induction_errors.at(2), induction_errors.at(3)) >= 0.9);
}
