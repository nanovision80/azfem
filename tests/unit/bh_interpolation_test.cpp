// SPDX-License-Identifier: GPL-3.0-or-later

// Curva B-H pela cúbica monótona de Fritsch e Carlson (DESIGN, D33 e D38).

#include "core/fem/bh_interpolation.hpp"
#include "core/model/constants.hpp"
#include "core/model/problem.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cstddef>

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

// A curva do exemplo do formato: saturação forte entre 1,5 T e 1,8 T.
azfem::BhCurve steel() {
    return {.b = {0.0, 0.8, 1.2, 1.5, 1.8}, .h = {0.0, 120.0, 350.0, 1500.0, 11000.0}};
}

// Avaliar um polinômio cúbico erra poucos ulps: 10⁻¹² relativo deixa folga.
constexpr double tolerance = 1e-12;

// ∫₀ᴮ H db pela regra de Simpson com muitos passos, para conferir a integral exata.
double simpson_energy(const azfem::BhInterpolation& curve, double induction) {
    constexpr std::size_t steps = 20000;
    const double width = induction / static_cast<double>(steps);
    double sum = azfem::field_strength(curve, 0.0) + azfem::field_strength(curve, induction);
    for (std::size_t i = 1; i < steps; ++i) {
        const double weight = (i % 2 == 1) ? 4.0 : 2.0;
        sum += weight * azfem::field_strength(curve, width * static_cast<double>(i));
    }
    return sum * width / 3.0;
}

} // namespace

TEST_CASE("a curva interpolada passa pelos pontos dados", "[bh]") {
    const auto curve = azfem::interpolate(steel());
    for (std::size_t i = 0; i < steel().b.size(); ++i) {
        CHECK_THAT(azfem::field_strength(curve, steel().b.at(i)),
                   WithinAbs(steel().h.at(i), tolerance * steel().h.back()));
    }
}

TEST_CASE("a curva interpolada é monótona e tem derivada contínua", "[bh]") {
    const auto curve = azfem::interpolate(steel());
    double previous = -1.0;
    for (int step = 0; step <= 2000; ++step) {
        const double induction = 2.0 * step / 2000.0;
        const double field = azfem::field_strength(curve, induction);
        CHECK(field > previous);
        CHECK(azfem::differential_reluctivity(curve, induction) > 0.0);
        previous = field;
    }
    // Nos pontos internos, a derivada dos dois lados coincide até a ordem do afastamento.
    constexpr double offset = 1e-9;
    for (std::size_t i = 1; i + 1 < steel().b.size(); ++i) {
        const double left = azfem::differential_reluctivity(curve, steel().b.at(i) - offset);
        const double right = azfem::differential_reluctivity(curve, steel().b.at(i) + offset);
        CHECK_THAT(left, WithinRel(right, 1e-5));
    }
}

TEST_CASE("a derivada confere com diferenças finitas de H", "[bh]") {
    const auto curve = azfem::interpolate(steel());
    constexpr double step = 1e-6;
    for (const double induction : {0.3, 1.0, 1.35, 1.7, 2.5}) {
        const double centered = (azfem::field_strength(curve, induction + step) -
                                 azfem::field_strength(curve, induction - step)) /
                                (2.0 * step);
        CHECK_THAT(azfem::differential_reluctivity(curve, induction), WithinRel(centered, 1e-6));
    }
}

TEST_CASE("acima do último ponto H cresce com a inclinação do vácuo", "[bh]") {
    const auto curve = azfem::interpolate(steel());
    const double vacuum = 1.0 / azfem::vacuum_permeability;
    CHECK_THAT(azfem::field_strength(curve, 2.3), WithinRel(11000.0 + (vacuum * 0.5), tolerance));
    CHECK_THAT(azfem::differential_reluctivity(curve, 2.3), WithinRel(vacuum, tolerance));
}

TEST_CASE("uma curva linear é reproduzida exatamente", "[bh]") {
    const auto curve =
        azfem::interpolate({.b = {0.0, 0.5, 1.0, 2.0}, .h = {0.0, 50.0, 100.0, 200.0}});
    for (const double induction : {0.1, 0.7, 1.3, 1.9}) {
        CHECK_THAT(azfem::field_strength(curve, induction),
                   WithinRel(100.0 * induction, tolerance));
        CHECK_THAT(azfem::differential_reluctivity(curve, induction), WithinRel(100.0, tolerance));
    }
}

TEST_CASE("a densidade de energia é a integral de H", "[bh]") {
    const auto curve = azfem::interpolate(steel());
    // Simpson com 20 000 passos erra cerca de 10⁻¹² nos trechos cúbicos; o salto de derivada no
    // último ponto, a 1,8 T, limita a precisão dele a cerca de 10⁻⁸ relativo.
    for (const double induction : {0.5, 1.2, 1.65, 2.2}) {
        CHECK_THAT(azfem::energy_density(curve, induction),
                   WithinRel(simpson_energy(curve, induction), 1e-7));
    }
    CHECK_THAT(azfem::energy_density(curve, 0.0), WithinAbs(0.0, tolerance));
}
