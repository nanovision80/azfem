// SPDX-License-Identifier: GPL-3.0-or-later

// Etapa 1 da leitura: sintaxe JSON, sem chave repetida (format/SPEC.md, seção 11; DESIGN, D26).

#include "example.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <string>
#include <vector>

using azfem::test::example_text;
using azfem::test::issues_of;
using azfem::test::paths_of;
using azfem::test::replaced;
using Catch::Matchers::ContainsSubstring;

TEST_CASE("o exemplo do formato é lido sem erros", "[read][syntax]") {
    CHECK(issues_of(example_text()).empty());
}

TEST_CASE("JSON malformado é um erro só, com linha e coluna", "[read][syntax]") {
    const auto issues = issues_of("{\n  \"format_version\": \"1.0.0\",\n  \"physics\" {}\n}");
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().path.empty());
    CHECK_THAT(issues.front().message, ContainsSubstring("linha 3"));
}

TEST_CASE("chave repetida na raiz é erro", "[read][syntax]") {
    const auto text = replaced(example_text(), R"("format_version": "1.0.0",)",
                               R"("format_version": "1.0.0", "format_version": "1.0.0",)");
    const auto issues = issues_of(text);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().path == "/format_version");
    CHECK_THAT(issues.front().message, ContainsSubstring("repetida"));
}

TEST_CASE("chave repetida em objeto aninhado é erro, com o caminho dela", "[read][syntax]") {
    const auto text =
        replaced(example_text(), R"("p1": [0, 0],)", R"("p1": [0, 0], "p1": [1, 1],)");
    CHECK(paths_of(text) == std::vector<std::string>{"/geometry/points/p1"});
}

TEST_CASE("chave repetida em objeto dentro de lista é erro, com o índice", "[read][syntax]") {
    const auto text = replaced(example_text(), R"("curves": ["c1", "c2", "c3", "c4"],)",
                               R"("curves": ["c1", "c2", "c3", "c4"], "curves": ["c1"],)");
    CHECK(paths_of(text) == std::vector<std::string>{"/boundaries/0/curves"});
}

TEST_CASE("a mesma chave em objetos diferentes não é repetição", "[read][syntax]") {
    // "type" aparece em physics, nas curvas, nos materiais e na condição do exemplo.
    CHECK(issues_of(example_text()).empty());
}
