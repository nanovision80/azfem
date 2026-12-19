// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// Constantes físicas: este é o único lugar onde elas são definidas.
namespace azfem {

// Permeabilidade magnética do vácuo μ₀, em N/A²: valor recomendado pelo CODATA 2022 (NIST).
// Desde a revisão do SI de 2019, μ₀ é medido e não vale mais exatamente 4π × 10⁻⁷ (DESIGN, D29).
inline constexpr double vacuum_permeability = 1.25663706127e-6;

} // namespace azfem
