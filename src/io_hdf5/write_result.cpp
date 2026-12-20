// SPDX-License-Identifier: GPL-3.0-or-later

#include "io_hdf5/hdf5_io.hpp"
#include "io_hdf5/io_hdf5.hpp"
#include "io_hdf5/layout.hpp"

#include "core/model/mesh.hpp"
#include "core/model/solution.hpp"
#include "core/post/fields.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace azfem {

namespace {

std::vector<std::int64_t> one(std::size_t count) { return {static_cast<std::int64_t>(count)}; }

void write_mesh(hid_t vtkhdf, const Mesh& mesh) {
    const std::size_t nodes = mesh.nodes.size();
    const std::size_t cells = mesh.triangles.size();
    hdf5::write_integers(vtkhdf, "NumberOfPoints", {1}, one(nodes));
    hdf5::write_integers(vtkhdf, "NumberOfCells", {1}, one(cells));
    hdf5::write_integers(vtkhdf, "NumberOfConnectivityIds", {1}, one(3 * cells));

    std::vector<double> points;
    points.reserve(3 * nodes);
    for (const auto& node : mesh.nodes) {
        points.insert(points.end(), {node.x, node.y, 0.0});
    }
    const auto dataset = hdf5::write_reals(vtkhdf, "Points", {nodes, 3}, points);
    hdf5::write_text_attribute(dataset.get(), "unit", layout::length_unit);

    std::vector<std::int64_t> connectivity;
    connectivity.reserve(3 * cells);
    for (const auto& triangle : mesh.triangles) {
        for (const auto node : triangle) {
            connectivity.push_back(static_cast<std::int64_t>(node));
        }
    }
    hdf5::write_integers(vtkhdf, "Connectivity", {connectivity.size()}, connectivity);

    std::vector<std::int64_t> offsets(cells + 1);
    for (std::size_t cell = 0; cell <= cells; ++cell) {
        offsets.at(cell) = layout::triangle_nodes * static_cast<std::int64_t>(cell);
    }
    hdf5::write_integers(vtkhdf, "Offsets", {offsets.size()}, offsets);
    hdf5::write_bytes(
        vtkhdf, "Types",
        std::vector<std::uint8_t>(cells, static_cast<std::uint8_t>(layout::triangle)));
}

void write_fields(hid_t vtkhdf, const Mesh& mesh, const Solution& solution) {
    const auto point_data = hdf5::create_group(vtkhdf, layout::point_data);
    const auto potential =
        hdf5::write_reals(point_data.get(), "A", {solution.potential.size()}, solution.potential);
    hdf5::write_text_attribute(potential.get(), "unit", layout::potential_unit);

    const auto cell_data = hdf5::create_group(vtkhdf, layout::cell_data);
    std::vector<double> induction;
    for (const auto& value : flux_density(mesh, solution)) {
        induction.insert(induction.end(), {value.x, value.y, 0.0});
    }
    const auto dataset =
        hdf5::write_reals(cell_data.get(), "B", {mesh.triangles.size(), 3}, induction);
    hdf5::write_text_attribute(dataset.get(), "unit", layout::induction_unit);

    std::vector<std::int64_t> regions;
    regions.reserve(mesh.triangle_regions.size());
    for (const auto region : mesh.triangle_regions) {
        regions.push_back(static_cast<std::int64_t>(region));
    }
    hdf5::write_integers(cell_data.get(), "region", {regions.size()}, regions);
}

void write_run(hid_t file, const Mesh& mesh, const Solution& solution, const RunRecord& run) {
    const auto group = hdf5::create_group(file, layout::run);
    hdf5::write_text_attribute(group.get(), "format_version", layout::format_version);
    hdf5::write_text_attribute(group.get(), "software", run.software);
    hdf5::write_text_attribute(group.get(), "status",
                               solution.converged ? layout::converged : layout::not_converged);
    hdf5::write_text(group.get(), "input", run.input);
    hdf5::write_text(group.get(), "effective_input", run.effective_input);
    (void)hdf5::write_reals(group.get(), "residuals", {solution.residual_history.size()},
                            solution.residual_history);
    hdf5::write_texts(group.get(), "region_names", mesh.regions);
}

} // namespace

std::vector<std::byte> write_result(const Mesh& mesh, const Solution& solution,
                                    const RunRecord& run) {
    const hdf5::QuietErrors quiet;
    const auto file = hdf5::create_in_memory();
    {
        const auto vtkhdf = hdf5::create_group(file.get(), layout::vtkhdf);
        hdf5::write_integer_attribute(vtkhdf.get(), "Version",
                                      std::vector{layout::vtkhdf_major, layout::vtkhdf_minor});
        hdf5::write_text_attribute(vtkhdf.get(), "Type", layout::unstructured_grid);
        write_mesh(vtkhdf.get(), mesh);
        write_fields(vtkhdf.get(), mesh, solution);
    }
    write_run(file.get(), mesh, solution, run);
    return hdf5::image_of(file.get());
}

} // namespace azfem
