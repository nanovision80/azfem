// SPDX-License-Identifier: GPL-3.0-or-later

#include "mesher_gmsh/mesh_problem.hpp"

#include "core/model/mesh.hpp"
#include "core/model/problem.hpp"

#include <gmsh.h>

#include <array>
#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace azfem {

namespace {

// O Gmsh guarda estado global: a sessão começa no construtor e termina no destrutor, mesmo
// quando uma exceção interrompe a geração da malha.
class GmshSession {
  public:
    GmshSession() {
        // Sem ler arquivos de configuração e sem escrever no terminal: só a CLI faz isso
        // (DESIGN, 3.2). Uma thread só deixa a malha determinística.
        gmsh::initialize(0, nullptr, false, false);
        gmsh::option::setNumber("General.Terminal", 0);
        gmsh::option::setNumber("General.NumThreads", 1);
    }
    GmshSession(const GmshSession&) = delete;
    GmshSession(GmshSession&&) = delete;
    GmshSession& operator=(const GmshSession&) = delete;
    GmshSession& operator=(GmshSession&&) = delete;
    ~GmshSession() { gmsh::finalize(); }
};

// Tipo de elemento do Gmsh para o triângulo de 3 nós.
constexpr int linear_triangle = 2;

// Geometria do problema no núcleo "geo" do Gmsh. Cada curva é criada uma vez e usada por todas as
// regiões que a tocam, o que deixa a malha conforme entre elas. Devolve a superfície de cada
// região, na ordem de problem.regions, e a entidade de cada curva.
std::pair<std::vector<int>, std::map<std::string, int>> build_geometry(const Problem& problem) {
    std::map<std::string, int> points;
    for (const auto& [name, point] : problem.points) {
        points.emplace(name, gmsh::model::geo::addPoint(point.x, point.y, 0.0, problem.mesh_size));
    }
    std::map<std::string, int> curves;
    for (const auto& [name, segment] : problem.curves) {
        curves.emplace(name,
                       gmsh::model::geo::addLine(points.at(segment.start), points.at(segment.end)));
    }
    // O formato aceita curvas em qualquer sentido no laço; o Gmsh as reorienta.
    const auto loop = [&curves](const Loop& names) {
        std::vector<int> tags;
        tags.reserve(names.size());
        for (const auto& name : names) {
            tags.push_back(curves.at(name));
        }
        return gmsh::model::geo::addCurveLoop(tags, -1, true);
    };
    std::vector<int> surfaces;
    for (const auto& [name, region] : problem.regions) {
        std::vector<int> loops{loop(region.outer)};
        for (const auto& hole : region.holes) {
            loops.push_back(loop(hole));
        }
        surfaces.push_back(gmsh::model::geo::addPlaneSurface(loops));
    }
    gmsh::model::geo::synchronize();
    return {surfaces, curves};
}

// Posição de cada nó do Gmsh, pela etiqueta dele.
std::map<std::size_t, Point> node_positions() {
    std::vector<std::size_t> tags;
    std::vector<double> coordinates;
    std::vector<double> parametric;
    gmsh::model::mesh::getNodes(tags, coordinates, parametric);
    std::map<std::size_t, Point> positions;
    for (std::size_t i = 0; i < tags.size(); ++i) {
        positions.emplace(tags.at(i),
                          Point{.x = coordinates.at(3 * i), .y = coordinates.at((3 * i) + 1)});
    }
    return positions;
}

double signed_double_area(const Mesh& mesh, const std::array<std::size_t, 3>& triangle) {
    const auto& first = mesh.nodes.at(triangle.at(0));
    const auto& second = mesh.nodes.at(triangle.at(1));
    const auto& third = mesh.nodes.at(triangle.at(2));
    return ((second.x - first.x) * (third.y - first.y)) -
           ((third.x - first.x) * (second.y - first.y));
}

} // namespace

Mesh mesh_problem(const Problem& problem) {
    const GmshSession session;
    gmsh::model::add("problem");
    gmsh::option::setNumber("Mesh.MeshSizeMax", problem.mesh_size);
    const auto [surfaces, curves] = build_geometry(problem);
    gmsh::model::mesh::generate(2);

    const auto positions = node_positions();
    Mesh mesh;
    // Só entram os nós usados por triângulos, numerados na ordem em que aparecem.
    std::map<std::size_t, std::size_t> index_of;
    const auto index = [&](std::size_t tag) {
        const auto [entry, inserted] = index_of.try_emplace(tag, mesh.nodes.size());
        if (inserted) {
            mesh.nodes.push_back(positions.at(tag));
        }
        return entry->second;
    };
    std::size_t region = 0;
    for (const auto& [name, unused] : problem.regions) {
        mesh.regions.push_back(name);
        std::vector<int> types;
        std::vector<std::vector<std::size_t>> elements;
        std::vector<std::vector<std::size_t>> nodes;
        gmsh::model::mesh::getElements(types, elements, nodes, 2, surfaces.at(region));
        for (std::size_t kind = 0; kind < types.size(); ++kind) {
            if (types.at(kind) != linear_triangle) {
                continue;
            }
            const auto& tags = nodes.at(kind);
            for (std::size_t i = 0; i + 2 < tags.size(); i += 3) {
                std::array<std::size_t, 3> triangle{index(tags.at(i)), index(tags.at(i + 1)),
                                                    index(tags.at(i + 2))};
                if (signed_double_area(mesh, triangle) < 0.0) {
                    std::swap(triangle.at(1), triangle.at(2));
                }
                mesh.triangles.push_back(triangle);
                mesh.triangle_regions.push_back(region);
            }
        }
        ++region;
    }
    for (const auto& [name, tag] : curves) {
        std::vector<std::size_t> tags;
        std::vector<double> coordinates;
        std::vector<double> parametric;
        gmsh::model::mesh::getNodes(tags, coordinates, parametric, 1, tag, true, false);
        for (const auto node : tags) {
            if (const auto found = index_of.find(node); found != index_of.end()) {
                mesh.curve_nodes[name].push_back(found->second);
            }
        }
    }
    return mesh;
}

} // namespace azfem
