// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/problem.hpp"
#include "io_json/io_json.hpp"

#include <vector>

namespace azfem {

// Etapa de significado da leitura (format/SPEC.md, seção 11): as regras que o esquema não
// expressa. Devolve todos os erros encontrados, com o caminho do campo no arquivo.
[[nodiscard]] std::vector<InputIssue> check_meaning(const Problem& problem);

} // namespace azfem
