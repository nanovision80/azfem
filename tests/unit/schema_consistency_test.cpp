// SPDX-License-Identifier: GPL-3.0-or-later

// O esquema é o dono dos valores padrão e das listas de unidades (CLAUDE.md, DRY). Estes testes
// conferem que o código C++ concorda com ele (DESIGN, 4.3).

#include "problem_schema.hpp"

#include "core/model/problem.hpp"
#include "io_json/units.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <jsoncons/json.hpp>

#include <algorithm>
#include <set>
#include <string>

namespace {

jsoncons::json schema() { return jsoncons::json::parse(azfem::embedded::problem_schema); }

// Todas as unidades listadas nas definições *_unit do esquema.
std::set<std::string> schema_units() {
    std::set<std::string> units;
    const auto document = schema();
    for (const auto& definition : document.at("$defs").object_range()) {
        if (definition.key().ends_with("_unit")) {
            for (const auto& unit : definition.value().at("enum").array_range()) {
                units.insert(unit.as<std::string>());
            }
        }
    }
    return units;
}

std::set<std::string> code_units() {
    std::set<std::string> units;
    for (const auto& factor : azfem::unit_factors()) {
        units.emplace(factor.unit);
    }
    return units;
}

} // namespace

TEST_CASE("os padrões do SolverOptions são os do esquema", "[schema]") {
    const auto solver = schema().at("properties").at("solver").at("properties");
    const azfem::SolverOptions defaults;
    CHECK(solver.at("nonlinear_method").at("default").as<std::string>() == "newton");
    CHECK(defaults.nonlinear_method == azfem::NonlinearMethod::newton);
    // O mesmo literal (1e-8) dos dois lados: a única diferença possível é de arredondamento na
    // leitura do texto, menor que 1 ulp.
    CHECK_THAT(defaults.tolerance, Catch::Matchers::WithinRel(
                                       solver.at("tolerance").at("default").as<double>(), 1e-15));
    CHECK(defaults.max_iterations == solver.at("max_iterations").at("default").as<int>());
}

TEST_CASE("toda unidade do esquema tem conversão para SI, e só elas", "[schema][units]") {
    CHECK(schema_units() == code_units());
}

TEST_CASE("as unidades usadas na gravação são SI, com fator 1", "[schema][units]") {
    for (const auto unit :
         {azfem::si_length, azfem::si_current_density, azfem::si_induction,
          azfem::si_magnetic_field, azfem::si_vector_potential, azfem::si_angle}) {
        const auto factors = azfem::unit_factors();
        const auto factor = std::ranges::find(factors, unit, &azfem::UnitFactor::unit);
        REQUIRE(factor != factors.end());
        CHECK_THAT(azfem::to_si(1.0, unit), Catch::Matchers::WithinRel(1.0, 1e-15));
    }
}
