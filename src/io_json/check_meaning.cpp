// SPDX-License-Identifier: GPL-3.0-or-later

#include "io_json/check_meaning.hpp"

#include "core/model/problem.hpp"
#include "io_json/io_json.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace azfem {

namespace {

// Tolerância geométrica relativa à diagonal da caixa que envolve os pontos (DESIGN, D21): cerca
// de 10⁶ vezes o erro de arredondamento das contas em double, e 1 nm numa peça de 1 m.
constexpr double relative_geometric_tolerance = 1e-9;

constexpr double infinity = std::numeric_limits<double>::infinity();

using Issues = std::vector<InputIssue>;

std::string quoted(const std::string& text) { return "\"" + text + "\""; }
std::string index_path(const std::string& parent, std::size_t index) {
    return parent + "/" + std::to_string(index);
}
std::string curve_path(const std::string& name) { return "/geometry/curves/" + name; }
std::string region_path(const std::string& name) { return "/regions/" + name; }
std::string boundary_path(std::size_t index) { return index_path("/boundaries", index); }

// Regras sem geometria.

void check_loop_references(const Problem& problem, const Loop& loop, const std::string& path,
                           Issues& issues) {
    for (std::size_t i = 0; i < loop.size(); ++i) {
        if (!problem.curves.contains(loop.at(i))) {
            issues.push_back({.path = index_path(path, i),
                              .message = "a curva " + quoted(loop.at(i)) + " não existe"});
        }
    }
}

void check_references(const Problem& problem, Issues& issues) {
    for (const auto& [name, segment] : problem.curves) {
        for (const auto& [field, point] :
             {std::pair{"/start", segment.start}, std::pair{"/end", segment.end}}) {
            if (!problem.points.contains(point)) {
                issues.push_back({.path = curve_path(name) + field,
                                  .message = "o ponto " + quoted(point) + " não existe"});
            }
        }
    }
    for (const auto& [name, region] : problem.regions) {
        check_loop_references(problem, region.outer, region_path(name) + "/outer", issues);
        for (std::size_t hole_index = 0; hole_index < region.holes.size(); ++hole_index) {
            check_loop_references(problem, region.holes.at(hole_index),
                                  index_path(region_path(name) + "/holes", hole_index), issues);
        }
        if (!problem.materials.contains(region.material)) {
            issues.push_back({.path = region_path(name) + "/material",
                              .message = "o material " + quoted(region.material) + " não existe"});
        }
    }
    for (std::size_t boundary_index = 0; boundary_index < problem.boundaries.size();
         ++boundary_index) {
        check_loop_references(problem, problem.boundaries.at(boundary_index).curves,
                              boundary_path(boundary_index) + "/curves", issues);
    }
}

void check_increasing(const std::vector<double>& values, const std::string& path, Issues& issues) {
    for (std::size_t i = 1; i < values.size(); ++i) {
        if (values.at(i) <= values.at(i - 1)) {
            issues.push_back(
                {.path = index_path(path, i), .message = "deve ser maior que o valor anterior"});
        }
    }
}

void check_bh_curves(const Problem& problem, Issues& issues) {
    for (const auto& [name, material] : problem.materials) {
        const auto* const curve = std::get_if<BhCurve>(&material.magnetic);
        if (curve == nullptr) {
            continue;
        }
        const auto path = "/materials/" + name + "/magnetic";
        if (curve->b.size() != curve->h.size()) {
            issues.push_back({.path = path + "/h/values",
                              .message = "h tem " + std::to_string(curve->h.size()) +
                                         " valores e b tem " + std::to_string(curve->b.size())});
        }
        check_increasing(curve->b, path + "/b/values", issues);
        check_increasing(curve->h, path + "/h/values", issues);
    }
}

// Região de material ímã tem direção de magnetização, e só ela (DESIGN, D13).
void check_magnetization(const Problem& problem, Issues& issues) {
    for (const auto& [name, region] : problem.regions) {
        const auto material = problem.materials.find(region.material);
        if (material == problem.materials.end()) {
            continue; // já relatado como referência inexistente
        }
        const bool magnet = std::holds_alternative<Magnet>(material->second.magnetic);
        if (magnet && !region.magnetization_direction.has_value()) {
            issues.push_back({.path = region_path(name),
                              .message = "região de ímã precisa de magnetization_direction"});
        } else if (!magnet && region.magnetization_direction.has_value()) {
            issues.push_back({.path = region_path(name) + "/magnetization_direction",
                              .message = "magnetization_direction só vale para material ímã"});
        }
    }
}

void check_single_condition(const Problem& problem, Issues& issues) {
    std::map<std::string, std::string> fixed_by; // curva → condição que a fixa
    for (std::size_t boundary_index = 0; boundary_index < problem.boundaries.size();
         ++boundary_index) {
        const auto& curves = problem.boundaries.at(boundary_index).curves;
        for (std::size_t i = 0; i < curves.size(); ++i) {
            const auto [first, inserted] =
                fixed_by.try_emplace(curves.at(i), boundary_path(boundary_index));
            if (!inserted) {
                issues.push_back({.path = index_path(boundary_path(boundary_index) + "/curves", i),
                                  .message = "a curva " + quoted(curves.at(i)) +
                                             " já tem condição de contorno em " + first->second});
            }
        }
    }
}

// Geometria. Só roda quando referências e laços estão corretos (DESIGN, D22).

struct Edge {
    Point a;
    Point b;
};

using Polygon = std::vector<Point>;

Edge edge_of(const Problem& problem, const Segment& segment) {
    return {.a = problem.points.at(segment.start), .b = problem.points.at(segment.end)};
}

double length(const Edge& edge) { return std::hypot(edge.b.x - edge.a.x, edge.b.y - edge.a.y); }

Point midpoint(const Edge& edge) {
    return {.x = (edge.a.x + edge.b.x) / 2.0, .y = (edge.a.y + edge.b.y) / 2.0};
}

// Positivo se `point` está à esquerda de `edge`, negativo à direita: o dobro da área assinada.
double side(const Edge& edge, Point point) {
    return ((edge.b.x - edge.a.x) * (point.y - edge.a.y)) -
           ((edge.b.y - edge.a.y) * (point.x - edge.a.x));
}

double distance(const Edge& edge, Point point) {
    const double delta_x = edge.b.x - edge.a.x;
    const double delta_y = edge.b.y - edge.a.y;
    const double along = (((point.x - edge.a.x) * delta_x) + ((point.y - edge.a.y) * delta_y)) /
                         ((delta_x * delta_x) + (delta_y * delta_y));
    const double fraction = std::clamp(along, 0.0, 1.0);
    return std::hypot(point.x - (edge.a.x + (fraction * delta_x)),
                      point.y - (edge.a.y + (fraction * delta_y)));
}

bool cross_properly(const Edge& lhs, const Edge& rhs) {
    return (side(lhs, rhs.a) * side(lhs, rhs.b) < 0.0) &&
           (side(rhs, lhs.a) * side(rhs, lhs.b) < 0.0);
}

double distance(const Edge& lhs, const Edge& rhs) {
    if (cross_properly(lhs, rhs)) {
        return 0.0;
    }
    return std::min(
        {distance(lhs, rhs.a), distance(lhs, rhs.b), distance(rhs, lhs.a), distance(rhs, lhs.b)});
}

std::vector<Edge> edges(const Polygon& polygon) {
    std::vector<Edge> result;
    result.reserve(polygon.size());
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        result.push_back({.a = polygon.at(i), .b = polygon.at((i + 1) % polygon.size())});
    }
    return result;
}

