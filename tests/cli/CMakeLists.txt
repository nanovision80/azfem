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

# Comandos run, export e status (DESIGN, D41). Os resultados vão para a pasta de compilação; as
# fixtures garantem que o status e o export rodem depois do run que grava o arquivo.
set(results "${CMAKE_CURRENT_BINARY_DIR}/results")
file(MAKE_DIRECTORY "${results}")
# Uma cópia do exemplo com uma quebra de linha a mais: o mesmo problema, mas não o mesmo arquivo.
file(READ "${example}" example_content)
file(WRITE "${results}/edited_example.json" "${example_content}\n")

add_cli_test(cli_run_example
    ARGUMENTS "run|${example}|${results}/example.vtkhdf"
    EXPECTED_CODE 0
    EXPECTED_STDOUT "convergiu em ")
set_tests_properties(cli_run_example PROPERTIES FIXTURES_SETUP example_result)

add_cli_test(cli_run_without_solver_block
    ARGUMENTS "run|${PROJECT_SOURCE_DIR}/format/examples/magnet_in_air_box.json|${results}/magnet.vtkhdf"
    EXPECTED_CODE 0
    EXPECTED_STDOUT "convergiu em ")

add_cli_test(cli_run_not_converging
    ARGUMENTS "run|${CMAKE_CURRENT_SOURCE_DIR}/not_converging.json|${results}/not_converging.vtkhdf"
    EXPECTED_CODE 3
    EXPECTED_STDOUT "não convergiu em 1 iteração")
set_tests_properties(cli_run_not_converging PROPERTIES FIXTURES_SETUP not_converging_result)

add_cli_test(cli_run_invalid_input
    ARGUMENTS "run|${CMAKE_CURRENT_SOURCE_DIR}/invalid_problem.json|${results}/invalid.vtkhdf"
    EXPECTED_CODE 1
    EXPECTED_STDERR "/regions/bar/material: ")

add_cli_test(cli_run_unwritable
    ARGUMENTS "run|${example}|${results}/missing/example.vtkhdf"
    EXPECTED_CODE 2
    EXPECTED_STDERR "não foi possível gravar")

add_cli_test(cli_run_wrong_arguments
    ARGUMENTS "run|${example}"
    EXPECTED_CODE 2
    EXPECTED_STDERR "azfem run <problema.json> <resultado.vtkhdf>")

add_cli_test(cli_status_current
    ARGUMENTS "status|${example}|${results}/example.vtkhdf"
    EXPECTED_CODE 0
    EXPECTED_STDOUT "atualizado")
set_tests_properties(cli_status_current PROPERTIES FIXTURES_REQUIRED example_result)

add_cli_test(cli_status_outdated
    ARGUMENTS "status|${results}/edited_example.json|${results}/example.vtkhdf"
    EXPECTED_CODE 1
    EXPECTED_STDOUT "desatualizado")
set_tests_properties(cli_status_outdated PROPERTIES FIXTURES_REQUIRED example_result)

add_cli_test(cli_status_invalid_result
    ARGUMENTS "status|${example}|${example}"
    EXPECTED_CODE 2
    EXPECTED_STDERR "não formam um arquivo HDF5")

add_cli_test(cli_export_example
    ARGUMENTS "export|${results}/example.vtkhdf|${results}/example.vtu"
    EXPECTED_CODE 0)
set_tests_properties(cli_export_example PROPERTIES FIXTURES_REQUIRED example_result)

add_cli_test(cli_export_not_converged
    ARGUMENTS "export|${results}/not_converging.vtkhdf|${results}/not_converging.vtu"
    EXPECTED_CODE 0)
set_tests_properties(cli_export_not_converged PROPERTIES FIXTURES_REQUIRED not_converging_result)

add_cli_test(cli_export_invalid_result
    ARGUMENTS "export|${example}|${results}/invalid.vtu"
    EXPECTED_CODE 1
    EXPECTED_STDERR "não formam um arquivo HDF5")

add_cli_test(cli_export_unreadable
    ARGUMENTS "export|${results}/missing.vtkhdf|${results}/missing.vtu"
    EXPECTED_CODE 2
    EXPECTED_STDERR "missing.vtkhdf")
