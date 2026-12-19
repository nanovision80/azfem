// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>

namespace azfem {

// Solução do problema magnetostático. Não convergir não é erro: é um estado do resultado, com o
// histórico preservado (DESIGN, D5).
struct Solution {
    std::vector<double> potential; // A em cada nó da malha, em Wb/m
    bool converged = false;        // ‖r‖/‖r₀‖ ficou abaixo da tolerância
    // ‖r‖/‖r₀‖ antes da primeira iteração, que vale 1, e depois de cada uma.
    std::vector<double> residual_history;
};

} // namespace azfem
