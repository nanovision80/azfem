// SPDX-License-Identifier: GPL-3.0-or-later

#include "norms.hpp"

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"
#include "core/post/fields.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <vector>

namespace azfem::test {

namespace {

struct QuadraturePoint {
    std::array<double, 3> barycentric{};
    double weight = 0.0; // fração da área do triângulo
};

// Regra de grau 5 com 7 pontos, exata para polinômios de grau até 5: D. A. Dunavant, "High degree
// efficient symmetrical Gaussian quadrature rules for the triangle", Int. J. Numer. Methods Eng.
// 21 (1985) 1129–1148. Os valores em forma fechada são os da regra de Radon que ela reproduz.
std::array<QuadraturePoint, 7> dunavant_degree5() {
    const double root = std::sqrt(15.0);
    const double near_vertex = (9.0 + (2.0 * root)) / 21.0;
    const double near_vertex_other = (6.0 - root) / 21.0;
    const double near_edge = (9.0 - (2.0 * root)) / 21.0;
    const double near_edge_other = (6.0 + root) / 21.0;
    const double vertex_weight = (155.0 - root) / 1200.0;
    const double edge_weight = (155.0 + root) / 1200.0;
    const double third = 1.0 / 3.0;
    return {{
        {.barycentric = {third, third, third}, .weight = 9.0 / 40.0},
        {.barycentric = {near_vertex, near_vertex_other, near_vertex_other},
         .weight = vertex_weight},
        {.barycentric = {near_vertex_other, near_vertex, near_vertex_other},
         .weight = vertex_weight},
        {.barycentric = {near_vertex_other, near_vertex_other, near_vertex},
         .weight = vertex_weight},
        {.barycentric = {near_edge, near_edge_other, near_edge_other}, .weight = edge_weight},
        {.barycentric = {near_edge_other, near_edge, near_edge_other}, .weight = edge_weight},
        {.barycentric = {near_edge_other, near_edge_other, near_edge}, .weight = edge_weight},
    }};
}

double area(const std::array<Point, 3>& vertices) {
    return std::abs(
               ((vertices.at(1).x - vertices.at(0).x) * (vertices.at(2).y - vertices.at(0).y)) -
               ((vertices.at(2).x - vertices.at(0).x) * (vertices.at(1).y - vertices.at(0).y))) /
           2.0;
}

// Soma de f(triângulo, ponto de quadratura) · peso · área sobre a malha.
double
integrate(const Mesh& mesh,
          const std::function<double(std::size_t, const QuadraturePoint&, Point)>& integrand) {
    const auto rule = dunavant_degree5();
    double sum = 0.0;
    for (std::size_t triangle = 0; triangle < mesh.triangles.size(); ++triangle) {
        const auto& indices = mesh.triangles.at(triangle);
        const std::array<Point, 3> vertices{mesh.nodes.at(indices.at(0)),
                                            mesh.nodes.at(indices.at(1)),
                                            mesh.nodes.at(indices.at(2))};
        const double triangle_area = area(vertices);
        for (const auto& point : rule) {
            Point position;
            for (std::size_t i = 0; i < 3; ++i) {
                position.x += point.barycentric.at(i) * vertices.at(i).x;
                position.y += point.barycentric.at(i) * vertices.at(i).y;
            }
            sum += point.weight * triangle_area * integrand(triangle, point, position);
        }
    }
    return sum;
}

} // namespace

double l2_error(const Mesh& mesh, const std::vector<double>& nodal,
                const std::function<double(Point)>& exact) {
    return std::sqrt(
        integrate(mesh, [&](std::size_t triangle, const QuadraturePoint& point, Point position) {
            const auto& indices = mesh.triangles.at(triangle);
            double approximate = 0.0;
            for (std::size_t i = 0; i < 3; ++i) {
                approximate += point.barycentric.at(i) * nodal.at(indices.at(i));
            }
            const double difference = approximate - exact(position);
            return difference * difference;
        }));
}

double l2_norm(const Mesh& mesh, const std::function<double(Point)>& exact) {
    return std::sqrt(integrate(mesh, [&](std::size_t, const QuadraturePoint&, Point position) {
        const double value = exact(position);
        return value * value;
    }));
}

double l2_error(const Mesh& mesh, const std::vector<Vector2>& per_triangle,
                const std::function<Vector2(Point)>& exact) {
    return std::sqrt(
        integrate(mesh, [&](std::size_t triangle, const QuadraturePoint&, Point position) {
            const auto expected = exact(position);
            const double delta_x = per_triangle.at(triangle).x - expected.x;
            const double delta_y = per_triangle.at(triangle).y - expected.y;
            return (delta_x * delta_x) + (delta_y * delta_y);
        }));
}

double observed_order(double coarse_error, double fine_error) {
    return std::log2(coarse_error / fine_error);
}

} // namespace azfem::test
