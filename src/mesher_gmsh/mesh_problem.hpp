// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"

namespace azfem {

// Gera a malha de triângulos P1 do problema com o Gmsh (DESIGN, D7), com o tamanho de
// problem.mesh_size. Os nós ficam em ordem determinística e os triângulos, no sentido
// anti-horário. O Gmsh guarda estado global: não chame esta função de duas threads ao mesmo tempo.
[[nodiscard]] Mesh mesh_problem(const Problem& problem);

} // namespace azfem
