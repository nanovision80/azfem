// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>

// Nomes, unidades e valores fixos de format/RESULTS.md, comuns ao gravador e ao leitor.
namespace azfem::layout {

inline constexpr const char* format_version = "1.0.0";

inline constexpr const char* vtkhdf = "VTKHDF";
inline constexpr const char* run = "run";
inline constexpr const char* point_data = "PointData";
inline constexpr const char* cell_data = "CellData";

inline constexpr const char* unstructured_grid = "UnstructuredGrid";
inline constexpr std::int64_t vtkhdf_major = 1;
inline constexpr std::int64_t vtkhdf_minor = 0;
inline constexpr std::int64_t triangle = 5; // tipo de célula do VTK
inline constexpr std::int64_t triangle_nodes = 3;

inline constexpr const char* converged = "converged";
inline constexpr const char* not_converged = "not_converged";

inline constexpr const char* length_unit = "m";
inline constexpr const char* potential_unit = "Wb/m";
inline constexpr const char* induction_unit = "T";

} // namespace azfem::layout
