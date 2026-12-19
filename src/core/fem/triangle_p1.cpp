// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/fem/triangle_p1.hpp"

#include "core/model/problem.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace azfem {

// Elemento triangular linear (O. C. Zienkiewicz, R. L. Taylor e J. Z. Zhu, The Finite Element
// Method: Its Basis and Fundamentals): N_i = (a_i + b_i x + c_i y) / (2Δ), com
// b_i = y_j − y_k e c_i = x_k − x_j para (i, j, k) em rodízio e 2Δ o dobro da área com sinal.
// Usar 2Δ com sinal nos gradientes e |Δ| na área deixa o resultado igual nos dois sentidos.
TriangleP1 triangle_p1(const std::array<Point, 3>& vertices) {
    const auto& [first, second, third] = vertices;
    const double double_area =
        ((second.x - first.x) * (third.y - first.y)) - ((third.x - first.x) * (second.y - first.y));
    if (!(std::abs(double_area) > 0.0)) {
        throw std::invalid_argument("triângulo degenerado, com área nula");
    }
    TriangleP1 element{.area = std::abs(double_area) / 2.0};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto& next = vertices.at((i + 1) % 3);
        const auto& after = vertices.at((i + 2) % 3);
        element.dn_dx.at(i) = (next.y - after.y) / double_area;
        element.dn_dy.at(i) = (after.x - next.x) / double_area;
    }
    return element;
}

ElementMatrix stiffness(const TriangleP1& element, double reluctivity) {
    ElementMatrix matrix{};
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            matrix.at(i).at(j) = reluctivity * element.area *
                                 ((element.dn_dx.at(i) * element.dn_dx.at(j)) +
                                  (element.dn_dy.at(i) * element.dn_dy.at(j)));
        }
    }
    return matrix;
}

ElementVector load(const TriangleP1& element, double current_density) {
    const double share = current_density * element.area / 3.0;
    return {share, share, share};
}

} // namespace azfem
