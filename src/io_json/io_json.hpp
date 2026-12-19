// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/problem.hpp"

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace azfem {

// Um erro do arquivo de entrada: o caminho do campo em JSON Pointer (RFC 6901) e a mensagem.
struct InputIssue {
    std::string path;
    std::string message;
};

// Arquivo de entrada inválido, com todos os erros da primeira etapa de leitura que falhou
// (DESIGN, D22).
class InvalidInput : public std::runtime_error {
  public:
    explicit InvalidInput(std::vector<InputIssue> issues);

    [[nodiscard]] const std::vector<InputIssue>& issues() const noexcept { return issues_; }

  private:
    std::vector<InputIssue> issues_;
};

// Lê um problema no formato 1.0 (format/SPEC.md), com tudo convertido para SI.
// Lança InvalidInput se o texto não for um problema válido.
[[nodiscard]] Problem read_problem(std::string_view text);

// Grava o problema no formato 1.0, em SI (DESIGN, D23).
[[nodiscard]] std::string write_problem(const Problem& problem);

} // namespace azfem
