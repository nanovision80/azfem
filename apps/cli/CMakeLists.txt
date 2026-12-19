# SPDX-License-Identifier: GPL-3.0-or-later

add_executable(azfem main.cpp)
target_link_libraries(azfem PRIVATE io_json)
