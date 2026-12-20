# SPDX-License-Identifier: GPL-3.0-or-later

add_executable(unit_tests
    bh_interpolation_test.cpp
    example.cpp
    fem_test.cpp
    mesher_test.cpp
    read_magnet_test.cpp
    read_meaning_test.cpp
    read_structure_test.cpp
    read_syntax_test.cpp
    read_units_test.cpp
    read_version_test.cpp
    result_edit.cpp
    result_test.cpp
    round_trip_test.cpp
    schema_consistency_test.cpp
    smoke_test.cpp
    solve_test.cpp
    vtu_test.cpp)
target_link_libraries(unit_tests PRIVATE io_hdf5 io_json mesher_gmsh jsoncons::jsoncons hdf5::hdf5-static
                                         test_support test_main)
# Os testes unitários não abrem arquivos: esquema e exemplo entram no binário.
embed_text_file(unit_tests "${PROJECT_SOURCE_DIR}/format/problem.v1.schema.json" problem_schema)
embed_text_file(unit_tests "${PROJECT_SOURCE_DIR}/format/examples/conductor_in_steel_box.json" example_problem)
embed_text_file(unit_tests "${PROJECT_SOURCE_DIR}/format/examples/magnet_in_air_box.json" magnet_example)
catch_discover_tests(unit_tests)
