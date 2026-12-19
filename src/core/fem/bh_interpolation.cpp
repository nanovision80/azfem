// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/fem/bh_interpolation.hpp"

#include "core/model/constants.hpp"
#include "core/model/problem.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <vector>

// Cúbica de Hermite por trechos com as inclinações de F. N. Fritsch e R. E. Carlson, "Monotone
// piecewise cubic interpolation", SIAM J. Numer. Anal. 17 (1980) 238–246 (DESIGN, D33). Num
// trecho de largura w, com t = (B − b_k)/w e as bases de Hermite h₀₀ = 2t³ − 3t² + 1,
// h₁₀ = t³ − 2t² + t, h₀₁ = −2t³ + 3t² e h₁₁ = t³ − t²:
//   H = h₀₀ H_k + h₁₀ w m_k + h₀₁ H_{k+1} + h₁₁ w m_{k+1}.
namespace azfem {

namespace {

constexpr double vacuum_reluctivity = 1.0 / vacuum_permeability;

using Basis = std::array<double, 4>; // h₀₀, h₁₀, h₀₁, h₁₁

Basis hermite(double position) {
    const double square = position * position;
    const double cube = square * position;
    return {(2.0 * cube) - (3.0 * square) + 1.0, cube - (2.0 * square) + position,
            (-2.0 * cube) + (3.0 * square), cube - square};
}

// Derivadas das bases em relação a t.
Basis hermite_derivative(double position) {
    const double square = position * position;
    return {(6.0 * square) - (6.0 * position), (3.0 * square) - (4.0 * position) + 1.0,
            (-6.0 * square) + (6.0 * position), (3.0 * square) - (2.0 * position)};
}

// Integrais das bases de 0 a t.
Basis hermite_integral(double position) {
    const double square = position * position;
    const double cube = square * position;
    const double fourth = cube * position;
    return {position - cube + (fourth / 2.0), (square / 2.0) - (2.0 * cube / 3.0) + (fourth / 4.0),
            cube - (fourth / 2.0), (fourth / 4.0) - (cube / 3.0)};
}

double width(const BhInterpolation& curve, std::size_t segment) {
    return curve.b.at(segment + 1) - curve.b.at(segment);
}

// Combina as bases com os valores e as inclinações das pontas do trecho.
double combine(const BhInterpolation& curve, std::size_t segment, const Basis& basis) {
    const double span = width(curve, segment);
    return (basis.at(0) * curve.h.at(segment)) + (basis.at(1) * span * curve.slope.at(segment)) +
           (basis.at(2) * curve.h.at(segment + 1)) +
           (basis.at(3) * span * curve.slope.at(segment + 1));
}

// Trecho que contém B, ou o número de trechos se B passar do último ponto.
std::size_t segment_of(const BhInterpolation& curve, double induction) {
    const auto after = std::ranges::upper_bound(curve.b, induction);
    const auto index = static_cast<std::size_t>(std::distance(curve.b.begin(), after));
    return index == 0 ? 0 : index - 1;
}

bool beyond_last_point(const BhInterpolation& curve, std::size_t segment) {
    return segment + 1 >= curve.b.size();
}

double position_in(const BhInterpolation& curve, std::size_t segment, double induction) {
    return (induction - curve.b.at(segment)) / width(curve, segment);
}

} // namespace

BhInterpolation interpolate(const BhCurve& curve) {
    BhInterpolation result{.b = curve.b, .h = curve.h, .slope = {}};
    const std::size_t points = curve.b.size();
    std::vector<double> secant;
    secant.reserve(points - 1);
    for (std::size_t segment = 0; segment + 1 < points; ++segment) {
        secant.push_back((curve.h.at(segment + 1) - curve.h.at(segment)) /
                         (curve.b.at(segment + 1) - curve.b.at(segment)));
    }
    // Passo 1: nas pontas, a inclinação do trecho vizinho; nos pontos internos, a média das duas.
    result.slope.assign(points, 0.0);
    result.slope.front() = secant.front();
    result.slope.back() = secant.back();
    for (std::size_t point = 1; point + 1 < points; ++point) {
        result.slope.at(point) = (secant.at(point - 1) + secant.at(point)) / 2.0;
    }
    // Passo 2: com α = m_k/Δ_k e β = m_{k+1}/Δ_k, a cúbica é monótona se α² + β² ≤ 9; fora disso,
    // as duas inclinações são reduzidas na mesma proporção até o círculo de raio 3. A curva já é
    // estritamente crescente (validação), então Δ_k > 0 e não há trecho plano.
    for (std::size_t segment = 0; segment + 1 < points; ++segment) {
        const double alpha = result.slope.at(segment) / secant.at(segment);
        const double beta = result.slope.at(segment + 1) / secant.at(segment);
        const double radius = std::hypot(alpha, beta);
        if (radius > 3.0) {
            const double scale = 3.0 / radius;
            result.slope.at(segment) = scale * alpha * secant.at(segment);
            result.slope.at(segment + 1) = scale * beta * secant.at(segment);
        }
    }
    return result;
}

double field_strength(const BhInterpolation& curve, double induction) {
    const auto segment = segment_of(curve, induction);
    if (beyond_last_point(curve, segment)) {
        return curve.h.back() + (vacuum_reluctivity * (induction - curve.b.back()));
    }
    return combine(curve, segment, hermite(position_in(curve, segment, induction)));
}

double differential_reluctivity(const BhInterpolation& curve, double induction) {
    const auto segment = segment_of(curve, induction);
    if (beyond_last_point(curve, segment)) {
        return vacuum_reluctivity;
    }
    // A derivada em t, dividida pela largura, dá a derivada em B.
    return combine(curve, segment, hermite_derivative(position_in(curve, segment, induction))) /
           width(curve, segment);
}

double energy_density(const BhInterpolation& curve, double induction) {
    const auto last = segment_of(curve, induction);
    double energy = 0.0;
    for (std::size_t segment = 0; segment < last && !beyond_last_point(curve, segment); ++segment) {
        energy += width(curve, segment) * combine(curve, segment, hermite_integral(1.0));
    }
    if (!beyond_last_point(curve, last)) {
        return energy +
               (width(curve, last) *
                combine(curve, last, hermite_integral(position_in(curve, last, induction))));
    }
    const double beyond = induction - curve.b.back();
    return energy + (curve.h.back() * beyond) + (vacuum_reluctivity * beyond * beyond / 2.0);
}

} // namespace azfem
