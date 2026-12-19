// SPDX-License-Identifier: GPL-3.0-or-later

#include "io_json/io_json.hpp"

#include "core/model/problem.hpp"
#include "io_json/solver_names.hpp"
#include "io_json/units.hpp"

#include <jsoncons/json.hpp>

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace azfem {

namespace {

using jsoncons::ojson;

// Versão do formato que este programa grava (format/SPEC.md).
constexpr std::string_view format_version = "1.0.0";

ojson object() { return ojson(jsoncons::json_object_arg); }

ojson quantity(double value, std::string_view unit) {
    auto result = object();
    result.insert_or_assign("value", value);
    result.insert_or_assign("unit", std::string(unit));
    return result;
}

ojson curve(const std::vector<double>& values, std::string_view unit) {
    auto result = object();
    result.insert_or_assign("values", ojson(values));
    result.insert_or_assign("unit", std::string(unit));
    return result;
}

ojson metadata(const Metadata& metadata) {
    auto result = object();
    if (metadata.title.has_value()) {
        result.insert_or_assign("title", metadata.title.value());
    }
    if (metadata.description.has_value()) {
        result.insert_or_assign("description", metadata.description.value());
    }
    return result;
}

ojson physics(const Problem& problem) {
    auto result = object();
    result.insert_or_assign("type", "magnetic");
    result.insert_or_assign("regime", "static");
    result.insert_or_assign("symmetry", "planar");
    result.insert_or_assign("depth", quantity(problem.depth, si_length));
    return result;
}

ojson geometry(const Problem& problem) {
    auto points = object();
    for (const auto& [name, point] : problem.points) {
        points.insert_or_assign(name, ojson(std::vector<double>{point.x, point.y}));
    }
    auto curves = object();
    for (const auto& [name, segment] : problem.curves) {
        auto entry = object();
        entry.insert_or_assign("type", "segment");
        entry.insert_or_assign("start", segment.start);
        entry.insert_or_assign("end", segment.end);
        curves.insert_or_assign(name, std::move(entry));
    }
    auto result = object();
    result.insert_or_assign("length_unit", std::string(si_length));
    result.insert_or_assign("points", std::move(points));
    result.insert_or_assign("curves", std::move(curves));
    return result;
}

ojson magnetic(const Material& material) {
    auto result = object();
    if (const auto* const linear = std::get_if<LinearMagnetic>(&material.magnetic)) {
        result.insert_or_assign("type", "linear");
        result.insert_or_assign("mu_r", linear->mu_r);
    } else if (const auto* const bh_curve = std::get_if<BhCurve>(&material.magnetic)) {
        result.insert_or_assign("type", "bh_curve");
        result.insert_or_assign("b", curve(bh_curve->b, si_induction));
        result.insert_or_assign("h", curve(bh_curve->h, si_magnetic_field));
    } else {
        const auto& magnet = std::get<Magnet>(material.magnetic);
        result.insert_or_assign("type", "magnet");
        result.insert_or_assign("remanence", quantity(magnet.remanence, si_induction));
        result.insert_or_assign("mu_r", magnet.mu_r);
    }
    return result;
}

ojson region(const Region& region) {
    auto result = object();
    result.insert_or_assign("outer", ojson(region.outer));
    if (!region.holes.empty()) {
        auto holes = ojson(jsoncons::json_array_arg);
        for (const auto& hole : region.holes) {
            holes.push_back(ojson(hole));
        }
        result.insert_or_assign("holes", std::move(holes));
    }
    result.insert_or_assign("material", region.material);
    if (region.current_density.has_value()) {
        auto source = object();
        source.insert_or_assign("type", "current_density");
        source.insert_or_assign("value", region.current_density.value());
        source.insert_or_assign("unit", std::string(si_current_density));
        result.insert_or_assign("source", std::move(source));
    }
    if (region.magnetization_direction.has_value()) {
        result.insert_or_assign("magnetization_direction",
                                quantity(region.magnetization_direction.value(), si_angle));
    }
    return result;
}

ojson boundary(const Boundary& boundary) {
    auto condition = object();
    condition.insert_or_assign("type", "dirichlet");
    condition.insert_or_assign("value", boundary.potential);
    condition.insert_or_assign("unit", std::string(si_vector_potential));
    auto result = object();
    result.insert_or_assign("curves", ojson(boundary.curves));
    result.insert_or_assign("condition", std::move(condition));
    return result;
}

ojson solver(const SolverOptions& options) {
    auto result = object();
    result.insert_or_assign("nonlinear_method", std::string(name_of(options.nonlinear_method)));
    result.insert_or_assign("tolerance", options.tolerance);
    result.insert_or_assign("max_iterations", options.max_iterations);
    return result;
}

// O jsoncons deixa um espaço depois da vírgula mesmo no fim da linha. Uma quebra de linha nunca
// aparece crua dentro de um texto JSON (lá ela é escrita \n), então tirar o espaço antes dela só
// mexe na formatação.
std::string without_trailing_spaces(std::string_view text) {
    std::string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        const bool before_line_break = i + 1 < text.size() && text.at(i + 1) == '\n';
        if (text.at(i) != ' ' || !before_line_break) {
            result += text.at(i);
        }
    }
    return result;
}

} // namespace

std::string write_problem(const Problem& problem) {
    auto document = object();
    document.insert_or_assign("format_version", std::string(format_version));
    if (problem.metadata.title.has_value() || problem.metadata.description.has_value()) {
        document.insert_or_assign("metadata", metadata(problem.metadata));
    }
    document.insert_or_assign("physics", physics(problem));
    document.insert_or_assign("geometry", geometry(problem));
    auto materials = object();
    for (const auto& [name, material] : problem.materials) {
        auto entry = object();
        entry.insert_or_assign("magnetic", magnetic(material));
        materials.insert_or_assign(name, std::move(entry));
    }
    document.insert_or_assign("materials", std::move(materials));
    auto regions = object();
    for (const auto& [name, entry] : problem.regions) {
        regions.insert_or_assign(name, region(entry));
    }
    document.insert_or_assign("regions", std::move(regions));
    auto boundaries = ojson(jsoncons::json_array_arg);
    for (const auto& entry : problem.boundaries) {
        boundaries.push_back(boundary(entry));
    }
    document.insert_or_assign("boundaries", std::move(boundaries));
    auto mesh = object();
    mesh.insert_or_assign("size", quantity(problem.mesh_size, si_length));
    document.insert_or_assign("mesh", std::move(mesh));
    document.insert_or_assign("solver", solver(problem.solver));

    jsoncons::json_options options;
    options.indent_size(2)
        .object_array_line_splits(jsoncons::line_split_kind::same_line)
        .array_array_line_splits(jsoncons::line_split_kind::same_line);
    std::string text;
    document.dump_pretty(text, options);
    text += '\n';
    return without_trailing_spaces(text);
}

} // namespace azfem
