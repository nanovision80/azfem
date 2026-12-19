// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/model/solution.hpp"

#include <stdexcept>
#include <vector>

namespace azfem {

// O sistema não pode ser resolvido: potencial sem condição em alguma parte do domínio, curva de
// contorno fora da malha ou nó com potenciais de contorno diferentes (D32).
class SolveError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

// Magnetostática da seção 4.2 do DESIGN: resolve K d = r e atualiza A ← A + α d, com K tangente
// (Newton) ou secante (ponto fixo), conforme problem.solver, e α pela busca linear interna. Para
// quando ‖r‖/‖r₀‖ fica abaixo da tolerância ou ao chegar a max_iterations; não convergir fica
// registrado em Solution, e não é erro (D5).
[[nodiscard]] Solution solve_magnetostatic(const Problem& problem, const Mesh& mesh);

// Resíduo r(A) da seção 4.2 em cada nó, para o potencial dado em cada nó. As linhas dos nós com
// Dirichlet também são calculadas; o solver as ignora.
[[nodiscard]] std::vector<double> magnetostatic_residual(const Problem& problem, const Mesh& mesh,
                                                         const std::vector<double>& potential);

// A matriz tangente de Newton, K = −∂r/∂A, aplicada a `direction`, em cada nó. Serve para conferir
// a tangente contra diferenças finitas do resíduo (DESIGN, D37).
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): estado e direção; trocá-los muda tudo.
[[nodiscard]] std::vector<double> tangent_product(const Problem& problem, const Mesh& mesh,
                                                  const std::vector<double>& potential,
                                                  const std::vector<double>& direction);

} // namespace azfem
