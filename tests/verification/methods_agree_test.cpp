// SPDX-License-Identifier: GPL-3.0-or-later

// Critérios do M3 no exemplo do formato (DESIGN, D35): Newton e ponto fixo chegam à mesma
// solução, e o caso de saturação extrema da seção 4.4 converge com os dois. O exemplo usa a
// tolerância 1e-8 do critério. O ponto fixo roda com até 2000 iterações: no caso 4 ele precisa de
// 571, acima do padrão de 200 (DESIGN, D35).

#include "example_problem.hpp"

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/model/solution.hpp"
#include "core/solve/magnetostatic.hpp"
#include "io_json/io_json.hpp"
#include "mesher_gmsh/mesh_problem.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstddef>
#include <utility>

namespace {

// O limite da seção 4.4 para o ponto fixo.
constexpr int fixed_point_iterations = 2000;

struct BothMethods {
    azfem::Solution newton;
    azfem::Solution fixed_point;
};

BothMethods solve_both(azfem::Problem problem, const azfem::Mesh& mesh) {
    problem.solver.nonlinear_method = azfem::NonlinearMethod::newton;
    auto newton = azfem::solve_magnetostatic(problem, mesh);
    problem.solver.nonlinear_method = azfem::NonlinearMethod::fixed_point;
    problem.solver.max_iterations = fixed_point_iterations;
    auto fixed_point = azfem::solve_magnetostatic(problem, mesh);
    return {.newton = std::move(newton), .fixed_point = std::move(fixed_point)};
}

// ‖A_newton − A_ponto fixo‖ / ‖A_newton‖.
double relative_difference(const BothMethods& both) {
    double difference = 0.0;
    double size = 0.0;
    for (std::size_t i = 0; i < both.newton.potential.size(); ++i) {
        const double delta = both.newton.potential.at(i) - both.fixed_point.potential.at(i);
        difference += delta * delta;
        size += both.newton.potential.at(i) * both.newton.potential.at(i);
    }
    return std::sqrt(difference / size);
}

} // namespace

TEST_CASE("caso 4: Newton e ponto fixo chegam à mesma solução", "[verification][case4]") {
    const auto problem = azfem::read_problem(azfem::embedded::example_problem);
    const auto mesh = azfem::mesh_problem(problem);
    const auto both = solve_both(problem, mesh);
    REQUIRE(both.newton.converged);
    REQUIRE(both.fixed_point.converged);
    CHECK(relative_difference(both) < 1e-5);
}

TEST_CASE("saturação extrema da seção 4.4 (1000 A/mm²) converge com os dois métodos",
          "[verification][case4]") {
    auto problem = azfem::read_problem(azfem::embedded::example_problem);
    problem.regions.at("bar").current_density = 1e9; // 1000 A/mm²
    const auto mesh = azfem::mesh_problem(problem);
    const auto both = solve_both(problem, mesh);
    REQUIRE(both.newton.converged);
    REQUIRE(both.fixed_point.converged);
    CHECK(relative_difference(both) < 1e-5);
}
