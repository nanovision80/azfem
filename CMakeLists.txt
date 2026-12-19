# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.28)

# No Windows, o vcpkg compila com o MSVC por padrão (triplet x64-windows). O projeto
# usa só ferramentas livres, então as dependências são compiladas com o MinGW-w64 (D14).
# Precisa vir antes de project(), que é quando o vcpkg é carregado.
if(CMAKE_HOST_WIN32)
    set(VCPKG_TARGET_TRIPLET x64-mingw-static CACHE STRING "Triplet do vcpkg para o projeto")
    set(VCPKG_HOST_TRIPLET x64-mingw-static CACHE STRING "Triplet do vcpkg para ferramentas")
endif()

project(azfem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# O projeto não usa módulos do C++20; sem isso o CMake varre cada fonte à procura deles.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow)

enable_testing()
add_subdirectory(tests/unit)
