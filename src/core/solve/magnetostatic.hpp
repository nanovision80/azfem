// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/model/solution.hpp"

#include <stdexcept>

namespace azfem {

// O sistema não pode ser resolvido: potencial sem condição em alguma parte do domínio, curva de
// contorno fora da malha ou nó com potenciais de contorno diferentes (D32).
class SolveError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

// Magnetostática linear: monta K A = f com a matriz secante e a carga da seção 4.2 do DESIGN,
// impõe as condições de Dirichlet por eliminação e resolve por fatoração direta (D8, D30).
// As opções vêm de problem.solver; no M2 só há materiais lineares.
[[nodiscard]] Solution solve_magnetostatic(const Problem& problem, const Mesh& mesh);

} // namespace azfem
