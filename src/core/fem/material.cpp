// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/fem/material.hpp"

#include "core/fem/bh_interpolation.hpp"
#include "core/model/constants.hpp"
#include "core/model/problem.hpp"

#include <cmath>
#include <stdexcept>
#include <string>
#include <variant>

namespace azfem {

RegionModel region_model(const Problem& problem, const std::string& region) {
    const auto& data = problem.regions.at(region);
    RegionModel model;
    model.current_density = data.current_density.value_or(0.0);
    const auto& magnetic = problem.materials.at(data.material).magnetic;
    if (const auto* const linear = std::get_if<LinearMagnetic>(&magnetic)) {
        model.reluctivity = 1.0 / (vacuum_permeability * linear->mu_r);
    } else if (const auto* const curve = std::get_if<BhCurve>(&magnetic)) {
        model.curve = interpolate(*curve);
    } else {
        const auto& magnet = std::get<Magnet>(magnetic);
        if (!data.magnetization_direction.has_value()) {
            throw std::invalid_argument("a região \"" + region +
                                        "\" é de ímã e não tem direção de magnetização");
        }
        const double angle = data.magnetization_direction.value();
        model.reluctivity = 1.0 / (vacuum_permeability * magnet.mu_r);
        model.remanence = {.x = magnet.remanence * std::cos(angle),
                           .y = magnet.remanence * std::sin(angle)};
        model.magnet = true;
    }
    return model;
}

Reluctivity reluctivity(const RegionModel& model, double induction) {
    if (!model.curve.has_value()) {
        return {.secant = model.reluctivity, .differential = model.reluctivity};
    }
    const auto& curve = model.curve.value();
    const double differential = differential_reluctivity(curve, induction);
    // Com B = 0, ν = H/B tende à inclinação inicial da curva.
    const double secant =
        induction > 0.0 ? field_strength(curve, induction) / induction : differential;
    return {.secant = secant, .differential = differential};
}

} // namespace azfem
