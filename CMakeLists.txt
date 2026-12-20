# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.28)

# No Windows, o vcpkg compila com o MSVC por padrão (triplet x64-windows). O projeto
# usa só ferramentas livres, então as dependências são compiladas com o MinGW-w64 (D14).
# Precisa vir antes de project(), que é quando o vcpkg é carregado.
if(CMAKE_HOST_WIN32)
    set(VCPKG_TARGET_TRIPLET x64-mingw-static CACHE STRING "Triplet do vcpkg para o projeto")
    set(VCPKG_HOST_TRIPLET x64-mingw-static CACHE STRING "Triplet do vcpkg para ferramentas")
endif()

project(azfem VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# O projeto não usa módulos do C++20; sem isso o CMake varre cada fonte à procura deles.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow)
# O jsoncons gera objetos com mais seções do que o COFF comum aceita (32 767). Sem -mbig-obj,
# o GCC do MinGW-w64 produz objetos que não ligam; o Clang passa ao formato grande sozinho.
if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wa,-mbig-obj)
endif()

find_package(Catch2 3 REQUIRED)
find_package(Eigen3 CONFIG REQUIRED)
find_package(gmsh CONFIG REQUIRED)
find_package(hdf5 CONFIG REQUIRED)
find_package(jsoncons CONFIG REQUIRED)
include(Catch)

# Gera um cabeçalho que expõe o conteúdo de um arquivo de texto como std::string_view, para
# que esquema e exemplos de format/ cheguem ao código sem abrir arquivos em tempo de execução.
# O arquivo não pode conter `@` nem a sequência `)embedded"`.
function(embed_text_file target file name)
    file(READ "${file}" content)
    file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/embedded/${name}.hpp" CONTENT [=[
// Gerado pelo CMake a partir de @file@. Não edite.
#pragma once

#include <string_view>

namespace azfem::embedded {
inline constexpr std::string_view @name@ = R"embedded(@content@)embedded";
} // namespace azfem::embedded
]=] @ONLY)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/embedded")
endfunction()

enable_testing()
add_subdirectory(src/core)
add_subdirectory(src/io_json)
add_subdirectory(src/mesher_gmsh)
add_subdirectory(src/io_hdf5)
add_subdirectory(apps/cli)
add_subdirectory(tests/common)
add_subdirectory(tests/unit)
add_subdirectory(tests/verification)
add_subdirectory(tests/regression)
add_subdirectory(tests/cli)
