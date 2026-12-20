// SPDX-License-Identifier: GPL-3.0-or-later

// Linha de comando: a única parte do programa que abre arquivos (DESIGN, 3.2). Comandos e
// códigos de saída: DESIGN, D24 e D41.

#include "software.hpp"

#include "core/model/problem.hpp"
#include "core/model/solution.hpp"
#include "core/solve/magnetostatic.hpp"
#include "io_hdf5/io_hdf5.hpp"
#include "io_json/io_json.hpp"
#include "mesher_gmsh/mesh_problem.hpp"

#include <cstddef>
#include <format>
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

constexpr int exit_ok = 0;
constexpr int exit_invalid = 1; // entrada inválida; no status, resultado desatualizado
constexpr int exit_usage = 2;
constexpr int exit_not_converged = 3;

constexpr std::string_view usage = "uso: azfem validate <arquivo>\n"
                                   "     azfem run <problema.json> <resultado.vtkhdf>\n"
                                   "     azfem export <resultado.vtkhdf> <saida.vtu>\n"
                                   "     azfem status <problema.json> <resultado.vtkhdf>\n";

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

bool write_file(const std::string& path, std::string_view content) {
    std::ofstream file(path, std::ios::binary);
    file << content;
    file.close();
    return !file.fail();
}

std::span<const std::byte> bytes_of(const std::string& text) {
    return std::as_bytes(std::span(text));
}

std::string text_of(std::span<const std::byte> bytes) {
    std::string text;
    text.reserve(bytes.size());
    for (const auto byte : bytes) {
        text.push_back(static_cast<char>(byte));
    }
    return text;
}

int unreadable(const std::string& path) {
    std::cerr << "não foi possível ler o arquivo " << path << '\n';
    return exit_usage;
}

void report(const azfem::InvalidInput& error) {
    for (const auto& issue : error.issues()) {
        // O caminho vazio aponta o documento inteiro, como num erro de sintaxe.
        std::cerr << (issue.path.empty() ? "(raiz)" : issue.path) << ": " << issue.message << '\n';
    }
}

int validate(const std::string& path) {
    const auto text = read_file(path);
    if (!text.has_value()) {
        return unreadable(path);
    }
    try {
        (void)azfem::read_problem(text.value());
    } catch (const azfem::InvalidInput& error) {
        report(error);
        return exit_invalid;
    }
    std::cout << "válido\n";
    return exit_ok;
}

std::string iterations_text(std::size_t iterations) {
    return std::format("{} {}", iterations, iterations == 1 ? "iteração" : "iterações");
}

// Os caminhos seguem a ordem da linha de comando (D41).
// NOLINTBEGIN(bugprone-easily-swappable-parameters)
int run(const std::string& problem_path, const std::string& result_path)
// NOLINTEND(bugprone-easily-swappable-parameters)
{
    const auto text = read_file(problem_path);
    if (!text.has_value()) {
        return unreadable(problem_path);
    }
    azfem::Problem problem;
    try {
        problem = azfem::read_problem(text.value());
    } catch (const azfem::InvalidInput& error) {
        report(error);
        return exit_invalid;
    }
    const auto mesh = azfem::mesh_problem(problem);
    azfem::Solution solution;
    try {
        solution = azfem::solve_magnetostatic(problem, mesh);
    } catch (const azfem::SolveError& error) {
        // Um problema que o solver recusa também é entrada inválida (D41).
        std::cerr << error.what() << '\n';
        return exit_invalid;
    }
    const auto bytes = azfem::write_result(mesh, solution,
                                           {.input = text.value(),
                                            .effective_input = azfem::write_problem(problem),
                                            .software = std::string(azfem::software)});
    if (!write_file(result_path, text_of(bytes))) {
        std::cerr << "não foi possível gravar o arquivo " << result_path << '\n';
        return exit_usage;
    }
    // O histórico começa com o resíduo inicial: as iterações são uma a menos.
    const std::size_t iterations = solution.residual_history.size() - 1;
    if (solution.converged) {
        std::cout << "convergiu em " << iterations_text(iterations) << '\n';
        return exit_ok;
    }
    std::cout << "não convergiu em " << iterations_text(iterations) << "; resíduo relativo "
              << std::format("{:.3e}", solution.residual_history.back()) << '\n';
    return exit_not_converged;
}

int export_vtu(const std::string& result_path, const std::string& vtu_path) {
    const auto content = read_file(result_path);
    if (!content.has_value()) {
        return unreadable(result_path);
    }
    azfem::Result result;
    try {
        result = azfem::read_result(bytes_of(content.value()));
    } catch (const azfem::InvalidResult& error) {
        std::cerr << result_path << ": " << error.what() << '\n';
        return exit_invalid;
    }
    if (!write_file(vtu_path, azfem::write_vtu(result))) {
        std::cerr << "não foi possível gravar o arquivo " << vtu_path << '\n';
        return exit_usage;
    }
    return exit_ok;
}

// Atualizado quando a entrada é igual, byte a byte, à guardada no resultado (D40).
int status(const std::string& problem_path, const std::string& result_path) {
    const auto text = read_file(problem_path);
    if (!text.has_value()) {
        return unreadable(problem_path);
    }
    const auto content = read_file(result_path);
    if (!content.has_value()) {
        return unreadable(result_path);
    }
    azfem::Result result;
    try {
        result = azfem::read_result(bytes_of(content.value()));
    } catch (const azfem::InvalidResult& error) {
        std::cerr << result_path << ": " << error.what() << '\n';
        return exit_usage;
    }
    if (result.run.input == text.value()) {
        std::cout << "atualizado\n";
        return exit_ok;
    }
    std::cout << "desatualizado\n";
    return exit_invalid;
}

} // namespace

// Uma exceção não tratada acima indica erro de programação: o término com a mensagem padrão é o
// comportamento certo, e não um código de saída inventado.
// NOLINTNEXTLINE(bugprone-exception-escape)
int main(int argc, char** argv) {
    const std::span raw_arguments(argv, static_cast<std::size_t>(argc));
    const std::vector<std::string> arguments(raw_arguments.begin(), raw_arguments.end());
    const auto command = [&arguments](std::string_view name, std::size_t operands) {
        return arguments.size() == operands + 2 && arguments.at(1) == name;
    };
    if (command("validate", 1)) {
        return validate(arguments.at(2));
    }
    if (command("run", 2)) {
        return run(arguments.at(2), arguments.at(3));
    }
    if (command("export", 2)) {
        return export_vtu(arguments.at(2), arguments.at(3));
    }
    if (command("status", 2)) {
        return status(arguments.at(2), arguments.at(3));
    }
    std::cerr << usage;
    return exit_usage;
}
