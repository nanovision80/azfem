# SPDX-License-Identifier: GPL-3.0-or-later

add_library(mesher_gmsh mesh_problem.cpp)
target_link_libraries(mesher_gmsh PUBLIC core PRIVATE gmsh::gmsh)
