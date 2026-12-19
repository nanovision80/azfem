// SPDX-License-Identifier: GPL-3.0-or-later

#include "exact_solutions.hpp"

#include "core/model/constants.hpp"
#include "core/model/problem.hpp"
#include "core/post/fields.hpp"

#include <cmath>
#include <numbers>

namespace azfem::test {

// A = μ₀J·u, com −∇²u = 1 em [0, a]² e u = 0 no contorno. Separação de variáveis: a solução
// particular x(a − x)/2 anula u em x = 0 e x = a; a correção harmônica sin·cosh anula u em y = 0 e
// y = a, usando a série de senos x(a − x)/2 = Σ_{n ímpar} 4a²/(π³n³) sin(nπx/a). Resulta
//   u = x(a − x)/2 − Σ_{n ímpar} 4a²/(π³n³) sin(nπx/a) cosh(nπ(y − a/2)/a) / cosh(nπ/2),
// a mesma função de tensão da torção de uma barra retangular (S. Timoshenko e J. N. Goodier,
// Theory of Elasticity). A série simples converge muito mais rápido que a dupla.
double square_bar_potential(const SquareBar& bar, Point point) {
    const double along_x = point.x / bar.side;
    const double offset = std::abs((point.y / bar.side) - 0.5); // |y/a − 1/2| ≤ 1/2
    double series = 0.0;
    for (int term = 1; term <= bar.last_term; term += 2) {
        const double wave = std::numbers::pi * static_cast<double>(term);
        // cosh(wave·offset)/cosh(wave/2), com exponenciais negativas que não estouram.
        const double ratio = (std::exp(wave * (offset - 0.5)) + std::exp(-wave * (offset + 0.5))) /
                             (1.0 + std::exp(-wave));
        series += std::sin(wave * along_x) * ratio / (wave * wave * wave);
    }
    const double shape = bar.side * bar.side * ((along_x * (1.0 - along_x) / 2.0) - (4.0 * series));
    return vacuum_permeability * bar.current_density * shape;
}

// Em cada ponto, o resto é no máximo Σ_{n ímpar > N} 4a²/(π³n³) ≤ a²/(π³N²) vezes μ₀J; em L2
// sobre o quadrado, multiplica-se pela raiz da área, a.
double square_bar_truncation(const SquareBar& bar) {
    const auto terms = static_cast<double>(bar.last_term);
    const double pi_cubed = std::numbers::pi * std::numbers::pi * std::numbers::pi;
    return vacuum_permeability * bar.current_density * bar.side * bar.side * bar.side /
           (pi_cubed * terms * terms);
}

// Lei de Ampère em simetria cilíndrica: B_θ(r) · 2πr = μ₀ · (corrente dentro do raio r), e
// B_θ = −dA/dr para A = A(r) na direção z. Com a, b e c os raios e A(c) = 0:
//   r < a:     B_θ = μ₀ I r / (2π a²)
//   a < r < b: B_θ = μ₀ I / (2π r)
//   b < r < c: B_θ = μ₀ I (c² − r²) / (2π r (c² − b²))
double coaxial_potential(const Coaxial& cable, Point point) {
    const double radius = std::hypot(point.x, point.y);
    const double inner = cable.inner;
    const double start = cable.outer_start;
    const double end = cable.outer_end;
    const double scale = vacuum_permeability * cable.current / (2.0 * std::numbers::pi);
    // A(r) = ∫_r^c B_θ dr', integrado trecho a trecho a partir de r = c.
    const auto in_return = [&](double along) {
        return scale *
               ((end * end * std::log(end / along)) - (((end * end) - (along * along)) / 2.0)) /
               ((end * end) - (start * start));
    };
    if (radius >= start) {
        return in_return(radius);
    }
    const double at_start = in_return(start);
    if (radius >= inner) {
        return at_start + (scale * std::log(start / radius));
    }
    const double at_inner = at_start + (scale * std::log(start / inner));
    return at_inner + (scale * ((inner * inner) - (radius * radius)) / (2.0 * inner * inner));
}

Vector2 coaxial_induction(const Coaxial& cable, Point point) {
    const double radius = std::hypot(point.x, point.y);
    const double inner = cable.inner;
    const double start = cable.outer_start;
    const double end = cable.outer_end;
    const double scale = vacuum_permeability * cable.current / (2.0 * std::numbers::pi);
    double azimuthal = 0.0;
    if (radius < inner) {
        azimuthal = scale * radius / (inner * inner);
    } else if (radius < start) {
        azimuthal = scale / radius;
    } else {
        azimuthal =
            scale * ((end * end) - (radius * radius)) / (radius * ((end * end) - (start * start)));
    }
    // B = B_θ θ̂, com θ̂ = (−y/r, x/r).
    return {.x = -azimuthal * point.y / radius, .y = azimuthal * point.x / radius};
}

// W' = ∫ B_θ² / (2μ₀) dA, integrado nas três camadas:
//   W' = μ₀I²/(4π) [1/4 + ln(b/a) + c⁴ ln(c/b)/(c² − b²)² − (3c² − b²)/(4(c² − b²))].
double coaxial_energy(const Coaxial& cable) {
    const double inner = cable.inner;
    const double start = cable.outer_start;
    const double end = cable.outer_end;
    const double difference = (end * end) - (start * start);
    const double bracket =
        0.25 + std::log(start / inner) +
        (end * end * end * end * std::log(end / start) / (difference * difference)) -
        (((3.0 * end * end) - (start * start)) / (4.0 * difference));
    return vacuum_permeability * cable.current * cable.current / (4.0 * std::numbers::pi) * bracket;
}

} // namespace azfem::test
