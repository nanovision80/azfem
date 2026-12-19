# SPDX-License-Identifier: GPL-3.0-or-later

add_library(io_json
    check_meaning.cpp
    read_problem.cpp
    units.cpp
    write_problem.cpp)
target_link_libraries(io_json PUBLIC core PRIVATE jsoncons::jsoncons)
embed_text_file(io_json "${PROJECT_SOURCE_DIR}/format/problem.v1.schema.json" problem_schema)
