// SPDX-License-Identifier: GPL-3.0-or-later

// Critério do M1: o exemplo é lido e regravado sem perda (DESIGN, D23). A primeira gravação
// passa tudo para SI; a partir dela, ler e gravar de novo tem de dar o mesmo texto. Comparar
// texto evita comparar ponto flutuante com ==.

#include "example.hpp"

#include "core/model/problem.hpp"
#include "io_json/io_json.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <string>

using azfem::read_problem;
using azfem::write_problem;
using azfem::test::example_text;
using azfem::test::issues_of;
using azfem::test::with;
using azfem::test::without;

TEST_CASE("o exemplo é lido e regravado sem perda", "[round_trip]") {
    const auto first = write_problem(read_problem(example_text()));
    const auto second = write_problem(read_problem(first));
    CHECK(first == second);
}

TEST_CASE("o texto gravado é um problema válido", "[round_trip]") {
    const auto written = write_problem(read_problem(example_text()));
    CHECK(issues_of(written).empty());
}

TEST_CASE("a gravação preserva valores, identificadores e metadados", "[round_trip]") {
    const auto original = read_problem(example_text());
    const auto again = read_problem(write_problem(original));
    // Valores já em SI são gravados com a menor representação que volta ao mesmo double:
    // a releitura não pode mudar nada além do arredondamento de uma conversão (DESIGN, D23).
    constexpr double tolerance = 1e-15;
    CHECK(again.metadata.title == original.metadata.title);
    CHECK(again.points.size() == original.points.size());
    CHECK_THAT(again.points.at("q3").x,
               Catch::Matchers::WithinRel(original.points.at("q3").x, tolerance));
    CHECK(again.curves.at("d4").end == original.curves.at("d4").end);
    CHECK(again.regions.at("box").holes == original.regions.at("box").holes);
    CHECK_THAT(again.regions.at("bar").current_density.value_or(0.0),
               Catch::Matchers::WithinRel(original.regions.at("bar").current_density.value_or(0.0),
                                          tolerance));
    CHECK(again.solver.max_iterations == original.solver.max_iterations);
}

TEST_CASE("a gravação inclui os padrões do solver e omite o que é opcional e vazio",
          "[round_trip]") {
    auto text = without(example_text(), "/solver");
    text = without(text, "/metadata");
    text = without(text, "/regions/bar/source");
    const auto written = write_problem(read_problem(text));
    CHECK(written.find("\"solver\"") != std::string::npos);
    CHECK(written.find("\"metadata\"") == std::string::npos);
    CHECK(written.find("\"source\"") == std::string::npos);
    CHECK(write_problem(read_problem(written)) == written);
}

TEST_CASE("o texto gravado não tem espaço no fim das linhas", "[round_trip]") {
    const auto written = write_problem(read_problem(example_text()));
    CHECK(written.find(" \n") == std::string::npos);
    CHECK(written.ends_with("}\n"));
}

TEST_CASE("a gravação de fixed_point e de descrição volta igual", "[round_trip]") {
    auto text = with(example_text(), "/solver/nonlinear_method", R"("fixed_point")");
    text = with(text, "/metadata/description", R"("Caso de teste")");
    const auto problem = read_problem(write_problem(read_problem(text)));
    CHECK(problem.solver.nonlinear_method == azfem::NonlinearMethod::fixed_point);
    CHECK(problem.metadata.description == "Caso de teste");
}
