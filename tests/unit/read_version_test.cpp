// SPDX-License-Identifier: GPL-3.0-or-later

// Etapa 2 da leitura: versão do formato (format/SPEC.md, seções 11 e 12; DESIGN, D20).

#include "example.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <string>

using azfem::test::example_text;
using azfem::test::issues_of;
using azfem::test::with;
using Catch::Matchers::ContainsSubstring;

namespace {

std::string with_version(const std::string& version) {
    return with(example_text(), "/format_version", "\"" + version + "\"");
}

} // namespace

TEST_CASE("qualquer correção da 1.0 é aceita", "[read][version]") {
    CHECK(issues_of(with_version("1.0.0")).empty());
    CHECK(issues_of(with_version("1.0.7")).empty());
}

TEST_CASE("arquivo mais novo é recusado com mensagem clara", "[read][version]") {
    for (const std::string version : {"1.1.0", "2.0.0"}) {
        const auto issues = issues_of(with_version(version));
        REQUIRE(issues.size() == 1);
        CHECK(issues.front().path == "/format_version");
        CHECK_THAT(issues.front().message, ContainsSubstring("mais nova"));
    }
}

TEST_CASE("versão maior antiga não é suportada", "[read][version]") {
    const auto issues = issues_of(with_version("0.9.0"));
    REQUIRE(issues.size() == 1);
    CHECK_THAT(issues.front().message, ContainsSubstring("não é suportada"));
}

TEST_CASE("versão fora da forma maior.menor.correção é recusada", "[read][version]") {
    const auto issues = issues_of(with_version("1.0"));
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().path == "/format_version");
    CHECK_THAT(issues.front().message, ContainsSubstring("maior.menor.correção"));
}

TEST_CASE("a versão é conferida antes do esquema", "[read][version]") {
    // Um arquivo 1.1 pode ter campos que a 1.0 não conhece: só a versão deve ser relatada.
    const auto text = with(with_version("1.1.0"), "/new_field", "1");
    CHECK(issues_of(text).size() == 1);
}
