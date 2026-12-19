// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/post/fields.hpp"

#include "core/fem/bh_interpolation.hpp"
#include "core/fem/material.hpp"
#include "core/fem/triangle_p1.hpp"
#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/model/solution.hpp"

#include <cmath>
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
    std::vector<RegionModel> models;
    models.reserve(mesh.regions.size());
    for (const auto& region : mesh.regions) {
        models.push_back(region_model(problem, region));
        if (models.back().magnet) {
            // Com ímãs, a grandeza útil é a coenergia, que fica para quando houver torque (D38).
            throw UnsupportedMaterial("a energia de problemas com ímã ainda não é calculada");
        }
    }
    const auto induction = flux_density(mesh, solution);
    double per_length = 0.0;
    for (std::size_t triangle = 0; triangle < mesh.triangles.size(); ++triangle) {
        const auto& model = models.at(mesh.triangle_regions.at(triangle));
        const double magnitude = std::hypot(induction.at(triangle).x, induction.at(triangle).y);
        // w(B) = ∫₀ᴮ H db: exata para a curva interpolada e ½νB² nos materiais lineares (D38).
        const double density = model.curve.has_value()
                                   ? energy_density(model.curve.value(), magnitude)
                                   : 0.5 * model.reluctivity * magnitude * magnitude;
        per_length += density * triangle_p1(vertices(mesh, triangle)).area;
    }
    return problem.depth * per_length;
}

} // namespace azfem
