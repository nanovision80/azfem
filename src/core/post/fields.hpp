// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/model/solution.hpp"

#include <vector>

namespace azfem {

struct Vector2 {
    double x = 0.0;
    double y = 0.0;
};

// Indução magnética em cada triângulo, em T: B = (∂A/∂y, −∂A/∂x), constante no P1 (DESIGN, 4.2).
[[nodiscard]] std::vector<Vector2> flux_density(const Mesh& mesh, const Solution& solution);

// Energia magnética armazenada, em J: profundidade × Σ ½ ν |B|² · área, para materiais lineares.
[[nodiscard]] double magnetic_energy(const Problem& problem, const Mesh& mesh,
                                     const Solution& solution);

} // namespace azfem
