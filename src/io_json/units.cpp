// SPDX-License-Identifier: GPL-3.0-or-later

#include "io_json/units.hpp"

#include <algorithm>
#include <array>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace azfem {

namespace {

// Lista de format/SPEC.md, seção 9. Os fatores são definições exatas: 1 mm = 1/1000 m,
// 1 A/mm² = 10⁶ A/m² e 1° = π/180 rad, este último com π arredondado para double.
constexpr std::array factors{
    UnitFactor{.unit = si_length, .numerator = 1.0, .denominator = 1.0},
    UnitFactor{.unit = "mm", .numerator = 1.0, .denominator = 1000.0},
    UnitFactor{.unit = si_current_density, .numerator = 1.0, .denominator = 1.0},
    UnitFactor{.unit = "A/mm2", .numerator = 1e6, .denominator = 1.0},
    UnitFactor{.unit = si_induction, .numerator = 1.0, .denominator = 1.0},
    UnitFactor{.unit = si_magnetic_field, .numerator = 1.0, .denominator = 1.0},
    UnitFactor{.unit = si_vector_potential, .numerator = 1.0, .denominator = 1.0},
    UnitFactor{.unit = si_angle, .numerator = 1.0, .denominator = 1.0},
    UnitFactor{.unit = "deg", .numerator = std::numbers::pi, .denominator = 180.0},
};

} // namespace

std::span<const UnitFactor> unit_factors() { return factors; }

double to_si(double value, std::string_view unit) {
    const auto* const factor = std::ranges::find(factors, unit, &UnitFactor::unit);
    if (factor == factors.end()) {
        throw std::logic_error("unidade desconhecida: " + std::string(unit));
    }
    return (value * factor->numerator) / factor->denominator;
}

} // namespace azfem
