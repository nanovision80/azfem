// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/fem/bh_interpolation.hpp"
#include "core/model/problem.hpp"

#include <optional>
#include <stdexcept>
#include <string>

namespace azfem {

// Pedido que esta versão ainda não atende, como a energia com ímãs (DESIGN, D38).
class UnsupportedMaterial : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

// O que o solver precisa de uma região: a curva B-H ou ν constante, a remanência e a fonte.
struct RegionModel {
    std::optional<BhInterpolation> curve; // materiais com curva B-H
    double reluctivity = 0.0;             // ν dos materiais lineares e dos ímãs, em m/H
    Vector2 remanence;                    // B_r dos ímãs, em T
    bool magnet = false;
    double current_density = 0.0; // A/m²
};

// Lança std::invalid_argument se um ímã não tiver direção de magnetização, o que a validação
// da entrada impede.
[[nodiscard]] RegionModel region_model(const Problem& problem, const std::string& region);

// ν = |H|/|B|, a relutividade secante, e dH/dB, a diferencial, em m/H, para |B| dado em T.
// Nos materiais lineares e nos ímãs, as duas são iguais e constantes.
struct Reluctivity {
    double secant = 0.0;
    double differential = 0.0;
};

[[nodiscard]] Reluctivity reluctivity(const RegionModel& model, double induction);

} // namespace azfem
