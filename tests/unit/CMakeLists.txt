# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Catch2 3 REQUIRED)
include(Catch)

add_executable(unit_tests
    example.cpp
    main.cpp
    read_meaning_test.cpp
    read_structure_test.cpp
    read_syntax_test.cpp
    read_units_test.cpp
    read_version_test.cpp
    round_trip_test.cpp
    schema_consistency_test.cpp
    smoke_test.cpp)
target_link_libraries(unit_tests PRIVATE io_json jsoncons::jsoncons Catch2::Catch2)
# No Windows o ponto de entrada é wmain (ver main.cpp).
if(WIN32)
    target_link_options(unit_tests PRIVATE -municode)
endif()
# Os testes unitários não abrem arquivos: esquema e exemplo entram no binário.
embed_text_file(unit_tests "${PROJECT_SOURCE_DIR}/format/problem.v1.schema.json" problem_schema)
embed_text_file(unit_tests "${PROJECT_SOURCE_DIR}/format/examples/conductor_in_steel_box.json" example_problem)
catch_discover_tests(unit_tests)
