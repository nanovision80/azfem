// SPDX-License-Identifier: GPL-3.0-or-later

// Triângulo P1 e relutividade (DESIGN, 4.2 e D30), conferidos com valores calculados à mão.

#include "core/fem/reluctivity.hpp"
#include "core/fem/triangle_p1.hpp"
#include "core/model/constants.hpp"
#include "core/model/problem.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <array>
#include <cstddef>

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

TEST_CASE("relutividade de material linear", "[fem]") {
    azfem::Problem problem;
    problem.materials["iron"] = {.magnetic = azfem::LinearMagnetic{.mu_r = 2.0}};
    problem.regions["core"].material = "iron";
    CHECK_THAT(azfem::reluctivity(problem, "core"),
               WithinRel(1.0 / (2.0 * azfem::vacuum_permeability), tolerance));
}

TEST_CASE("curva B-H é recusada até o M3", "[fem]") {
    azfem::Problem problem;
    problem.materials["steel"] = {.magnetic = azfem::BhCurve{.b = {0.0, 1.0}, .h = {0.0, 100.0}}};
    problem.regions["core"].material = "steel";
    CHECK_THROWS_AS((void)azfem::reluctivity(problem, "core"), azfem::UnsupportedMaterial);
}
