// SPDX-License-Identifier: GPL-3.0-or-later

// Ímãs no formato (DESIGN, D13; format/SPEC.md, seções 7 a 11): estrutura, significado,
// unidades e ida e volta.

#include "example.hpp"

#include "core/model/problem.hpp"
#include "io_json/io_json.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_contains.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <numbers>
#include <string>
#include <vector>

using azfem::read_problem;
using azfem::write_problem;
using azfem::test::example_text;
using azfem::test::issues_of;
using azfem::test::magnet_example_text;
using azfem::test::paths_of;
using azfem::test::with;
using azfem::test::without;
using Catch::Matchers::Contains;
using Catch::Matchers::WithinRel;

namespace {

// Uma conversão é uma multiplicação ou divisão, com erro de cerca de 1 ulp; no ângulo em graus,
// π também é arredondado, o que soma mais 1 ulp (DESIGN, D23).
constexpr double conversion_tolerance = 1e-15;

} // namespace

TEST_CASE("o exemplo com ímã é válido", "[read][magnet]") {
    CHECK(issues_of(magnet_example_text()).empty());
}

TEST_CASE("ímã: remanência em T, recuo e direção convertida para rad", "[read][magnet]") {
    const auto problem = read_problem(magnet_example_text());
    const auto& magnet = std::get<azfem::Magnet>(problem.materials.at("ndfeb").magnetic);
    CHECK_THAT(magnet.remanence, WithinRel(1.2, conversion_tolerance));
    CHECK_THAT(magnet.mu_r, WithinRel(1.05, conversion_tolerance));
    CHECK_THAT(problem.regions.at("magnet").magnetization_direction.value_or(0.0),
               WithinRel(std::numbers::pi / 2.0, 2.0 * conversion_tolerance));
    CHECK_FALSE(problem.regions.at("box").magnetization_direction.has_value());

    const auto in_rad =
        read_problem(with(magnet_example_text(), "/regions/magnet/magnetization_direction",
                          R"({"value": 0.5, "unit": "rad"})"));
    CHECK_THAT(in_rad.regions.at("magnet").magnetization_direction.value_or(0.0),
               WithinRel(0.5, conversion_tolerance));
}

TEST_CASE("ímã: campos e unidades conferidos pelo esquema", "[read][magnet]") {
    const auto text = magnet_example_text();
    CHECK_THAT(paths_of(without(text, "/materials/ndfeb/magnetic/remanence")),
               Contains(std::string("/materials/ndfeb/magnetic")));
    CHECK_THAT(paths_of(with(text, "/materials/ndfeb/magnetic/remanence/unit", R"("A/m")")),
               Contains(std::string("/materials/ndfeb/magnetic/remanence/unit")));
    CHECK_THAT(paths_of(with(text, "/materials/ndfeb/magnetic/remanence/value", "0")),
               Contains(std::string("/materials/ndfeb/magnetic/remanence/value")));
    CHECK_THAT(paths_of(with(text, "/materials/ndfeb/magnetic/mu_r", "0")),
               Contains(std::string("/materials/ndfeb/magnetic/mu_r")));
    CHECK_THAT(paths_of(with(text, "/regions/magnet/magnetization_direction/unit", R"("m")")),
               Contains(std::string("/regions/magnet/magnetization_direction/unit")));
}

TEST_CASE("região de ímã sem direção de magnetização é erro", "[read][magnet]") {
    const auto text = without(magnet_example_text(), "/regions/magnet/magnetization_direction");
    CHECK(paths_of(text) == std::vector<std::string>{"/regions/magnet"});
}

TEST_CASE("direção de magnetização em região que não é ímã é erro", "[read][magnet]") {
    const auto text = with(example_text(), "/regions/box/magnetization_direction",
                           R"({"value": 45, "unit": "deg"})");
    CHECK(paths_of(text) == std::vector<std::string>{"/regions/box/magnetization_direction"});
}

TEST_CASE("o exemplo com ímã é lido e regravado sem perda", "[round_trip][magnet]") {
    const auto first = write_problem(read_problem(magnet_example_text()));
    CHECK(issues_of(first).empty());
    CHECK(write_problem(read_problem(first)) == first);
    const auto again = read_problem(first);
    CHECK_THAT(std::get<azfem::Magnet>(again.materials.at("ndfeb").magnetic).remanence,
               WithinRel(1.2, conversion_tolerance));
    CHECK_THAT(again.regions.at("magnet").magnetization_direction.value_or(0.0),
               WithinRel(std::numbers::pi / 2.0, 2.0 * conversion_tolerance));
}
