// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/problem.hpp"

#include <array>

// Triângulo P1: funções de forma lineares N_i, com gradiente constante no elemento, de modo que
// as integrais da formulação têm forma fechada (DESIGN, 4.2).
namespace azfem {

using ElementMatrix = std::array<std::array<double, 3>, 3>;
using ElementVector = std::array<double, 3>;

struct TriangleP1 {
    double area = 0.0;     // m², sempre positiva
    ElementVector dn_dx{}; // ∂N_i/∂x, em 1/m
    ElementVector dn_dy{}; // ∂N_i/∂y, em 1/m
};

// Área e gradientes das funções de forma. Vale para vértices em qualquer sentido.
[[nodiscard]] TriangleP1 triangle_p1(const std::array<Point, 3>& vertices);

// K_ij = ∫ ν ∇N_i · ∇N_j, a matriz secante da seção 4.2 do DESIGN, com ν constante no elemento.
[[nodiscard]] ElementMatrix stiffness(const TriangleP1& element, double reluctivity);

// f_i = ∫ J N_i = J · área / 3, com J uniforme no elemento (DESIGN, 4.2).
[[nodiscard]] ElementVector load(const TriangleP1& element, double current_density);

} // namespace azfem
