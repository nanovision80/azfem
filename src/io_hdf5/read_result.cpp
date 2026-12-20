// SPDX-License-Identifier: GPL-3.0-or-later

#include "io_hdf5/hdf5_io.hpp"
#include "io_hdf5/io_hdf5.hpp"
#include "io_hdf5/layout.hpp"

#include "core/model/mesh.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

// Leitura de format/RESULTS.md, com as regras da seção 9.
namespace azfem {

namespace {

// O nome do membro dentro do grupo, para as mensagens.
std::string inside(const std::string& group, const std::string& name) { return group + "/" + name; }

// Regra 1: os membros e os atributos são exatamente os descritos.
void check_names(const std::vector<std::string>& found, const std::string& prefix,
                 std::vector<std::string> expected) {
    std::ranges::sort(expected);
    for (const auto& name : expected) {
        if (!std::ranges::binary_search(found, name)) {
            throw InvalidResult(prefix + name + ": falta no arquivo");
        }
    }
    for (const auto& name : found) {
        if (!std::ranges::binary_search(expected, name)) {
            throw InvalidResult(prefix + name + ": não faz parte do formato");
        }
    }
}

void check_members(hid_t group, const std::string& path, std::vector<std::string> expected) {
    check_names(hdf5::members(group, path), path + "/", std::move(expected));
}

void check_attributes(hid_t object, const std::string& path, std::vector<std::string> expected) {
    check_names(hdf5::attributes(object, path), path + "@", std::move(expected));
}

// Regra 2: as dimensões gravadas.
void check_shape(const std::vector<hsize_t>& shape, const std::vector<hsize_t>& expected,
                 const std::string& path) {
    if (shape != expected) {
        const auto text = [](const std::vector<hsize_t>& dimensions) {
            std::string result = "[";
            for (std::size_t i = 0; i < dimensions.size(); ++i) {
                result += (i == 0 ? "" : ", ") + std::to_string(dimensions.at(i));
            }
            return result + "]";
        };
        throw InvalidResult(path + ": dimensões " + text(shape) + ", esperadas " + text(expected));
    }
}

// Regra 3: o atributo de texto tem o valor descrito.
void check_text(const std::string& found, const std::string& expected, const std::string& path) {
    if (found != expected) {
        throw InvalidResult(path + ": \"" + found + "\", esperado \"" + expected + "\"");
    }
}

// Um conjunto de dados com o atributo unit, e só ele.
void check_unit(hid_t parent, const std::string& name, const std::string& path,
                const std::string& unit) {
    const auto dataset = hdf5::open_dataset(parent, name, path);
    check_attributes(dataset.get(), path, {"unit"});
    check_text(hdf5::read_text_attribute(dataset.get(), "unit", path + "@unit"), unit,
               path + "@unit");
}

void check_no_attributes(hid_t parent, const std::string& name, const std::string& path) {
    const auto dataset = hdf5::open_dataset(parent, name, path);
    check_attributes(dataset.get(), path, {});
}

// Regra 4: índices de 0 a bound − 1.
std::vector<std::size_t> indices(const std::vector<std::int64_t>& values, std::size_t bound,
                                 const std::string& path) {
    std::vector<std::size_t> result;
    result.reserve(values.size());
    for (const auto value : values) {
        if (value < 0 || std::cmp_greater_equal(value, bound)) {
            throw InvalidResult(
                path + ": índice " + std::to_string(value) + " fora do intervalo" +
                (bound == 0 ? ", que está vazio" : " de 0 a " + std::to_string(bound - 1)));
        }
        result.push_back(static_cast<std::size_t>(value));
    }
    return result;
}

// Regra 7: aceita qualquer correção da 1.0, como na entrada (format/SPEC.md, seção 12).
void check_version(const std::string& version, const std::string& path) {
    std::array<std::string, 3> numbers;
    std::size_t current = 0;
    bool well_formed = !version.empty();
    for (const char character : version) {
        if (character == '.') {
            well_formed = well_formed && ++current < numbers.size();
        } else if (character >= '0' && character <= '9' && current < numbers.size()) {
            numbers.at(current) += character;
        } else {
            well_formed = false;
        }
    }
    const auto malformed = [](const std::string& number) {
        return number.empty() || (number.size() > 1 && number.front() == '0');
    };
    if (!well_formed || current != numbers.size() - 1 || std::ranges::any_of(numbers, malformed)) {
        throw InvalidResult(path + ": \"" + version + "\" não está na forma maior.menor.correção");
    }
    // Sem zeros à esquerda, comparar os textos basta.
    if (numbers.at(0) == "1" && numbers.at(1) == "0") {
        return;
    }
    if (numbers.at(0) == "0") {
        throw InvalidResult(path + ": a versão " + version +
                            " do formato não é suportada; este programa lê a 1.0");
    }
    throw InvalidResult(path + ": a versão " + version +
                        " do formato é mais nova que a suportada por este programa (1.0)");
}

std::int64_t single_count(hid_t vtkhdf, const std::string& name) {
    const auto path = inside("/VTKHDF", name);
    check_no_attributes(vtkhdf, name, path);
    const auto count = hdf5::read_integers(vtkhdf, name, path);
    check_shape(count.shape, {1}, path);
    return count.values.front();
}

void check_count(std::int64_t found, std::size_t expected, const std::string& path) {
    if (std::cmp_not_equal(found, expected)) {
        throw InvalidResult(path + ": " + std::to_string(found) + ", esperado " +
                            std::to_string(expected));
    }
}

struct Run {
    RunRecord record;
    bool converged = false;
    std::vector<double> residuals;
    std::vector<std::string> regions;
};

Run read_run(hid_t file) {
    const std::string path = "/run";
    const auto group = hdf5::open_group(file, layout::run, path);
    check_attributes(group.get(), path, {"format_version", "software", "status"});
    check_members(group.get(), path, {"effective_input", "input", "region_names", "residuals"});

    Run run;
    run.record.software = hdf5::read_text_attribute(group.get(), "software", "/run@software");
    const auto status = hdf5::read_text_attribute(group.get(), "status", "/run@status");
    if (status != layout::converged && status != layout::not_converged) {
        throw InvalidResult("/run@status: \"" + status + "\" não é \"" + layout::converged +
                            "\" nem \"" + layout::not_converged + "\"");
    }
    run.converged = status == layout::converged;
    for (const auto* name : {"input", "effective_input", "region_names", "residuals"}) {
        check_no_attributes(group.get(), name, inside(path, name));
    }
    run.record.input = hdf5::read_text(group.get(), "input", "/run/input");
    run.record.effective_input =
        hdf5::read_text(group.get(), "effective_input", "/run/effective_input");
    run.regions = hdf5::read_texts(group.get(), "region_names", "/run/region_names");
    auto residuals = hdf5::read_reals(group.get(), "residuals", "/run/residuals");
    check_shape(residuals.shape, {residuals.values.size()}, "/run/residuals");
    if (residuals.values.empty()) {
        throw InvalidResult("/run/residuals: vazio; deveria ter ao menos o valor inicial, 1");
    }
    run.residuals = std::move(residuals.values);
    return run;
}

void read_mesh(hid_t vtkhdf, Mesh& mesh) {
    const auto points = hdf5::read_reals(vtkhdf, "Points", "/VTKHDF/Points");
    if (points.shape.size() != 2) {
        throw InvalidResult("/VTKHDF/Points: deveria ter duas dimensões, N × 3");
    }
    const std::size_t nodes = points.shape.front();
    check_shape(points.shape, {nodes, 3}, "/VTKHDF/Points");
    check_unit(vtkhdf, "Points", "/VTKHDF/Points", layout::length_unit);
    for (std::size_t node = 0; node < nodes; ++node) {
        mesh.nodes.push_back(
            {.x = points.values.at(3 * node), .y = points.values.at((3 * node) + 1)});
    }

    check_no_attributes(vtkhdf, "Types", "/VTKHDF/Types");
    const auto types = hdf5::read_integers(vtkhdf, "Types", "/VTKHDF/Types");
    check_shape(types.shape, {types.values.size()}, "/VTKHDF/Types");
    const std::size_t cells = types.values.size();
    for (const auto type : types.values) {
        if (type != layout::triangle) {
            throw InvalidResult("/VTKHDF/Types: o valor " + std::to_string(type) +
                                " não é 5, o triângulo");
        }
    }

    check_count(single_count(vtkhdf, "NumberOfPoints"), nodes, "/VTKHDF/NumberOfPoints");
    check_count(single_count(vtkhdf, "NumberOfCells"), cells, "/VTKHDF/NumberOfCells");
    check_count(single_count(vtkhdf, "NumberOfConnectivityIds"), 3 * cells,
                "/VTKHDF/NumberOfConnectivityIds");

    check_no_attributes(vtkhdf, "Offsets", "/VTKHDF/Offsets");
    const auto offsets = hdf5::read_integers(vtkhdf, "Offsets", "/VTKHDF/Offsets");
    check_shape(offsets.shape, {cells + 1}, "/VTKHDF/Offsets");
    for (std::size_t cell = 0; cell <= cells; ++cell) {
        if (offsets.values.at(cell) != layout::triangle_nodes * static_cast<std::int64_t>(cell)) {
            throw InvalidResult("/VTKHDF/Offsets: deveria valer 0, 3, 6, …, 3M");
        }
    }

    check_no_attributes(vtkhdf, "Connectivity", "/VTKHDF/Connectivity");
    const auto connectivity = hdf5::read_integers(vtkhdf, "Connectivity", "/VTKHDF/Connectivity");
    check_shape(connectivity.shape, {3 * cells}, "/VTKHDF/Connectivity");
    const auto corners = indices(connectivity.values, nodes, "/VTKHDF/Connectivity");
    for (std::size_t cell = 0; cell < cells; ++cell) {
        mesh.triangles.push_back(
            {corners.at(3 * cell), corners.at((3 * cell) + 1), corners.at((3 * cell) + 2)});
    }
}

void read_fields(hid_t vtkhdf, Result& result) {
    const std::size_t nodes = result.mesh.nodes.size();
    const std::size_t cells = result.mesh.triangles.size();

    const auto point_data = hdf5::open_group(vtkhdf, layout::point_data, "/VTKHDF/PointData");
    check_members(point_data.get(), "/VTKHDF/PointData", {"A"});
    check_attributes(point_data.get(), "/VTKHDF/PointData", {});
    auto potential = hdf5::read_reals(point_data.get(), "A", "/VTKHDF/PointData/A");
    check_shape(potential.shape, {nodes}, "/VTKHDF/PointData/A");
    check_unit(point_data.get(), "A", "/VTKHDF/PointData/A", layout::potential_unit);
    result.solution.potential = std::move(potential.values);

    const auto cell_data = hdf5::open_group(vtkhdf, layout::cell_data, "/VTKHDF/CellData");
    check_members(cell_data.get(), "/VTKHDF/CellData", {"B", "region"});
    check_attributes(cell_data.get(), "/VTKHDF/CellData", {});
    const auto induction = hdf5::read_reals(cell_data.get(), "B", "/VTKHDF/CellData/B");
    check_shape(induction.shape, {cells, 3}, "/VTKHDF/CellData/B");
    check_unit(cell_data.get(), "B", "/VTKHDF/CellData/B", layout::induction_unit);
    for (std::size_t cell = 0; cell < cells; ++cell) {
        result.induction.push_back(
            {.x = induction.values.at(3 * cell), .y = induction.values.at((3 * cell) + 1)});
    }

    check_no_attributes(cell_data.get(), "region", "/VTKHDF/CellData/region");
    const auto regions = hdf5::read_integers(cell_data.get(), "region", "/VTKHDF/CellData/region");
    check_shape(regions.shape, {cells}, "/VTKHDF/CellData/region");
    result.mesh.triangle_regions =
        indices(regions.values, result.mesh.regions.size(), "/VTKHDF/CellData/region");
}

// A versão vem antes de tudo: num arquivo mais novo, um membro desconhecido é esperado, e a
// mensagem certa é a da versão (format/SPEC.md, seção 12, regra 4).
void check_version_first(hid_t file) {
    const auto root = hdf5::members(file, "/");
    if (!std::ranges::binary_search(root, std::string(layout::run))) {
        return;
    }
    const auto group = hdf5::open_group(file, layout::run, "/run");
    const auto names = hdf5::attributes(group.get(), "/run");
    if (std::ranges::binary_search(names, std::string("format_version"))) {
        check_version(
            hdf5::read_text_attribute(group.get(), "format_version", "/run@format_version"),
            "/run@format_version");
    }
}

Result read_file(hid_t file) {
    check_version_first(file);
    check_members(file, "", {layout::run, layout::vtkhdf});
    check_attributes(file, "/", {});
    auto run = read_run(file);

    const auto vtkhdf = hdf5::open_group(file, layout::vtkhdf, "/VTKHDF");
    check_attributes(vtkhdf.get(), "/VTKHDF", {"Type", "Version"});
    check_text(hdf5::read_text_attribute(vtkhdf.get(), "Type", "/VTKHDF@Type"),
               layout::unstructured_grid, "/VTKHDF@Type");
    check_shape(hdf5::read_integer_attribute(vtkhdf.get(), "Version", "/VTKHDF@Version").shape, {2},
                "/VTKHDF@Version");
    check_members(vtkhdf.get(), "/VTKHDF",
                  {"CellData", "Connectivity", "NumberOfCells", "NumberOfConnectivityIds",
                   "NumberOfPoints", "Offsets", "PointData", "Points", "Types"});

    Result result;
    result.mesh.regions = std::move(run.regions);
    read_mesh(vtkhdf.get(), result.mesh);
    read_fields(vtkhdf.get(), result);
    result.solution.converged = run.converged;
    result.solution.residual_history = std::move(run.residuals);
    result.run = std::move(run.record);
    return result;
}

} // namespace

Result read_result(std::span<const std::byte> bytes) {
    if (bytes.empty()) {
        throw InvalidResult("o arquivo está vazio");
    }
    const hdf5::QuietErrors quiet;
    try {
        const auto file = [&bytes] {
            try {
                return hdf5::open_in_memory(bytes);
            } catch (const hdf5::Error&) {
                throw InvalidResult("os bytes não formam um arquivo HDF5");
            }
        }();
        return read_file(file.get());
    } catch (const hdf5::Error& error) {
        throw InvalidResult(error.what());
    }
}

} // namespace azfem
