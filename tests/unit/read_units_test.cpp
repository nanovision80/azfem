// SPDX-License-Identifier: GPL-3.0-or-later

// Conversão para SI na leitura (format/SPEC.md, seção 9) e valores padrão do solver
// (seção 10; DESIGN, 4.3).

#include "example.hpp"

#include "core/model/problem.hpp"
#include "io_json/io_json.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using azfem::read_problem;
using azfem::test::example_text;
using azfem::test::with;
using azfem::test::without;
using Catch::Matchers::WithinRel;

namespace {

// Uma conversão é uma multiplicação ou divisão, com erro de no máximo 1 ulp (cerca de 1,1e-16);
// 1e-15 deixa folga sem esconder um fator errado (DESIGN, D23).
constexpr double conversion_tolerance = 1e-15;

} // namespace

TEST_CASE("coordenadas usam length_unit", "[read][units]") {
    const auto in_mm = read_problem(example_text());
    CHECK_THAT(in_mm.points.at("p2").x, WithinRel(0.06, conversion_tolerance));
    CHECK_THAT(in_mm.points.at("q3").y, WithinRel(0.04, conversion_tolerance));

    const auto in_m = read_problem(with(example_text(), "/geometry/length_unit", R"("m")"));
    CHECK_THAT(in_m.points.at("p2").x, WithinRel(60.0, conversion_tolerance));
}

TEST_CASE("comprimentos são convertidos para m", "[read][units]") {
    const auto problem = read_problem(example_text());
    CHECK_THAT(problem.depth, WithinRel(0.08, conversion_tolerance));
    CHECK_THAT(problem.mesh_size, WithinRel(0.002, conversion_tolerance));

    const auto in_m =
        read_problem(with(example_text(), "/physics/depth", R"({"value": 0.5, "unit": "m"})"));
    CHECK_THAT(in_m.depth, WithinRel(0.5, conversion_tolerance));
}

TEST_CASE("densidade de corrente é convertida para A/m²", "[read][units]") {
    const auto in_mm2 = read_problem(example_text());
    REQUIRE(in_mm2.regions.at("bar").current_density.has_value());
    CHECK_THAT(in_mm2.regions.at("bar").current_density.value_or(0.0),
               WithinRel(5e6, conversion_tolerance));

    const auto in_m2 = read_problem(with(example_text(), "/regions/bar/source/unit", R"("A/m2")"));
    CHECK_THAT(in_m2.regions.at("bar").current_density.value_or(0.0),
               WithinRel(5.0, conversion_tolerance));
}

TEST_CASE("curva B-H e potencial já estão em SI", "[read][units]") {
    const auto problem = read_problem(example_text());
    const auto& steel = std::get<azfem::BhCurve>(problem.materials.at("steel").magnetic);
    REQUIRE(steel.b.size() == 5);
    CHECK_THAT(steel.b.at(3), WithinRel(1.5, conversion_tolerance));
    CHECK_THAT(steel.h.at(4), WithinRel(11000.0, conversion_tolerance));
    const auto& copper = std::get<azfem::LinearMagnetic>(problem.materials.at("copper").magnetic);
    CHECK_THAT(copper.mu_r, WithinRel(1.0, conversion_tolerance));

    const auto fixed = read_problem(with(example_text(), "/boundaries/0/condition/value", "0.25"));
    REQUIRE(fixed.boundaries.size() == 1);
    CHECK_THAT(fixed.boundaries.front().potential, WithinRel(0.25, conversion_tolerance));
}

TEST_CASE("sem o bloco solver valem os padrões", "[read][solver]") {
    const auto problem = read_problem(without(example_text(), "/solver"));
    const azfem::SolverOptions defaults;
    CHECK(problem.solver.nonlinear_method == defaults.nonlinear_method);
    CHECK_THAT(problem.solver.tolerance, WithinRel(defaults.tolerance, conversion_tolerance));
    CHECK(problem.solver.max_iterations == defaults.max_iterations);
}

TEST_CASE("campos ausentes do solver assumem o padrão", "[read][solver]") {
    const auto problem =
        read_problem(with(example_text(), "/solver", R"({"nonlinear_method": "fixed_point"})"));
    CHECK(problem.solver.nonlinear_method == azfem::NonlinearMethod::fixed_point);
    CHECK_THAT(problem.solver.tolerance,
               WithinRel(azfem::SolverOptions{}.tolerance, conversion_tolerance));
    CHECK(problem.solver.max_iterations == azfem::SolverOptions{}.max_iterations);
}

TEST_CASE("metadados, identificadores e referências são preservados", "[read]") {
    const auto problem = read_problem(example_text());
    CHECK(problem.metadata.title == "Barra condutora em caixa de aço");
    CHECK_FALSE(problem.metadata.description.has_value());
    CHECK(problem.points.size() == 8);
    CHECK(problem.curves.at("d3").start == "q3");
    CHECK(problem.regions.at("box").holes.size() == 1);
    CHECK(problem.regions.at("box").material == "steel");
    CHECK_FALSE(problem.regions.at("box").current_density.has_value());
}
