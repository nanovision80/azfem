// SPDX-License-Identifier: GPL-3.0-or-later

// Ponto de entrada dos testes. Os nomes dos testes têm acentos e o ctest os passa como
// argumentos. No Windows, o argv de main chega na página de código ANSI, mas o Catch2 compara
// em UTF-8; por isso lá se usa wmain e os argumentos são convertidos de UTF-16 para UTF-8.

#include <catch2/catch_session.hpp>

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace {

std::string to_utf8(const wchar_t* text) {
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), size, nullptr, nullptr);
    result.pop_back(); // o terminador, que WideCharToMultiByte inclui ao receber -1
    return result;
}

} // namespace

// NOLINTNEXTLINE(misc-use-internal-linkage): é o ponto de entrada do programa.
int wmain(int argc, wchar_t** argv) {
    std::vector<std::string> arguments;
    arguments.reserve(static_cast<std::size_t>(argc));
    for (const wchar_t* argument : std::span(argv, static_cast<std::size_t>(argc))) {
        arguments.push_back(to_utf8(argument));
    }
    std::vector<const char*> pointers;
    pointers.reserve(arguments.size());
    for (const auto& argument : arguments) {
        pointers.push_back(argument.c_str());
    }
    return Catch::Session().run(argc, pointers.data());
}

#else

int main(int argc, char* argv[]) { return Catch::Session().run(argc, argv); }

#endif
