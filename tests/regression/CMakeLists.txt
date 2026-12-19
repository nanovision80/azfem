# SPDX-License-Identifier: GPL-3.0-or-later

# Casos fixos contra referências guardadas, com origem, versão e data (DESIGN, seção 7 e D34).
set(example "${PROJECT_SOURCE_DIR}/format/examples/conductor_in_steel_box.json")

add_executable(regression_tests case4_test.cpp)
target_link_libraries(regression_tests PRIVATE io_json mesher_gmsh test_main)
embed_text_file(regression_tests "${example}" example_problem)
catch_discover_tests(regression_tests)

# Gera as entradas do GetDP para a referência do caso 4. Compilado com o projeto para não ficar
# desatualizado, mas rodado só à mão (case4/README.md).
add_executable(case4_export case4_export.cpp)
target_link_libraries(case4_export PRIVATE io_json mesher_gmsh)
embed_text_file(case4_export "${example}" example_problem)
