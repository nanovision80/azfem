// SPDX-License-Identifier: GPL-3.0-or-later

#include "structured_mesh.hpp"

#include "core/model/mesh.hpp"

#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

namespace azfem::test {

Mesh square_mesh(double side, std::size_t cells) {
    Mesh mesh;
    const auto node = [cells](std::size_t column, std::size_t row) {
        return (row * (cells + 1)) + column;
    };
    for (std::size_t row = 0; row <= cells; ++row) {
        for (std::size_t column = 0; column <= cells; ++column) {
            mesh.nodes.push_back(
                {.x = side * static_cast<double>(column) / static_cast<double>(cells),
                 .y = side * static_cast<double>(row) / static_cast<double>(cells)});
        }
    }
    for (std::size_t row = 0; row < cells; ++row) {
        for (std::size_t column = 0; column < cells; ++column) {
            const auto lower_left = node(column, row);
            const auto lower_right = node(column + 1, row);
            const auto upper_right = node(column + 1, row + 1);
            const auto upper_left = node(column, row + 1);
            mesh.triangles.push_back({lower_left, lower_right, upper_right});
            mesh.triangles.push_back({lower_left, upper_right, upper_left});
        }
    }
    mesh.regions = {"square"};
    mesh.triangle_regions.assign(mesh.triangles.size(), 0);
    for (std::size_t i = 0; i <= cells; ++i) {
        mesh.curve_nodes["bottom"].push_back(node(i, 0));
        mesh.curve_nodes["right"].push_back(node(cells, i));
        mesh.curve_nodes["top"].push_back(node(i, cells));
        mesh.curve_nodes["left"].push_back(node(0, i));
    }
    return mesh;
}

Mesh disc_mesh(const std::vector<DiscLayer>& layers, std::size_t sectors) {
    Mesh mesh;
    mesh.nodes.push_back({.x = 0.0, .y = 0.0});
    std::vector<std::size_t> ring_region; // região dos triângulos que terminam em cada anel
    double inner_radius = 0.0;
    for (std::size_t layer = 0; layer < layers.size(); ++layer) {
        mesh.regions.push_back(layers.at(layer).region);
        const auto& current = layers.at(layer);
        for (std::size_t ring = 1; ring <= current.rings; ++ring) {
            const double radius =
                inner_radius + ((current.radius - inner_radius) * static_cast<double>(ring) /
                                static_cast<double>(current.rings));
            for (std::size_t sector = 0; sector < sectors; ++sector) {
                const double angle = 2.0 * std::numbers::pi * static_cast<double>(sector) /
                                     static_cast<double>(sectors);
                mesh.nodes.push_back(
                    {.x = radius * std::cos(angle), .y = radius * std::sin(angle)});
            }
            ring_region.push_back(layer);
        }
        inner_radius = current.radius;
    }
    // Nó do setor `sector` no anel `ring`, contando os anéis a partir de 1.
    const auto node = [sectors](std::size_t ring, std::size_t sector) {
        return 1 + ((ring - 1) * sectors) + (sector % sectors);
    };
    for (std::size_t sector = 0; sector < sectors; ++sector) {
        mesh.triangles.push_back({0, node(1, sector), node(1, sector + 1)});
        mesh.triangle_regions.push_back(ring_region.front());
    }
    for (std::size_t ring = 1; ring < ring_region.size(); ++ring) {
        for (std::size_t sector = 0; sector < sectors; ++sector) {
            mesh.triangles.push_back(
                {node(ring, sector), node(ring + 1, sector), node(ring + 1, sector + 1)});
            mesh.triangles.push_back(
                {node(ring, sector), node(ring + 1, sector + 1), node(ring, sector + 1)});
            mesh.triangle_regions.push_back(ring_region.at(ring));
            mesh.triangle_regions.push_back(ring_region.at(ring));
        }
    }
    for (std::size_t sector = 0; sector < sectors; ++sector) {
        mesh.curve_nodes["rim"].push_back(node(ring_region.size(), sector));
    }
    return mesh;
}

} // namespace azfem::test
