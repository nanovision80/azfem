// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

// Descrição de um problema de campo, em unidades SI. Espelha o formato de entrada
// (format/SPEC.md) sem as unidades, que o io_json converte para SI uma única vez.
namespace azfem {

// Técnicas do método não linear (DESIGN, D8 e 4.3).
enum class NonlinearMethod : std::uint8_t { newton, fixed_point };

// Os valores padrão pertencem ao esquema (format/problem.v1.schema.json); um teste confere
// que estes são iguais (DESIGN, 4.3).
struct SolverOptions {
    NonlinearMethod nonlinear_method = NonlinearMethod::newton;
    double tolerance = 1e-8;
    int max_iterations = 200;
};

struct Metadata {
    std::optional<std::string> title;
    std::optional<std::string> description;
};

// Coordenadas em m.
struct Point {
    double x = 0.0;
    double y = 0.0;
};

// Vetor no plano, como a indução B ou a remanência B_r, em T.
struct Vector2 {
    double x = 0.0;
    double y = 0.0;
};

// Segmento de reta entre dois pontos, pelos identificadores.
struct Segment {
    std::string start;
    std::string end;
};

struct LinearMagnetic {
    double mu_r = 1.0;
};

// Curva B-H: b em T e h em A/m.
struct BhCurve {
    std::vector<double> b;
    std::vector<double> h;
};

// Ímã com permeabilidade de recuo constante (DESIGN, 4.2 e D13); remanência em T.
struct Magnet {
    double remanence = 0.0;
    double mu_r = 1.0;
};

struct Material {
    std::variant<LinearMagnetic, BhCurve, Magnet> magnetic;
};

// Identificadores de curvas em sequência, formando um laço fechado.
using Loop = std::vector<std::string>;

struct Region {
    Loop outer;
    std::vector<Loop> holes;
    std::string material;
    std::optional<double> current_density; // A/m²
    // Direção de magnetização dos ímãs, em rad, a partir de +x no sentido anti-horário (D13).
    std::optional<double> magnetization_direction;
};

// Condição de Dirichlet: potencial vetor fixado nas curvas, em Wb/m.
struct Boundary {
    std::vector<std::string> curves;
    double potential = 0.0;
};

struct Problem {
    Metadata metadata;
    double depth = 0.0; // m
    std::map<std::string, Point> points;
    std::map<std::string, Segment> curves;
    std::map<std::string, Material> materials;
    std::map<std::string, Region> regions;
    std::vector<Boundary> boundaries;
    double mesh_size = 0.0; // m
    SolverOptions solver;
};

} // namespace azfem
