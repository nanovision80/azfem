// SPDX-License-Identifier: GPL-3.0-or-later

// Triângulo P1 e relutividade (DESIGN, 4.2 e D30), conferidos com valores calculados à mão.

#include "core/fem/bh_interpolation.hpp"
#include "core/fem/material.hpp"
#include "core/fem/triangle_p1.hpp"
#include "core/model/constants.hpp"
#include "core/model/problem.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>

using azfem::Point;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

// Contas com poucos termos de ordem 1: o erro de arredondamento fica perto de 1e-16.
constexpr double tolerance = 1e-14;

const std::array<Point, 3> reference{Point{.x = 0.0, .y = 0.0}, Point{.x = 1.0, .y = 0.0},
                                     Point{.x = 0.0, .y = 1.0}};

} // namespace

TEST_CASE("área e gradientes do triângulo de referência", "[fem]") {
    const auto element = azfem::triangle_p1(reference);
    CHECK_THAT(element.area, WithinRel(0.5, tolerance));
    // N1 = 1 − x − y, N2 = x, N3 = y.
    CHECK_THAT(element.dn_dx.at(0), WithinRel(-1.0, tolerance));
    CHECK_THAT(element.dn_dy.at(0), WithinRel(-1.0, tolerance));
    CHECK_THAT(element.dn_dx.at(1), WithinRel(1.0, tolerance));
    CHECK_THAT(element.dn_dy.at(1), WithinAbs(0.0, tolerance));
    CHECK_THAT(element.dn_dx.at(2), WithinAbs(0.0, tolerance));
    CHECK_THAT(element.dn_dy.at(2), WithinRel(1.0, tolerance));
}

TEST_CASE("matriz e carga do triângulo de referência", "[fem]") {
    const auto element = azfem::triangle_p1(reference);
    const auto matrix = azfem::stiffness(element, 2.0);
    // ν · área · ∇N_i·∇N_j com ν = 2 e área = 1/2.
    const std::array<std::array<double, 3>, 3> expected{
        {{2.0, -1.0, -1.0}, {-1.0, 1.0, 0.0}, {-1.0, 0.0, 1.0}}};
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            CHECK_THAT(matrix.at(i).at(j), WithinAbs(expected.at(i).at(j), tolerance));
        }
    }
    const auto vector = azfem::load(element, 6.0);
    for (const double entry : vector) {
        CHECK_THAT(entry, WithinRel(1.0, tolerance)); // J · área / 3
    }
}

TEST_CASE("o sentido dos vértices não muda o elemento", "[fem]") {
    const std::array<Point, 3> clockwise{reference.at(0), reference.at(2), reference.at(1)};
    const auto element = azfem::triangle_p1(clockwise);
    CHECK_THAT(element.area, WithinRel(0.5, tolerance));
    const auto matrix = azfem::stiffness(element, 1.0);
    CHECK_THAT(matrix.at(0).at(0), WithinRel(1.0, tolerance));
    CHECK_THAT(matrix.at(1).at(1), WithinRel(0.5, tolerance));
    CHECK_THAT(matrix.at(1).at(2), WithinAbs(0.0, tolerance));
}

TEST_CASE("cada linha da matriz soma zero: um potencial constante não gera campo", "[fem]") {
    const std::array<Point, 3> skewed{Point{.x = 0.3, .y = -0.2}, Point{.x = 2.1, .y = 0.4},
                                      Point{.x = 0.9, .y = 1.7}};
    const auto matrix = azfem::stiffness(azfem::triangle_p1(skewed), 3.0);
    for (std::size_t i = 0; i < 3; ++i) {
        const auto& row = matrix.at(i);
        // O termo da diagonal é o maior da linha e dá a escala do arredondamento.
        CHECK_THAT(row.at(0) + row.at(1) + row.at(2), WithinAbs(0.0, tolerance * row.at(i)));
    }
}

TEST_CASE("material linear: ν constante e igual nas duas formas", "[fem][material]") {
    azfem::Problem problem;
    problem.materials["iron"] = {.magnetic = azfem::LinearMagnetic{.mu_r = 2.0}};
    problem.regions["core"].material = "iron";
    problem.regions["core"].current_density = 3e6;
    const auto model = azfem::region_model(problem, "core");
    CHECK_THAT(model.current_density, WithinRel(3e6, tolerance));
    const auto values = azfem::reluctivity(model, 1.7);
    CHECK_THAT(values.secant, WithinRel(1.0 / (2.0 * azfem::vacuum_permeability), tolerance));
    CHECK_THAT(values.differential, WithinRel(values.secant, tolerance));
}

TEST_CASE("curva B-H: ν secante é H/B e a diferencial é dH/dB", "[fem][material]") {
    azfem::Problem problem;
    const azfem::BhCurve data{.b = {0.0, 1.0, 2.0}, .h = {0.0, 100.0, 1000.0}};
    problem.materials["steel"] = {.magnetic = data};
    problem.regions["core"].material = "steel";
    const auto model = azfem::region_model(problem, "core");
    CHECK(model.curve.has_value());
    const auto curve = azfem::interpolate(data);
    const auto values = azfem::reluctivity(model, 1.5);
    CHECK_THAT(values.secant, WithinRel(azfem::field_strength(curve, 1.5) / 1.5, tolerance));
    CHECK_THAT(values.differential,
               WithinRel(azfem::differential_reluctivity(curve, 1.5), tolerance));
    // Com B = 0, ν tende à inclinação inicial da curva.
    const auto at_zero = azfem::reluctivity(model, 0.0);
    CHECK_THAT(at_zero.secant, WithinRel(azfem::differential_reluctivity(curve, 0.0), tolerance));
}

TEST_CASE("ímã: ν de recuo e remanência na direção da região", "[fem][material]") {
    azfem::Problem problem;
    problem.materials["ndfeb"] = {.magnetic = azfem::Magnet{.remanence = 1.2, .mu_r = 1.05}};
    problem.regions["pole"].material = "ndfeb";
    problem.regions["pole"].magnetization_direction = std::numbers::pi / 6.0; // 30°
    const auto model = azfem::region_model(problem, "pole");
    CHECK(model.magnet);
    CHECK_THAT(model.reluctivity, WithinRel(1.0 / (1.05 * azfem::vacuum_permeability), tolerance));
    CHECK_THAT(model.remanence.x, WithinRel(1.2 * std::sqrt(3.0) / 2.0, tolerance));
    CHECK_THAT(model.remanence.y, WithinRel(0.6, tolerance));
}

TEST_CASE("ímã sem direção de magnetização é recusado", "[fem][material]") {
    azfem::Problem problem;
    problem.materials["ndfeb"] = {.magnetic = azfem::Magnet{.remanence = 1.2, .mu_r = 1.05}};
    problem.regions["pole"].material = "ndfeb";
    CHECK_THROWS_AS((void)azfem::region_model(problem, "pole"), std::invalid_argument);
}