double distance(const Polygon& polygon, Point point) {
    double nearest = infinity;
    for (const auto& edge : edges(polygon)) {
        nearest = std::min(nearest, distance(edge, point));
    }
    return nearest;
}

// Regra par-ímpar. O ponto não pode estar sobre a borda, o que as chamadas garantem.
bool inside(const Polygon& polygon, Point point) {
    bool result = false;
    for (const auto& edge : edges(polygon)) {
        if ((edge.a.y > point.y) != (edge.b.y > point.y)) {
            const double crossing_x =
                edge.a.x + ((point.y - edge.a.y) * (edge.b.x - edge.a.x) / (edge.b.y - edge.a.y));
            if (point.x < crossing_x) {
                result = !result;
            }
        }
    }
    return result;
}

double geometric_tolerance(const Problem& problem) {
    double min_x = infinity;
    double min_y = infinity;
    double max_x = -infinity;
    double max_y = -infinity;
    for (const auto& [name, point] : problem.points) {
        min_x = std::min(min_x, point.x);
        min_y = std::min(min_y, point.y);
        max_x = std::max(max_x, point.x);
        max_y = std::max(max_y, point.y);
    }
    return relative_geometric_tolerance * std::hypot(max_x - min_x, max_y - min_y);
}

void check_segment_lengths(const Problem& problem, double tolerance, Issues& issues) {
    for (const auto& [name, segment] : problem.curves) {
        if (segment.start == segment.end) {
            issues.push_back(
                {.path = curve_path(name),
                 .message = "início e fim são o mesmo ponto, " + quoted(segment.start)});
        } else if (length(edge_of(problem, segment)) <= tolerance) {
            issues.push_back({.path = curve_path(name),
                              .message = "início e fim coincidem dentro da tolerância geométrica"});
        }
    }
}

