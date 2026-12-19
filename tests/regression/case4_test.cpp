// SPDX-License-Identifier: GPL-3.0-or-later

// Caso 4 da seção 7: a energia do exemplo do formato, a 5 A/mm², contra a do GetDP na mesma malha
// e com a mesma curva B-H (DESIGN, D34 e D35). Como gerar a referência: case4/README.md.

#include "example_problem.hpp"

#include "core/post/fields.hpp"
#include "core/solve/magnetostatic.hpp"
#include "io_json/io_json.hpp"
#include "mesher_gmsh/mesh_problem.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstddef>

namespace {

// Referência: GetDP 4.0.0 (binário oficial para Windows 64 bits, de 16/11/2026), rodado em
// 19/12/2026 sobre a malha de 2 mm gerada por case4_export com o Gmsh 4.15.2 deste projeto,
// com Newton até a correção relativa de 1e-12 (21 iterações). Na mesma data, o AZFEM deu
// 0,41690278 J, a 2·10⁻⁵ da referência; a diferença vem da tabela B-H (case4_export.cpp).
constexpr double reference_energy = 0.4169124474613831; // J
constexpr std::size_t reference_nodes = 1154;
constexpr std::size_t reference_triangles = 2186;

} // namespace

TEST_CASE("caso 4: a energia fica a menos de 1% da do GetDP", "[regression][case4]") {
    const auto problem = azfem::read_problem(azfem::embedded::example_problem);
    const auto mesh = azfem::mesh_problem(problem);
    // A comparação só vale na mesma malha (D34).
    REQUIRE(mesh.nodes.size() == reference_nodes);
    REQUIRE(mesh.triangles.size() == reference_triangles);
    const auto solution = azfem::solve_magnetostatic(problem, mesh);
    REQUIRE(solution.converged);
    const double energy = azfem::magnetic_energy(problem, mesh, solution);
    CHECK(std::abs(energy - reference_energy) < 0.01 * reference_energy);
}
