// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/model/problem.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace azfem {

// Nomes das técnicas do método não linear no formato (format/SPEC.md, seção 10).
inline constexpr std::array nonlinear_method_names{
    std::pair{NonlinearMethod::newton, std::string_view{"newton"}},
    std::pair{NonlinearMethod::fixed_point, std::string_view{"fixed_point"}},
};

[[nodiscard]] inline std::string_view name_of(NonlinearMethod method) {
    const auto* const entry = std::ranges::find(
        nonlinear_method_names, method, &decltype(nonlinear_method_names)::value_type::first);
    if (entry == nonlinear_method_names.end()) {
        throw std::logic_error("técnica não linear sem nome no formato");
    }
    return entry->second;
}

// Lança std::logic_error para um nome desconhecido, o que não acontece depois da validação
// pelo esquema.
[[nodiscard]] inline NonlinearMethod nonlinear_method_named(std::string_view name) {
    const auto* const entry = std::ranges::find(
        nonlinear_method_names, name, &decltype(nonlinear_method_names)::value_type::second);
    if (entry == nonlinear_method_names.end()) {
        throw std::logic_error("técnica não linear desconhecida: " + std::string(name));
    }
    return entry->first;
}

} // namespace azfem
