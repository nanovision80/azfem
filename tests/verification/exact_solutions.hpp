// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/problem.hpp"
#include "core/post/fields.hpp"

// Soluções analíticas dos casos 1 e 2 da seção 7 do DESIGN.
namespace azfem::test {

// Caso 1: −∇²A = μ₀J no quadrado [0, side]², com A = 0 no contorno, pela série simples somada até
// o termo ímpar `last_term`.
struct SquareBar {
    double side = 0.0;            // m
    double current_density = 0.0; // A/m²
    int last_term = 0;
};

[[nodiscard]] double square_bar_potential(const SquareBar& bar, Point point); // Wb/m

// Cota, em L2 sobre o quadrado, do resto da série depois de `last_term`.
[[nodiscard]] double square_bar_truncation(const SquareBar& bar);

// Caso 2: condutor de raio `inner` com corrente I, retorno de −I no anel entre `outer_start` e
// `outer_end`, ar entre eles, μ_r = 1 em tudo e A = 0 em r = outer_end.
struct Coaxial {
    double inner = 0.0;       // m
    double outer_start = 0.0; // m
    double outer_end = 0.0;   // m
    double current = 0.0;     // A
};

[[nodiscard]] double coaxial_potential(const Coaxial& cable, Point point);  // Wb/m
[[nodiscard]] Vector2 coaxial_induction(const Coaxial& cable, Point point); // T
[[nodiscard]] double coaxial_energy(const Coaxial& cable);                  // J/m

} // namespace azfem::test
