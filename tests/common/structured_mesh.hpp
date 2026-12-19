// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/mesh.hpp"

#include <cstddef>
#include <string>
#include <vector>

// Malhas estruturadas para os testes: refino exato e, no disco, nós exatamente sobre os círculos
// (DESIGN, D27).
namespace azfem::test {

// Quadrado [0, side]² com cells × cells quadrados, cada um partido em dois triângulos.
// Uma região, "square", e as curvas "bottom", "right", "top" e "left".
[[nodiscard]] Mesh square_mesh(double side, std::size_t cells);

// Uma camada do disco: o anel até `radius`, partido em `rings` anéis iguais.
struct DiscLayer {
    std::string region;
    double radius = 0.0;
    std::size_t rings = 0;
};

// Disco centrado na origem, com as camadas em ordem crescente de raio e `sectors` setores.
// O primeiro anel é um leque de triângulos em volta do centro. A borda externa é a curva "rim".
[[nodiscard]] Mesh disc_mesh(const std::vector<DiscLayer>& layers, std::size_t sectors);

} // namespace azfem::test
