// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/fem/reluctivity.hpp"

#include "core/model/constants.hpp"
#include "core/model/problem.hpp"

#include <string>
#include <variant>

namespace azfem {

double reluctivity(const Problem& problem, const std::string& region) {
    const auto& material_name = problem.regions.at(region).material;
    const auto& material = problem.materials.at(material_name);
    if (const auto* const linear = std::get_if<LinearMagnetic>(&material.magnetic)) {
        return 1.0 / (vacuum_permeability * linear->mu_r);
    }
    throw UnsupportedMaterial("o material \"" + material_name +
                              "\" tem curva B-H, que esta versão ainda não resolve");
}

} // namespace azfem
