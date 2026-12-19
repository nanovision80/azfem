// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/problem.hpp"

#include <stdexcept>
#include <string>

namespace azfem {

// Material que o solver linear ainda não resolve: curva B-H, até o M3 (DESIGN, D30).
class UnsupportedMaterial : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

// Relutividade ν = 1 / (μ₀ μ_r) do material da região, em m/H.
// Lança UnsupportedMaterial se o material tiver curva B-H.
[[nodiscard]] double reluctivity(const Problem& problem, const std::string& region);

} // namespace azfem
