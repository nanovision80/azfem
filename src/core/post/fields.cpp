// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/post/fields.hpp"

#include "core/fem/reluctivity.hpp"
#include "core/fem/triangle_p1.hpp"
#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/model/solution.hpp"

#include <cstddef>
#include <vector>

namespace azfem {

std::vector<Vector2> flux_density(const Mesh& mesh, const Solution& solution) {
    std::vector<Vector2> induction;
    induction.reserve(mesh.triangles.size());
    for (std::size_t triangle = 0; triangle < mesh.triangles.size(); ++triangle) {
        const auto element = triangle_p1(vertices(mesh, triangle));
        const auto& nodes = mesh.triangles.at(triangle);
        double da_dx = 0.0;
        double da_dy = 0.0;
        for (std::size_t i = 0; i < 3; ++i) {
            const double potential = solution.potential.at(nodes.at(i));
            da_dx += potential * element.dn_dx.at(i);
            da_dy += potential * element.dn_dy.at(i);
        }
        induction.push_back({.x = da_dy, .y = -da_dx});
    }
    return induction;
}

double magnetic_energy(const Problem& problem, const Mesh& mesh, const Solution& solution) {
    std::vector<double> region_reluctivity;
    region_reluctivity.reserve(mesh.regions.size());
    for (const auto& region : mesh.regions) {
        region_reluctivity.push_back(reluctivity(problem, region));
    }
    const auto induction = flux_density(mesh, solution);
    double per_length = 0.0;
    for (std::size_t triangle = 0; triangle < mesh.triangles.size(); ++triangle) {
        const auto& field = induction.at(triangle);
        const double squared = (field.x * field.x) + (field.y * field.y);
        per_length += 0.5 * region_reluctivity.at(mesh.triangle_regions.at(triangle)) * squared *
                      triangle_p1(vertices(mesh, triangle)).area;
    }
    return problem.depth * per_length;
}

} // namespace azfem
