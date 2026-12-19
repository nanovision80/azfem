// SPDX-License-Identifier: GPL-3.0-or-later

// Etapa 4 da leitura: regras de significado (format/SPEC.md, seção 11; DESIGN, D21).
// O exemplo é o caso positivo de todas as regras: uma caixa (laço c1..c4, furo d1..d4) e uma
// barra que preenche o furo.

#include "example.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <string>
#include <vector>

using azfem::test::example_text;
using azfem::test::issues_of;
using azfem::test::paths_of;
using azfem::test::with;
using azfem::test::without;
using Catch::Matchers::ContainsSubstring;

using Paths = std::vector<std::string>;

TEST_CASE("o exemplo segue todas as regras de significado", "[read][meaning]") {
    CHECK(issues_of(example_text()).empty());
}

TEST_CASE("referência a ponto inexistente", "[read][meaning]") {
    const auto issues = issues_of(with(example_text(), "/geometry/curves/c1/start", R"("p9")"));
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().path == "/geometry/curves/c1/start");
    CHECK_THAT(issues.front().message, ContainsSubstring("p9"));
}

TEST_CASE("referência a curva inexistente", "[read][meaning]") {
    CHECK(paths_of(with(example_text(), "/regions/bar/outer/0", R"("d9")")) ==
          Paths{"/regions/bar/outer/0"});
    CHECK(paths_of(with(example_text(), "/regions/box/holes/0/2", R"("d9")")) ==
          Paths{"/regions/box/holes/0/2"});
    CHECK(paths_of(with(example_text(), "/boundaries/0/curves/3", R"("c9")")) ==
          Paths{"/boundaries/0/curves/3"});
}

TEST_CASE("referência a material inexistente", "[read][meaning]") {
    CHECK(paths_of(with(example_text(), "/regions/bar/material", R"("gold")")) ==
          Paths{"/regions/bar/material"});
}

TEST_CASE("curva repetida no laço", "[read][meaning]") {
    const auto text =
        with(example_text(), "/regions/bar/outer", R"(["d1", "d2", "d3", "d4", "d1"])");
    CHECK(paths_of(text) == Paths{"/regions/bar/outer/4"});
}

TEST_CASE("curvas do laço fora de sequência", "[read][meaning]") {
    const auto text = with(example_text(), "/regions/bar/outer", R"(["d1", "d3", "d2", "d4"])");
    CHECK(paths_of(text) == Paths{"/regions/bar/outer/1"});
}

TEST_CASE("laço que não fecha", "[read][meaning]") {
    const auto text = with(example_text(), "/regions/bar/outer", R"(["d1", "d2", "d3"])");
    const auto issues = issues_of(text);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().path == "/regions/bar/outer");
    CHECK_THAT(issues.front().message, ContainsSubstring("não fecha"));
}

TEST_CASE("laço percorre curvas em qualquer sentido", "[read][meaning]") {
    // d2 invertida: o laço d1, d2, d3, d4 continua válido.
    auto text = with(example_text(), "/geometry/curves/d2/start", R"("q3")");
    text = with(text, "/geometry/curves/d2/end", R"("q2")");
    CHECK(issues_of(text).empty());
}

TEST_CASE("segmento com início e fim no mesmo ponto", "[read][meaning]") {
    const auto text = with(example_text(), "/geometry/curves/c1/end", R"("p1")");
    CHECK(paths_of(text) == Paths{"/geometry/curves/c1"});
}

TEST_CASE("segmento de comprimento nulo entre pontos diferentes", "[read][meaning]") {
    auto text = with(example_text(), "/geometry/points/p5", "[0, 0]");
    text = with(text, "/geometry/curves/z", R"({"type": "segment", "start": "p1", "end": "p5"})");
    CHECK(paths_of(text) == Paths{"/geometry/curves/z"});
}

TEST_CASE("curva que toca outra fora de um ponto em comum", "[read][meaning]") {
    // t sai do meio de c1, onde não há ponto de c1, e vai até q1.
    auto text = with(example_text(), "/geometry/points/m", "[30, 0]");
    text = with(text, "/geometry/curves/t", R"({"type": "segment", "start": "m", "end": "q1"})");
    const auto issues = issues_of(text);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().path == "/geometry/curves/c1");
    CHECK_THAT(issues.front().message, ContainsSubstring("\"t\""));
}

