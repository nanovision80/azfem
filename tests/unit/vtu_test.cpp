// SPDX-License-Identifier: GPL-3.0-or-later

// Exportação para VTU, o XML UnstructuredGrid do VTK, em texto (DESIGN, D44).

#include "core/model/mesh.hpp"
#include "core/model/solution.hpp"
#include "io_hdf5/io_hdf5.hpp"

#include <catch2/catch_test_macros.hpp>

#include <bit>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace {

azfem::Result one_triangle() {
    azfem::Result result;
    result.mesh.nodes = {{.x = 0.0, .y = 0.0}, {.x = 1.0, .y = 0.0}, {.x = 0.0, .y = 1.0}};
    result.mesh.triangles = {{0, 1, 2}};
    result.mesh.regions = {"bar"};
    result.mesh.triangle_regions = {0};
    result.solution.potential = {0.1, 0.2, 0.3};
    result.solution.converged = true;
    result.solution.residual_history = {1.0};
    result.induction = {{.x = 0.5, .y = -0.25}};
    return result;
}

// Os números de um DataArray, lidos de volta com from_chars, que converte sem arredondar de novo.
std::vector<double> numbers_of(std::string_view text, std::string_view name) {
    const auto start = text.find(std::string("Name=\"") + std::string(name) + "\"");
    const auto open = text.find('>', start) + 1;
    const auto close = text.find("</DataArray>", open);
    std::istringstream tokens{std::string(text.substr(open, close - open))};
    std::vector<double> numbers;
    for (std::string token; tokens >> token;) {
        double value = 0.0;
        const auto* const end = std::to_address(token.end());
        const auto [stop, error] = std::from_chars(token.data(), end, value);
        if (error != std::errc{} || stop != end) {
            break;
        }
        numbers.push_back(value);
    }
    return numbers;
}

} // namespace

TEST_CASE("o VTU de um triângulo", "[vtu]") {
    CHECK(azfem::write_vtu(one_triangle()) ==
          R"(<?xml version="1.0"?>
<VTKFile type="UnstructuredGrid" version="1.0" byte_order="LittleEndian">
  <UnstructuredGrid>
    <Piece NumberOfPoints="3" NumberOfCells="1">
      <PointData Scalars="A">
        <DataArray type="Float64" Name="A" format="ascii">
          0.10000000000000001
          0.20000000000000001
          0.29999999999999999
        </DataArray>
      </PointData>
      <CellData Vectors="B">
        <DataArray type="Float64" Name="B" NumberOfComponents="3" format="ascii">
          0.5 -0.25 0
        </DataArray>
        <DataArray type="Int64" Name="region" format="ascii">
          0
        </DataArray>
      </CellData>
      <Points>
        <DataArray type="Float64" Name="Points" NumberOfComponents="3" format="ascii">
          0 0 0
          1 0 0
          0 1 0
        </DataArray>
      </Points>
      <Cells>
        <DataArray type="Int64" Name="connectivity" format="ascii">
          0 1 2
        </DataArray>
        <DataArray type="Int64" Name="offsets" format="ascii">
          3
        </DataArray>
        <DataArray type="UInt8" Name="types" format="ascii">
          5
        </DataArray>
      </Cells>
    </Piece>
  </UnstructuredGrid>
</VTKFile>
)");
}

TEST_CASE("o VTU guarda os números sem perda", "[vtu]") {
    // Com 17 algarismos significativos, todo double volta igual, bit a bit.
    auto result = one_triangle();
    result.solution.potential = {1.0 / 3.0, -2.0 / 7.0, 6.02214076e23};
    const auto numbers = numbers_of(azfem::write_vtu(result), "A");
    REQUIRE(numbers.size() == result.solution.potential.size());
    for (std::size_t i = 0; i < numbers.size(); ++i) {
        CHECK(std::bit_cast<std::uint64_t>(numbers.at(i)) ==
              std::bit_cast<std::uint64_t>(result.solution.potential.at(i)));
    }
}
