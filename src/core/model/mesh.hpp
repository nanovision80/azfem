// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/problem.hpp"

#include <array>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace azfem {

// Malha de triângulos P1, a fronteira entre o malhador e o solver (DESIGN, 3.1).
struct Mesh {
    std::vector<Point> nodes;                          // m
    std::vector<std::array<std::size_t, 3>> triangles; // índices em nodes
    std::vector<std::string> regions;                  // nomes das regiões do problema
    std::vector<std::size_t> triangle_regions; // região de cada triângulo, índice em regions
    std::map<std::string, std::vector<std::size_t>> curve_nodes; // nós sobre cada curva
};

// Os três vértices de um triângulo da malha.
[[nodiscard]] inline std::array<Point, 3> vertices(const Mesh& mesh, std::size_t triangle) {
    const auto& nodes = mesh.triangles.at(triangle);
    return {mesh.nodes.at(nodes.at(0)), mesh.nodes.at(nodes.at(1)), mesh.nodes.at(nodes.at(2))};
}

} // namespace azfem
