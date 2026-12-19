# SPDX-License-Identifier: GPL-3.0-or-later

# Ponto de entrada comum dos testes (ver main.cpp): no Windows é wmain.
add_library(test_main STATIC main.cpp)
target_link_libraries(test_main PUBLIC Catch2::Catch2)
if(WIN32)
    target_link_options(test_main INTERFACE -municode)
endif()

# Malhas estruturadas e normas, usadas pelos testes unitários e de verificação.
add_library(test_support STATIC norms.cpp structured_mesh.cpp)
target_include_directories(test_support PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(test_support PUBLIC core)