// Pontos do laço em ordem, se as curvas formarem uma sequência fechada (format/SPEC.md, seção 6).
std::optional<std::vector<std::string>> trace_loop(const Problem& problem, const Loop& loop,
                                                   const std::string& path, Issues& issues) {
    std::set<std::string> seen;
    for (std::size_t i = 0; i < loop.size(); ++i) {
        if (!seen.insert(loop.at(i)).second) {
            issues.push_back({.path = index_path(path, i),
                              .message = "a curva " + quoted(loop.at(i)) + " já está no laço"});
            return std::nullopt;
        }
    }
    const auto& first = problem.curves.at(loop.front());
    // A extremidade da primeira curva que encosta na segunda é onde o percurso continua.
    std::string head = first.start;
    std::string tail = first.end;
    if (loop.size() > 1) {
        const auto& second = problem.curves.at(loop.at(1));
        if (first.start == second.start || first.start == second.end) {
            std::swap(head, tail);
        }
    }
    std::vector<std::string> points{head};
    points.reserve(loop.size());
    for (std::size_t i = 1; i < loop.size(); ++i) {
        const auto& curve = problem.curves.at(loop.at(i));
        points.push_back(tail);
        if (curve.start == tail) {
            tail = curve.end;
        } else if (curve.end == tail) {
            tail = curve.start;
        } else {
            issues.push_back({.path = index_path(path, i),
                              .message = "a curva " + quoted(loop.at(i)) +
                                         " não se liga à curva anterior do laço"});
            return std::nullopt;
        }
    }
    if (tail != head) {
        issues.push_back({.path = path,
                          .message = "o laço não fecha: termina em " + quoted(tail) +
                                     " e começa em " + quoted(head)});
        return std::nullopt;
    }
    return points;
}

struct Shape {
    std::string name;
    Polygon outer;
    std::vector<Polygon> holes;
};

bool inside(const Shape& shape, Point point) {
    return inside(shape.outer, point) &&
           std::ranges::none_of(shape.holes,
                                [point](const Polygon& hole) { return inside(hole, point); });
}

Polygon to_polygon(const Problem& problem, const std::vector<std::string>& points) {
    Polygon polygon;
    polygon.reserve(points.size());
    for (const auto& point : points) {
        polygon.push_back(problem.points.at(point));
    }
    return polygon;
}

// Formas de todas as regiões, ou nada se algum laço não for uma sequência fechada.
std::optional<std::vector<Shape>> trace_regions(const Problem& problem, Issues& issues) {
    std::vector<Shape> shapes;
    bool all_closed = true;
    for (const auto& [name, region] : problem.regions) {
        Shape shape;
        shape.name = name;
        if (const auto outer =
                trace_loop(problem, region.outer, region_path(name) + "/outer", issues)) {
            shape.outer = to_polygon(problem, *outer);
        } else {
            all_closed = false;
        }
        for (std::size_t hole_index = 0; hole_index < region.holes.size(); ++hole_index) {
            if (const auto hole =
                    trace_loop(problem, region.holes.at(hole_index),
                               index_path(region_path(name) + "/holes", hole_index), issues)) {
                shape.holes.push_back(to_polygon(problem, *hole));
            } else {
                all_closed = false;
            }
        }
        shapes.push_back(std::move(shape));
    }
    if (!all_closed) {
        return std::nullopt;
    }
    return shapes;
}

bool has_point(const Segment& segment, const std::string& point) {
    return segment.start == point || segment.end == point;
}

const std::string& other_end(const Segment& segment, const std::string& point) {
    return segment.start == point ? segment.end : segment.start;
}

bool touch_outside_shared_point(const Problem& problem, const Segment& lhs, const Segment& rhs,
                                double tolerance) {
    const bool start_shared = has_point(rhs, lhs.start);
    const bool end_shared = has_point(rhs, lhs.end);
    if (start_shared && end_shared) {
        return true; // ligam os mesmos dois pontos
    }
    if (start_shared || end_shared) {
        // Dois segmentos retos com uma extremidade comum só voltam a se tocar se forem colineares
        // e se sobrepuserem; nesse caso, uma das outras extremidades fica sobre o outro segmento.
        const auto& shared = start_shared ? lhs.start : lhs.end;
        return distance(edge_of(problem, rhs), problem.points.at(other_end(lhs, shared))) <=
                   tolerance ||
               distance(edge_of(problem, lhs), problem.points.at(other_end(rhs, shared))) <=
                   tolerance;
    }
    return distance(edge_of(problem, lhs), edge_of(problem, rhs)) <= tolerance;
}

