// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "io_json/io_json.hpp"

#include <string>
#include <string_view>
#include <vector>

// Utilitários dos testes de leitura: variações do exemplo de format/examples/.
namespace azfem::test {

// O exemplo conductor_in_steel_box.json, como texto.
[[nodiscard]] std::string example_text();

// O exemplo magnet_in_air_box.json, como texto.
[[nodiscard]] std::string magnet_example_text();

// `text` com o valor em `pointer` (JSON Pointer) trocado pelo JSON `value`, ou acrescentado se
// o campo não existir.
[[nodiscard]] std::string with(std::string_view text, std::string_view pointer,
                               std::string_view value);

// `text` sem o campo em `pointer`.
[[nodiscard]] std::string without(std::string_view text, std::string_view pointer);

// `text` com a única ocorrência de `original` trocada por `replacement`. Serve para o que o
// jsoncons não representa, como chaves repetidas.
[[nodiscard]] std::string replaced(std::string_view text, std::string_view original,
                                   std::string_view replacement);

// Os erros que read_problem relata para `text`; vazio se o texto for válido.
[[nodiscard]] std::vector<InputIssue> issues_of(std::string_view text);

// Só os caminhos dos erros de `text`.
[[nodiscard]] std::vector<std::string> paths_of(std::string_view text);

} // namespace azfem::test
