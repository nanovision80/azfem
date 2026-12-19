// SPDX-License-Identifier: GPL-3.0-or-later

#include <catch2/catch_test_macros.hpp>

// Prova que compilador, Catch2 e CI funcionam juntos e que o padrão é C++20 ou posterior (R3).
TEST_CASE("o compilador usa C++20 ou posterior") { STATIC_REQUIRE(__cplusplus >= 202002L); }
