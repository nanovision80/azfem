// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <span>
#include <string_view>

namespace azfem {

// Conversão de uma unidade aceita pelo formato para SI (format/SPEC.md, seção 9). O valor é
// multiplicado por `numerator` e dividido por `denominator`, ambos exatos em double: assim um
// submúltiplo como mm sai corretamente arredondado (60 mm dá 0,06 m, e não 0,060000000000000005).
struct UnitFactor {
    std::string_view unit;
    double numerator = 1.0;
    double denominator = 1.0;
};

// Unidades SI que o formato usa ao gravar (DESIGN, D23).
inline constexpr std::string_view si_length = "m";
inline constexpr std::string_view si_current_density = "A/m2";
inline constexpr std::string_view si_induction = "T";
inline constexpr std::string_view si_magnetic_field = "A/m";
inline constexpr std::string_view si_vector_potential = "Wb/m";
inline constexpr std::string_view si_angle = "rad";

// Todas as unidades aceitas pelo formato. A lista de cada grandeza pertence ao esquema; um
// teste confere que as duas coincidem.
[[nodiscard]] std::span<const UnitFactor> unit_factors();

// Converte `value`, escrito em `unit`, para SI. Lança std::logic_error se a unidade não for
// conhecida, o que não acontece depois da validação pelo esquema.
[[nodiscard]] double to_si(double value, std::string_view unit);

} // namespace azfem