void check_touching(const Problem& problem, double tolerance, Issues& issues) {
    for (auto lhs = problem.curves.begin(); lhs != problem.curves.end(); ++lhs) {
        for (auto rhs = std::next(lhs); rhs != problem.curves.end(); ++rhs) {
            if (touch_outside_shared_point(problem, lhs->second, rhs->second, tolerance)) {
                issues.push_back({.path = curve_path(lhs->first),
                                  .message = "toca a curva " + quoted(rhs->first) +
                                             " fora de um ponto de extremidade em comum"});
            }
        }
    }
}

void check_holes_inside(const std::vector<Shape>& shapes, double tolerance, Issues& issues) {
    for (const auto& shape : shapes) {
        const auto outside = [&shape, tolerance](const Edge& edge) {
            const auto middle = midpoint(edge);
            return distance(shape.outer, middle) > tolerance && !inside(shape.outer, middle);
        };
        for (std::size_t hole_index = 0; hole_index < shape.holes.size(); ++hole_index) {
            if (std::ranges::any_of(edges(shape.holes.at(hole_index)), outside)) {
                issues.push_back(
                    {.path = index_path(region_path(shape.name) + "/holes", hole_index),
                     .message = "o furo não fica dentro do laço externo da região"});
            }
        }
    }
}

// Regiões que contêm `point`, em ordem de nome.
std::vector<std::string> regions_containing(const std::vector<Shape>& shapes, Point point) {
    std::vector<std::string> names;
    for (const auto& shape : shapes) {
        if (inside(shape, point)) {
            names.push_back(shape.name);
        }
    }
    return names;
}

// Como as curvas só se tocam nas extremidades, toda face do desenho encosta em algum segmento.
// Basta então testar um ponto de cada lado do meio de cada segmento, perto o bastante para não
// sair da face vizinha: cada um pode estar dentro de no máximo uma região (DESIGN, D21).
void check_overlap(const Problem& problem, const std::vector<Shape>& shapes, Issues& issues) {
    std::vector<Edge> all;
    all.reserve(problem.curves.size());
    for (const auto& [name, segment] : problem.curves) {
        all.push_back(edge_of(problem, segment));
    }
    std::set<std::pair<std::string, std::string>> overlapping;
    for (std::size_t i = 0; i < all.size(); ++i) {
        const auto& edge = all.at(i);
        const auto middle = midpoint(edge);
        // O disco de raio `clearance` em volta do meio só contém este segmento, que o atravessa
        // de lado a lado; meio raio para cada lado fica dentro das duas faces vizinhas.
        double clearance = length(edge) / 2.0;
        for (std::size_t j = 0; j < all.size(); ++j) {
            if (j != i) {
                clearance = std::min(clearance, distance(all.at(j), middle));
            }
        }
        const double offset = clearance / 2.0;
        const Point normal{.x = -(edge.b.y - edge.a.y) / length(edge),
                           .y = (edge.b.x - edge.a.x) / length(edge)};
        for (const double direction : {1.0, -1.0}) {
            const auto names =
                regions_containing(shapes, {.x = middle.x + (direction * offset * normal.x),
                                            .y = middle.y + (direction * offset * normal.y)});
            for (auto first = names.begin(); first != names.end(); ++first) {
                for (auto second = std::next(first); second != names.end(); ++second) {
                    overlapping.emplace(*first, *second);
                }
            }
        }
    }
    for (const auto& [first, second] : overlapping) {
        issues.push_back(
            {.path = region_path(first), .message = "sobrepõe-se à região " + quoted(second)});
    }
}

} // namespace

std::vector<InputIssue> check_meaning(const Problem& problem) {
    Issues issues;
    check_references(problem, issues);
    const bool references_exist = issues.empty();
    check_bh_curves(problem, issues);
    check_magnetization(problem, issues);
    check_single_condition(problem, issues);
    if (!references_exist) {
        return issues;
    }
    const double tolerance = geometric_tolerance(problem);
    const auto before_lengths = issues.size();
    check_segment_lengths(problem, tolerance, issues);
    if (issues.size() != before_lengths) {
        return issues;
    }
    const auto shapes = trace_regions(problem, issues);
    if (!shapes.has_value()) {
        return issues;
    }
    const auto before_touching = issues.size();
    check_touching(problem, tolerance, issues);
    if (issues.size() != before_touching) {
        return issues;
    }
    check_holes_inside(*shapes, tolerance, issues);
    check_overlap(problem, *shapes, issues);
    return issues;
}

} // namespace azfem
