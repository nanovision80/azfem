// SPDX-License-Identifier: GPL-3.0-or-later

#include "io_hdf5/io_hdf5.hpp"
#include "io_hdf5/layout.hpp"

#include "core/model/problem.hpp"

#include <cstddef>
#include <format>
#include <string>
#include <vector>

// VTU em XML texto (DESIGN, D44): a mesma malha e os campos A, B e region do resultado.
namespace azfem {

namespace {

// Com 17 algarismos significativos, todo double volta igual na leitura.
std::string real(double value) { return std::format("{:.17g}", value); }

// Um DataArray com uma tupla por linha.
void append_array(std::string& text, const std::string& header, const auto& lines) {
    text += "        <DataArray " + header + " format=\"ascii\">\n";
    for (const auto& line : lines) {
        text += "          " + line + "\n";
    }
    text += "        </DataArray>\n";
}

template <typename Item, typename Format>
std::vector<std::string> lines_of(const std::vector<Item>& items, const Format& format) {
    std::vector<std::string> lines;
    lines.reserve(items.size());
    for (const auto& item : items) {
        lines.push_back(format(item));
    }
    return lines;
}

} // namespace

std::string write_vtu(const Result& result) {
    const auto& mesh = result.mesh;
    std::string text = "<?xml version=\"1.0\"?>\n"
                       "<VTKFile type=\"UnstructuredGrid\" version=\"1.0\" "
                       "byte_order=\"LittleEndian\">\n"
                       "  <UnstructuredGrid>\n";
    text += std::format("    <Piece NumberOfPoints=\"{}\" NumberOfCells=\"{}\">\n",
                        mesh.nodes.size(), mesh.triangles.size());

    text += "      <PointData Scalars=\"A\">\n";
    append_array(text, R"(type="Float64" Name="A")",
                 lines_of(result.solution.potential, [](double value) { return real(value); }));
    text += "      </PointData>\n";

    text += "      <CellData Vectors=\"B\">\n";
    append_array(text, R"(type="Float64" Name="B" NumberOfComponents="3")",
                 lines_of(result.induction, [](const Vector2& value) {
                     return real(value.x) + " " + real(value.y) + " 0";
                 }));
    append_array(
        text, R"(type="Int64" Name="region")",
        lines_of(mesh.triangle_regions, [](std::size_t region) { return std::to_string(region); }));
    text += "      </CellData>\n";

    text += "      <Points>\n";
    append_array(text, R"(type="Float64" Name="Points" NumberOfComponents="3")",
                 lines_of(mesh.nodes, [](const Point& node) {
                     return real(node.x) + " " + real(node.y) + " 0";
                 }));
    text += "      </Points>\n";

    // Em VTU, offsets marca onde cada célula termina: 3, 6, 9, ….
    text += "      <Cells>\n";
    append_array(text, R"(type="Int64" Name="connectivity")",
                 lines_of(mesh.triangles, [](const auto& triangle) {
                     return std::format("{} {} {}", triangle.at(0), triangle.at(1), triangle.at(2));
                 }));
    std::vector<std::string> offsets;
    std::vector<std::string> types;
    for (std::size_t cell = 1; cell <= mesh.triangles.size(); ++cell) {
        offsets.push_back(std::to_string(static_cast<std::size_t>(layout::triangle_nodes) * cell));
        types.push_back(std::to_string(layout::triangle));
    }
    append_array(text, R"(type="Int64" Name="offsets")", offsets);
    append_array(text, R"(type="UInt8" Name="types")", types);
    text += "      </Cells>\n";

    text += "    </Piece>\n"
            "  </UnstructuredGrid>\n"
            "</VTKFile>\n";
    return text;
}

} // namespace azfem
