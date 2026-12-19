// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/fem/bh_interpolation.hpp"
#include "core/model/problem.hpp"

#include <vector>

// Soluções analíticas dos casos 1, 2, 6 e 7 da seção 7 do DESIGN.
namespace azfem::test {

// Caso 1: −∇²A = μ₀J no quadrado [0, side]², com A = 0 no contorno, pela série simples somada até
// o termo ímpar `last_term`.
struct SquareBar {
    double side = 0.0;            // m
    double current_density = 0.0; // A/m²
    int last_term = 0;
};

[[nodiscard]] double square_bar_potential(const SquareBar& bar, Point point); // Wb/m

// Cota, em L2 sobre o quadrado, do resto da série depois de `last_term`.
[[nodiscard]] double square_bar_truncation(const SquareBar& bar);

// Caso 2: condutor de raio `inner` com corrente I, retorno de −I no anel entre `outer_start` e
// `outer_end`, ar entre eles, μ_r = 1 em tudo e A = 0 em r = outer_end.
struct Coaxial {
    double inner = 0.0;       // m
    double outer_start = 0.0; // m
    double outer_end = 0.0;   // m
    double current = 0.0;     // A
};

[[nodiscard]] double coaxial_potential(const Coaxial& cable, Point point);  // Wb/m
[[nodiscard]] Vector2 coaxial_induction(const Coaxial& cable, Point point); // T
[[nodiscard]] double coaxial_energy(const Coaxial& cable);                  // J/m

// Caso 6: o cabo do caso 2 com aço não linear no anel entre os condutores (DESIGN, D36). Pela lei
// de Ampère, H não depende do material; B sai da curva, e A da integral de B_θ em r. No anel, essa
// integral é tabelada uma vez, com passo fino.
struct NonlinearCoaxial {
    Coaxial cable;
    BhInterpolation steel;
    std::vector<double> gap_radius;    // m, de inner a outer_start
    std::vector<double> gap_potential; // Wb/m, A nos raios de gap_radius
};

[[nodiscard]] NonlinearCoaxial nonlinear_coaxial(const Coaxial& cable, const BhCurve& steel);
[[nodiscard]] double nonlinear_coaxial_potential(const NonlinearCoaxial& cable, Point point);
[[nodiscard]] Vector2 nonlinear_coaxial_induction(const NonlinearCoaxial& cable, Point point);

// Caso 7: ímã cilíndrico de raio `radius`, com remanência na direção +x e recuo `mu_r`, em ar até
// `outer`, onde A = 0 (DESIGN, D36).
struct MagnetCylinder {
    double radius = 0.0;    // m
    double outer = 0.0;     // m
    double remanence = 0.0; // T
    double mu_r = 1.0;
};

[[nodiscard]] double magnet_cylinder_potential(const MagnetCylinder& magnet, Point point);
[[nodiscard]] Vector2 magnet_cylinder_induction(const MagnetCylinder& magnet, Point point);

} // namespace azfem::test
