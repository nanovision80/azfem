# SPDX-License-Identifier: GPL-3.0-or-later

# O core só depende do Eigen, e só nas fontes: os cabeçalhos públicos usam a biblioteca padrão.
add_library(core
    fem/bh_interpolation.cpp
    fem/reluctivity.cpp
    fem/triangle_p1.cpp
    post/fields.cpp
    solve/magnetostatic.cpp)
target_include_directories(core PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(core PRIVATE Eigen3::Eigen)
