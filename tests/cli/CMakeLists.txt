# SPDX-License-Identifier: GPL-3.0-or-later

# Testes do executável (DESIGN, D24). Ficam fora de tests/unit porque leem arquivos.
function(add_cli_test name)
    cmake_parse_arguments(PARSE_ARGV 1 test "" "ARGUMENTS;EXPECTED_CODE;EXPECTED_STDOUT;EXPECTED_STDERR" "")
    add_test(NAME ${name}
             COMMAND "${CMAKE_COMMAND}"
                     "-DPROGRAM=$<TARGET_FILE:azfem>"
                     "-DARGUMENTS=${test_ARGUMENTS}"
                     "-DEXPECTED_CODE=${test_EXPECTED_CODE}"
                     "-DEXPECTED_STDOUT=${test_EXPECTED_STDOUT}"
                     "-DEXPECTED_STDERR=${test_EXPECTED_STDERR}"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/run_cli.cmake")
endfunction()

set(example "${PROJECT_SOURCE_DIR}/format/examples/conductor_in_steel_box.json")

add_cli_test(cli_valid_file
    ARGUMENTS "validate|${example}"
    EXPECTED_CODE 0
    EXPECTED_STDOUT "válido")

add_cli_test(cli_invalid_file_reports_all_errors
    ARGUMENTS "validate|${CMAKE_CURRENT_SOURCE_DIR}/invalid_problem.json"
    EXPECTED_CODE 1
    EXPECTED_STDERR "/regions/bar/material: |/materials/steel/magnetic/b/values/2: |/boundaries/1/curves/0: ")

add_cli_test(cli_without_arguments
    EXPECTED_CODE 2
    EXPECTED_STDERR "uso: azfem validate <arquivo>")

add_cli_test(cli_unknown_command
    ARGUMENTS "check|${example}"
    EXPECTED_CODE 2
    EXPECTED_STDERR "uso: azfem validate <arquivo>")

add_cli_test(cli_unreadable_file
    ARGUMENTS "validate|${CMAKE_CURRENT_SOURCE_DIR}/missing.json"
    EXPECTED_CODE 2
    EXPECTED_STDERR "missing.json")
