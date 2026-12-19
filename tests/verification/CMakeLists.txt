# SPDX-License-Identifier: GPL-3.0-or-later

# Verificação contra soluções analíticas e ordem de convergência (DESIGN, seção 7 e D27).
add_executable(verification_tests
    coaxial_test.cpp
    end_to_end_test.cpp
    exact_solutions.cpp
    magnet_cylinder_test.cpp
    methods_agree_test.cpp
    nonlinear_coaxial_test.cpp
    square_bar_test.cpp)
target_link_libraries(verification_tests PRIVATE io_json mesher_gmsh test_support test_main)
embed_text_file(verification_tests "${PROJECT_SOURCE_DIR}/format/examples/conductor_in_steel_box.json" example_problem)
catch_discover_tests(verification_tests)
