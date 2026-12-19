# SPDX-License-Identifier: GPL-3.0-or-later

# No M1 o core só tem tipos de valor, em cabeçalhos; o Eigen entra no M2 (DESIGN, D4).
add_library(core INTERFACE)
target_include_directories(core INTERFACE "${PROJECT_SOURCE_DIR}/src")
