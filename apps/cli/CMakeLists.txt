# SPDX-License-Identifier: GPL-3.0-or-later

add_executable(azfem main.cpp)
target_link_libraries(azfem PRIVATE io_hdf5 io_json mesher_gmsh)

# Nome e versão gravados em cada resultado (DESIGN, D42).
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/software.hpp" CONTENT [=[
// Gerado pelo CMake a partir de project(). Não edite.
#pragma once

#include <string_view>

namespace azfem {
inline constexpr std::string_view software = "azfem @PROJECT_VERSION@";
} // namespace azfem
]=] @ONLY)
target_include_directories(azfem PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
