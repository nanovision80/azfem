// SPDX-License-Identifier: GPL-3.0-or-later

#include "exact_solutions.hpp"

#include "core/fem/bh_interpolation.hpp"
#include "core/model/constants.hpp"
#include "core/model/problem.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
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

namespace azfem::test {

namespace {

// B tal que H(B) = `field`, por bissecção: a curva é estritamente crescente. Acima do último
// ponto, H cresce com a inclinação do vácuo (format/SPEC.md, seção 7). Sessenta divisões levam o
// intervalo a cerca de 10⁻¹⁸ T.
double inverse_field(const BhInterpolation& curve, double field) {
    if (field >= curve.h.back()) {
        return curve.b.back() + ((field - curve.h.back()) * vacuum_permeability);
    }
    double low = 0.0;
    double high = curve.b.back();
    for (int halving = 0; halving < 60; ++halving) {
        const double middle = (low + high) / 2.0;
        if (field_strength(curve, middle) < field) {
            low = middle;
        } else {
            high = middle;
        }
    }
    return (low + high) / 2.0;
}

// B_θ no anel de aço: H_θ = I/(2πr) pela lei de Ampère, e B pela curva.
double gap_induction(const NonlinearCoaxial& cable, double radius) {
    return inverse_field(cable.steel, cable.cable.current / (2.0 * std::numbers::pi * radius));
}

// Passos da tabela de A no anel. Simpson erra da ordem de Δr⁴ por passo, e a interpolação linear
// entre os pontos da tabela erra cerca de Δr² |dB/dr| / 8, perto de 10⁻¹¹ Wb/m com estes valores:
// dez mil vezes abaixo do erro da malha mais fina.
constexpr std::size_t gap_steps = 4000;

} // namespace

NonlinearCoaxial nonlinear_coaxial(const Coaxial& cable, const BhCurve& steel) {
    NonlinearCoaxial result{
        .cable = cable, .steel = interpolate(steel), .gap_radius = {}, .gap_potential = {}};
    const double start = cable.inner;
    const double end = cable.outer_start;
    const double step = (end - start) / static_cast<double>(gap_steps);
    result.gap_radius.resize(gap_steps + 1);
    result.gap_potential.resize(gap_steps + 1);
    for (std::size_t k = 0; k <= gap_steps; ++k) {
        result.gap_radius.at(k) = start + (step * static_cast<double>(k));
    }
    // A(b) vem da camada de retorno, que é ar; daí para dentro, A(r) = A(b) + ∫_r^b B_θ dr.
    result.gap_potential.back() = coaxial_potential(cable, {.x = end, .y = 0.0});
    for (std::size_t k = gap_steps; k-- > 0;) {
        const double inner = result.gap_radius.at(k);
        const double outer = result.gap_radius.at(k + 1);
        const double simpson =
            (outer - inner) / 6.0 *
            (gap_induction(result, inner) + (4.0 * gap_induction(result, (inner + outer) / 2.0)) +
             gap_induction(result, outer));
        result.gap_potential.at(k) = result.gap_potential.at(k + 1) + simpson;
    }
    return result;
}

double nonlinear_coaxial_potential(const NonlinearCoaxial& cable, Point point) {
    const double radius = std::hypot(point.x, point.y);
    const double inner = cable.cable.inner;
    if (radius >= cable.cable.outer_start) {
        return coaxial_potential(cable.cable, point);
    }
    if (radius < inner) {
        // Condutor interno, de ar: o mesmo trecho parabólico do caso 2, a partir de A(a).
        return cable.gap_potential.front() +
               (vacuum_permeability * cable.cable.current * ((inner * inner) - (radius * radius)) /
                (4.0 * std::numbers::pi * inner * inner));
    }
    const double step = cable.gap_radius.at(1) - cable.gap_radius.at(0);
    const auto index =
        std::min(static_cast<std::size_t>((radius - inner) / step), cable.gap_radius.size() - 2);
    const double fraction = (radius - cable.gap_radius.at(index)) / step;
    return cable.gap_potential.at(index) +
           (fraction * (cable.gap_potential.at(index + 1) - cable.gap_potential.at(index)));
}

Vector2 nonlinear_coaxial_induction(const NonlinearCoaxial& cable, Point point) {
    const double radius = std::hypot(point.x, point.y);
    if (radius < cable.cable.inner || radius >= cable.cable.outer_start) {
        return coaxial_induction(cable.cable, point);
    }
    const double azimuthal = gap_induction(cable, radius);
    return {.x = -azimuthal * point.y / radius, .y = azimuthal * point.x / radius};
}

// Ímã cilíndrico com B_r na direção +x: em cada camada, A = (C r + D/r) sin θ, que satisfaz
// ∇²A = 0. Dentro (r < a), A = K₁ r sin θ, regular na origem; fora, A = K₂ (r − c²/r) sin θ, que
// se anula em r = c. A continuidade de A e de H_θ = ν (B_θ − B_rθ) em r = a, com B_θ = −∂A/∂r e
// B_rθ = −B_r sin θ, dá
//   K₁ = K₂ (1 − c²/a²),   K₂ = ν_m B_r / (ν_m (1 − c²/a²) − ν₀ (1 + c²/a²)).
// Sem a borda (c → ∞), K₁ → B_r / (1 + μ_r): o campo do cilindro magnetizado no espaço livre.
namespace {

double magnet_outer_coefficient(const MagnetCylinder& magnet) {
    const double magnet_reluctivity = 1.0 / (vacuum_permeability * magnet.mu_r);
    const double air_reluctivity = 1.0 / vacuum_permeability;
    const double ratio = (magnet.outer * magnet.outer) / (magnet.radius * magnet.radius);
    return magnet_reluctivity * magnet.remanence /
           ((magnet_reluctivity * (1.0 - ratio)) - (air_reluctivity * (1.0 + ratio)));
}

} // namespace

double magnet_cylinder_potential(const MagnetCylinder& magnet, Point point) {
    const double outer_coefficient = magnet_outer_coefficient(magnet);
    const double radius_squared = (point.x * point.x) + (point.y * point.y);
    const double outer_squared = magnet.outer * magnet.outer;
    if (radius_squared < magnet.radius * magnet.radius) {
        const double inner_coefficient =
            outer_coefficient * (1.0 - (outer_squared / (magnet.radius * magnet.radius)));
        return inner_coefficient * point.y; // K₁ r sin θ = K₁ y
    }
    return outer_coefficient * (point.y - (outer_squared * point.y / radius_squared));
}

// B = (∂A/∂y, −∂A/∂x): dentro, (K₁, 0); fora, com A = K₂ (y − c² y / r²),
//   B_x = K₂ (1 − c² (x² − y²) / r⁴),   B_y = −2 K₂ c² x y / r⁴.
Vector2 magnet_cylinder_induction(const MagnetCylinder& magnet, Point point) {
    const double outer_coefficient = magnet_outer_coefficient(magnet);
    const double radius_squared = (point.x * point.x) + (point.y * point.y);
    const double outer_squared = magnet.outer * magnet.outer;
    if (radius_squared < magnet.radius * magnet.radius) {
        return {.x = outer_coefficient * (1.0 - (outer_squared / (magnet.radius * magnet.radius))),
                .y = 0.0};
    }
    const double fourth = radius_squared * radius_squared;
    return {.x = outer_coefficient *
                 (1.0 - (outer_squared * ((point.x * point.x) - (point.y * point.y)) / fourth)),
            .y = -2.0 * outer_coefficient * outer_squared * point.x * point.y / fourth};
}

} // namespace azfem::test