TEST_CASE("curvas que se cruzam", "[read][meaning]") {
    // x vai de (30, 10) a (30, 50) e cruza d1 e d3 no meio, longe dos vértices da barra.
    auto text = with(example_text(), "/geometry/points/m1", "[30, 10]");
    text = with(text, "/geometry/points/m2", "[30, 50]");
    text = with(text, "/geometry/curves/x", R"({"type": "segment", "start": "m1", "end": "m2"})");
    CHECK(paths_of(text) == Paths{"/geometry/curves/d1", "/geometry/curves/d3"});
}

TEST_CASE("curvas que ligam os mesmos dois pontos", "[read][meaning]") {
    const auto text = with(example_text(), "/geometry/curves/c1b",
                           R"({"type": "segment", "start": "p2", "end": "p1"})");
    CHECK(paths_of(text) == Paths{"/geometry/curves/c1"});
}

TEST_CASE("furo fora do laço externo", "[read][meaning]") {
    // A caixa ganha como furo um quadrado fora dela; a barra sai para não sobrepor a caixa.
    auto text = without(example_text(), "/regions/bar");
    text = with(text, "/geometry/points/r1", "[100, 0]");
    text = with(text, "/geometry/points/r2", "[110, 0]");
    text = with(text, "/geometry/points/r3", "[110, 10]");
    text = with(text, "/geometry/points/r4", "[100, 10]");
    text = with(text, "/geometry/curves/e1", R"({"type": "segment", "start": "r1", "end": "r2"})");
    text = with(text, "/geometry/curves/e2", R"({"type": "segment", "start": "r2", "end": "r3"})");
    text = with(text, "/geometry/curves/e3", R"({"type": "segment", "start": "r3", "end": "r4"})");
    text = with(text, "/geometry/curves/e4", R"({"type": "segment", "start": "r4", "end": "r1"})");
    text = with(text, "/regions/box/holes", R"([["e1", "e2", "e3", "e4"]])");
    CHECK(paths_of(text) == Paths{"/regions/box/holes/0"});
}

TEST_CASE("regiões que se sobrepõem", "[read][meaning]") {
    // Sem o furo, a caixa cobre a barra.
    const auto issues = issues_of(without(example_text(), "/regions/box/holes"));
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().path == "/regions/bar");
    CHECK_THAT(issues.front().message, ContainsSubstring("\"box\""));
}

TEST_CASE("curva B-H com b e h de tamanhos diferentes", "[read][meaning]") {
    const auto text =
        with(example_text(), "/materials/steel/magnetic/h/values", "[0, 120, 350, 1500]");
    CHECK(paths_of(text) == Paths{"/materials/steel/magnetic/h/values"});
}

TEST_CASE("curva B-H que não cresce estritamente", "[read][meaning]") {
    CHECK(paths_of(with(example_text(), "/materials/steel/magnetic/b/values/2", "0.8")) ==
          Paths{"/materials/steel/magnetic/b/values/2"});
    CHECK(paths_of(with(example_text(), "/materials/steel/magnetic/h/values/3", "300")) ==
          Paths{"/materials/steel/magnetic/h/values/3"});
}

TEST_CASE("curva com duas condições de contorno", "[read][meaning]") {
    const auto text = with(
        example_text(), "/boundaries/1",
        R"({"curves": ["c2"], "condition": {"type": "dirichlet", "value": 1, "unit": "Wb/m"}})");
    const auto issues = issues_of(text);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().path == "/boundaries/1/curves/0");
    CHECK_THAT(issues.front().message, ContainsSubstring("/boundaries/0"));
}

TEST_CASE("todos os erros de significado são relatados juntos", "[read][meaning]") {
    auto text = with(example_text(), "/regions/bar/material", R"("gold")");
    text = with(text, "/materials/steel/magnetic/b/values/2", "0.8");
    text = with(
        text, "/boundaries/1",
        R"({"curves": ["c2"], "condition": {"type": "dirichlet", "value": 1, "unit": "Wb/m"}})");
    const auto paths = paths_of(text);
    CHECK(paths.size() == 3);
    CHECK(paths == Paths{"/regions/bar/material", "/materials/steel/magnetic/b/values/2",
                         "/boundaries/1/curves/0"});
}
