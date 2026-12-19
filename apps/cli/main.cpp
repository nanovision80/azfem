// SPDX-License-Identifier: GPL-3.0-or-later

// Linha de comando: a única parte do programa que abre arquivos (DESIGN, 3.2).
// Uso: azfem validate <arquivo> (DESIGN, D24).

#include "io_json/io_json.hpp"

#include <cstddef>
#include <fstream>
#include <ios>
#include <iostream>
#include <optional>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {

// Códigos de saída (DESIGN, D24).
constexpr int exit_valid = 0;
constexpr int exit_invalid = 1;
constexpr int exit_usage = 2;

constexpr std::string_view usage = "uso: azfem validate <arquivo>\n";

std::optional<std::string> read_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return std::nullopt;
    }
    std::ostringstream content;
    content << file.rdbuf();
    if (file.bad()) {
        return std::nullopt;
    }
    return content.str();
}

int validate(const std::string& path) {
    const auto text = read_file(path);
    if (!text.has_value()) {
        std::cerr << "não foi possível ler o arquivo " << path << '\n';
        return exit_usage;
    }
    try {
        (void)azfem::read_problem(text.value());
    } catch (const azfem::InvalidInput& error) {
        for (const auto& issue : error.issues()) {
            // O caminho vazio aponta o documento inteiro, como num erro de sintaxe.
            std::cerr << (issue.path.empty() ? "(raiz)" : issue.path) << ": " << issue.message
                      << '\n';
        }
        return exit_invalid;
    }
    std::cout << "válido\n";
    return exit_valid;
}

} // namespace

// Uma exceção que não seja InvalidInput indica erro de programação: o término com a mensagem
// padrão é o comportamento certo, e não um código de saída inventado.
// NOLINTNEXTLINE(bugprone-exception-escape)
int main(int argc, char** argv) {
    const std::span raw_arguments(argv, static_cast<std::size_t>(argc));
    const std::vector<std::string> arguments(raw_arguments.begin(), raw_arguments.end());
    if (arguments.size() != 3 || arguments.at(1) != "validate") {
        std::cerr << usage;
        return exit_usage;
    }
    return validate(arguments.at(2));
}
