// SPDX-License-Identifier: GPL-3.0-or-later

// Etapa 3 da leitura: estrutura pelo esquema (format/SPEC.md, seções 4 a 11).
// As mensagens desta etapa vêm do jsoncons, em inglês (DESIGN, D22); os testes conferem caminhos.

#include "example.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_contains.hpp>

#include <string>
#include <vector>

using azfem::test::example_text;
using azfem::test::paths_of;
using azfem::test::with;
using azfem::test::without;
using Catch::Matchers::Contains;

TEST_CASE("campo desconhecido é erro em qualquer nível", "[read][structure]") {
    CHECK_THAT(paths_of(with(example_text(), "/extra", "1")), Contains(std::string("/extra")));
    CHECK_THAT(paths_of(with(example_text(), "/physics/extra", "1")),
               Contains(std::string("/physics/extra")));
    CHECK_THAT(paths_of(with(example_text(), "/materials/copper/magnetic/extra", "1")),
               Contains(std::string("/materials/copper/magnetic/extra")));
    CHECK_THAT(paths_of(with(example_text(), "/regions/bar/source/extra", "1")),
               Contains(std::string("/regions/bar/source/extra")));
}

TEST_CASE("campo obrigatório ausente é erro", "[read][structure]") {
    CHECK_FALSE(paths_of(without(example_text(), "/mesh")).empty());
    CHECK_FALSE(paths_of(without(example_text(), "/physics/depth")).empty());
    CHECK_FALSE(paths_of(without(example_text(), "/regions/bar/material")).empty());
}

TEST_CASE("blocos opcionais podem faltar", "[read][structure]") {
    CHECK(paths_of(without(example_text(), "/metadata")).empty());
    CHECK(paths_of(without(example_text(), "/solver")).empty());
    CHECK(paths_of(without(example_text(), "/regions/bar/source")).empty());
}

TEST_CASE("type desconhecido é erro", "[read][structure]") {
    CHECK_THAT(paths_of(with(example_text(), "/materials/copper/magnetic/type", R"("ferrite")")),
               Contains(std::string("/materials/copper/magnetic/type")));
    CHECK_THAT(paths_of(with(example_text(), "/geometry/curves/c1/type", R"("arc")")),
               Contains(std::string("/geometry/curves/c1/type")));
    CHECK_THAT(paths_of(with(example_text(), "/physics/regime", R"("transient")")),
               Contains(std::string("/physics/regime")));
}

TEST_CASE("cada variante só aceita os próprios campos", "[read][structure]") {
    const auto text =
        with(example_text(), "/materials/copper/magnetic/b", R"({"values": [0, 1], "unit": "T"})");
    CHECK_THAT(paths_of(text), Contains(std::string("/materials/copper/magnetic/b")));
}

TEST_CASE("unidade é obrigatória", "[read][structure]") {
    CHECK_THAT(paths_of(without(example_text(), "/mesh/size/unit")),
               Contains(std::string("/mesh/size")));
    CHECK_THAT(paths_of(without(example_text(), "/materials/steel/magnetic/h/unit")),
               Contains(std::string("/materials/steel/magnetic/h")));
}

TEST_CASE("unidade fora da lista da grandeza é erro", "[read][structure]") {
    CHECK_THAT(paths_of(with(example_text(), "/physics/depth/unit", R"("cm")")),
               Contains(std::string("/physics/depth/unit")));
    CHECK_THAT(paths_of(with(example_text(), "/physics/depth/unit", R"("T")")),
               Contains(std::string("/physics/depth/unit")));
    CHECK_THAT(paths_of(with(example_text(), "/regions/bar/source/unit", R"("A/m")")),
               Contains(std::string("/regions/bar/source/unit")));
    CHECK_THAT(paths_of(with(example_text(), "/geometry/length_unit", R"("in")")),
               Contains(std::string("/geometry/length_unit")));
}

TEST_CASE("número sem dimensão não leva unidade", "[read][structure]") {
    const auto text =
        with(example_text(), "/materials/copper/magnetic/mu_r", R"({"value": 1, "unit": "T"})");
    CHECK_THAT(paths_of(text), Contains(std::string("/materials/copper/magnetic/mu_r")));
}

TEST_CASE("identificador fora do padrão é erro", "[read][structure]") {
    CHECK_THAT(paths_of(with(example_text(), "/geometry/points/1p", "[0, 0]")),
               Contains(std::string("/geometry/points")));
    CHECK_THAT(paths_of(with(example_text(), "/materials/aço",
                             R"({"magnetic": {"type": "linear", "mu_r": 1}})")),
               Contains(std::string("/materials")));
}

TEST_CASE("ponto tem exatamente duas coordenadas", "[read][structure]") {
    CHECK_THAT(paths_of(with(example_text(), "/geometry/points/p1", "[0, 0, 0]")),
               Contains(std::string("/geometry/points/p1/2")));
    CHECK_THAT(paths_of(with(example_text(), "/geometry/points/p1", "[0]")),
               Contains(std::string("/geometry/points/p1")));
}

TEST_CASE("limites numéricos são conferidos", "[read][structure]") {
    CHECK_THAT(paths_of(with(example_text(), "/physics/depth/value", "0")),
               Contains(std::string("/physics/depth/value")));
    CHECK_THAT(paths_of(with(example_text(), "/mesh/size/value", "-1")),
               Contains(std::string("/mesh/size/value")));
    CHECK_THAT(paths_of(with(example_text(), "/materials/copper/magnetic/mu_r", "0")),
               Contains(std::string("/materials/copper/magnetic/mu_r")));
    CHECK_THAT(paths_of(with(example_text(), "/solver/tolerance", "0")),
               Contains(std::string("/solver/tolerance")));
    CHECK_THAT(paths_of(with(example_text(), "/solver/max_iterations", "0")),
               Contains(std::string("/solver/max_iterations")));
    CHECK_THAT(paths_of(with(example_text(), "/solver/nonlinear_method", R"("bisection")")),
               Contains(std::string("/solver/nonlinear_method")));
}

TEST_CASE("curva B-H começa em zero", "[read][structure]") {
    CHECK_THAT(paths_of(with(example_text(), "/materials/steel/magnetic/b/values/0", "0.1")),
               Contains(std::string("/materials/steel/magnetic/b/values/0")));
    CHECK_THAT(paths_of(with(example_text(), "/materials/steel/magnetic/h/values/0", "10")),
               Contains(std::string("/materials/steel/magnetic/h/values/0")));
    CHECK(paths_of(with(example_text(), "/materials/steel/magnetic/b/values/0", "0.0")).empty());
}

TEST_CASE("potencial fixado em ao menos um ponto: ao menos uma condição", "[read][structure]") {
    CHECK_THAT(paths_of(with(example_text(), "/boundaries", "[]")),
               Contains(std::string("/boundaries")));
}

TEST_CASE("todos os erros de estrutura são relatados juntos", "[read][structure]") {
    auto text = with(example_text(), "/extra", "1");
    text = with(text, "/physics/depth/unit", R"("cm")");
    text = with(text, "/solver/tolerance", "0");
    const auto paths = paths_of(text);
    CHECK_THAT(paths, Contains(std::string("/extra")));
    CHECK_THAT(paths, Contains(std::string("/physics/depth/unit")));
    CHECK_THAT(paths, Contains(std::string("/solver/tolerance")));
}
