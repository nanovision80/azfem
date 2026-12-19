// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/problem.hpp"

#include <vector>

// Curva H(B) interpolada pela cúbica monótona de Fritsch e Carlson (DESIGN, D33).
namespace azfem {

struct BhInterpolation {
    std::vector<double> b;     // T, a partir de 0, estritamente crescente
    std::vector<double> h;     // A/m, a partir de 0, estritamente crescente
    std::vector<double> slope; // dH/dB em cada ponto, em A/(m·T)
};

// Prepara a interpolação de uma curva já validada (format/SPEC.md, seção 7).
[[nodiscard]] BhInterpolation interpolate(const BhCurve& curve);

// H(B), em A/m, para B ≥ 0. Acima do último ponto, H cresce com a inclinação do vácuo, ν₀.
[[nodiscard]] double field_strength(const BhInterpolation& curve, double induction);

// dH/dB, a relutividade diferencial, em A/(m·T).
[[nodiscard]] double differential_reluctivity(const BhInterpolation& curve, double induction);

// w(B) = ∫₀ᴮ H db, a densidade de energia magnética, em J/m³ (DESIGN, D38).
[[nodiscard]] double energy_density(const BhInterpolation& curve, double induction);

} // namespace azfem
