# SPDX-License-Identifier: GPL-3.0-or-later

# Roda PROGRAM com ARGUMENTS (separados por |) e confere o código de saída (EXPECTED_CODE) e os
# trechos que devem aparecer na saída padrão (EXPECTED_STDOUT) e na de erro (EXPECTED_STDERR),
# também separados por |.
string(REPLACE "|" ";" arguments "${ARGUMENTS}")
string(REPLACE "|" ";" expected_stdout "${EXPECTED_STDOUT}")
string(REPLACE "|" ";" expected_stderr "${EXPECTED_STDERR}")
execute_process(COMMAND "${PROGRAM}" ${arguments}
                RESULT_VARIABLE code OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr)
if(NOT code EQUAL EXPECTED_CODE)
    message(FATAL_ERROR "código de saída ${code}, esperado ${EXPECTED_CODE}\n"
                        "saída padrão:\n${stdout}\nsaída de erro:\n${stderr}")
endif()
foreach(fragment IN LISTS expected_stdout)
    string(FIND "${stdout}" "${fragment}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "faltou \"${fragment}\" na saída padrão:\n${stdout}")
    endif()
endforeach()
foreach(fragment IN LISTS expected_stderr)
    string(FIND "${stderr}" "${fragment}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "faltou \"${fragment}\" na saída de erro:\n${stderr}")
    endif()
endforeach()
