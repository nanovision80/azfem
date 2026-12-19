// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/post/fields.hpp"

#include <functional>
#include <vector>

// Normas para a verificação (DESIGN, D27), integradas pela regra de Dunavant de grau 5.
namespace azfem::test {

// ‖u_h − u‖ em L2, com u_h interpolado linearmente a partir dos valores nos nós.
[[nodiscard]] double l2_error(const Mesh& mesh, const std::vector<double>& nodal,
                              const std::function<double(Point)>& exact);

// ‖u‖ em L2 sobre a malha.
[[nodiscard]] double l2_norm(const Mesh& mesh, const std::function<double(Point)>& exact);

// ‖v_h − v‖ em L2, com v_h constante em cada triângulo.
[[nodiscard]] double l2_error(const Mesh& mesh, const std::vector<Vector2>& per_triangle,
                              const std::function<Vector2(Point)>& exact);

// Ordem observada entre dois erros com o passo da malha dividido por dois.
[[nodiscard]] double observed_order(double coarse_error, double fine_error);

} // namespace azfem::test
