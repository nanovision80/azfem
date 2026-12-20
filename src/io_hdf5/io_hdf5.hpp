// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/model/solution.hpp"

#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

// Resultados no formato de format/RESULTS.md (DESIGN, D9 e D39). Tudo em memória: o módulo
// recebe e devolve bytes, e só a linha de comando abre arquivos (DESIGN, 3.2 e D43).
namespace azfem {

// O que o resultado guarda sobre a execução, além da malha e da solução.
struct RunRecord {
    std::string input;           // o arquivo de entrada, byte a byte
    std::string effective_input; // a entrada com todos os padrões preenchidos, em SI
    std::string software;        // o programa e a versão
};

// Um resultado lido de volta. A malha não traz as curvas, que o formato não guarda.
struct Result {
    Mesh mesh;
    Solution solution;
    std::vector<Vector2> induction; // B em cada triângulo, em T
    RunRecord run;
};

// Os bytes não formam um resultado que esta versão sabe ler (format/RESULTS.md, seção 9).
class InvalidResult : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

// Os bytes do arquivo .vtkhdf com a malha, A, B, o estado e o histórico da solução.
[[nodiscard]] std::vector<std::byte> write_result(const Mesh& mesh, const Solution& solution,
                                                  const RunRecord& run);

// Lê os bytes de um .vtkhdf. Lança InvalidResult se eles não seguirem o formato.
[[nodiscard]] Result read_result(std::span<const std::byte> bytes);

// O resultado como VTU, o XML UnstructuredGrid do VTK, em texto (DESIGN, D44).
[[nodiscard]] std::string write_vtu(const Result& result);

} // namespace azfem
