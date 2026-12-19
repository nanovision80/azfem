// SPDX-License-Identifier: GPL-3.0-or-later

// Caso 1 de ponta a ponta: arquivo no formato → leitura → malha do Gmsh → solver (DESIGN, D27).

#include "exact_solutions.hpp"
#include "norms.hpp"

#include "core/model/problem.hpp"
#include "core/solve/magnetostatic.hpp"
#include "io_json/io_json.hpp"
#include "mesher_gmsh/mesh_problem.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <string>

namespace {

// O mesmo 1 m e 1 A/mm² do arquivo abaixo.
constexpr azfem::test::SquareBar bar{.side = 1.0, .current_density = 1e6, .last_term = 401};

// Barra quadrada de 1 m, com 1 A/mm² e A = 0 no contorno.
std::string square_bar_file(const std::string& mesh_size) {
    return R"({
  "format_version": "1.0.0",
  "physics": {"type": "magnetic", "regime": "static", "symmetry": "planar",
              "depth": {"value": 1, "unit": "m"}},
  "geometry": {
    "length_unit": "m",
    "points": {"p1": [0, 0], "p2": [1, 0], "p3": [1, 1], "p4": [0, 1]},
    "curves": {
      "c1": {"type": "segment", "start": "p1", "end": "p2"},
      "c2": {"type": "segment", "start": "p2", "end": "p3"},
      "c3": {"type": "segment", "start": "p3", "end": "p4"},
      "c4": {"type": "segment", "start": "p4", "end": "p1"}
    }
  },
  "materials": {"air": {"magnetic": {"type": "linear", "mu_r": 1}}},
  "regions": {"bar": {"outer": ["c1", "c2", "c3", "c4"], "material": "air",
                      "source": {"type": "current_density", "value": 1, "unit": "A/mm2"}}},
  "boundaries": [{"curves": ["c1", "c2", "c3", "c4"],
                  "condition": {"type": "dirichlet", "value": 0, "unit": "Wb/m"}}],
  "mesh": {"size": {"value": )" +
           mesh_size + R"(, "unit": "m"}}
})";
}

} // namespace

TEST_CASE("caso 1 de ponta a ponta pelo Gmsh converge em L2", "[verification][case1][gmsh]") {
    const auto exact = [](azfem::Point point) {
        return azfem::test::square_bar_potential(bar, point);
    };
    const std::array<std::string, 3> sizes{"0.1", "0.05", "0.025"};
    std::array<double, 3> errors{};
    for (std::size_t level = 0; level < sizes.size(); ++level) {
        const auto problem = azfem::read_problem(square_bar_file(sizes.at(level)));
        const auto mesh = azfem::mesh_problem(problem);
        const auto solution = azfem::solve_magnetostatic(problem, mesh);
        errors.at(level) = azfem::test::l2_error(mesh, solution.potential, exact);
    }
    // A malha não estruturada oscila de um tamanho para outro: o critério é 1,8 (DESIGN, D27).
    CHECK(azfem::test::observed_order(errors.at(0), errors.at(1)) >= 1.8);
    CHECK(azfem::test::observed_order(errors.at(1), errors.at(2)) >= 1.8);
}
