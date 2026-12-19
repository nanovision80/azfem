# SPDX-License-Identifier: GPL-3.0-or-later

# Alvo importado gmsh::gmsh para a biblioteca instalada pela porta própria (DESIGN, D7).
# As bibliotecas do sistema são as que o CMakeLists.txt do Gmsh 4.15.2 acrescenta.

if(TARGET gmsh::gmsh)
    return()
endif()

get_filename_component(_gmsh_prefix "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
find_library(GMSH_LIBRARY_RELEASE NAMES gmsh PATHS "${_gmsh_prefix}/lib" NO_DEFAULT_PATH REQUIRED)
find_library(GMSH_LIBRARY_DEBUG NAMES gmsh PATHS "${_gmsh_prefix}/debug/lib" NO_DEFAULT_PATH)

add_library(gmsh::gmsh STATIC IMPORTED)
set_target_properties(gmsh::gmsh PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${_gmsh_prefix}/include"
    IMPORTED_LOCATION "${GMSH_LIBRARY_RELEASE}"
    IMPORTED_LOCATION_RELEASE "${GMSH_LIBRARY_RELEASE}")
if(GMSH_LIBRARY_DEBUG)
    set_target_properties(gmsh::gmsh PROPERTIES IMPORTED_LOCATION_DEBUG "${GMSH_LIBRARY_DEBUG}")
endif()
if(WIN32)
    set_property(TARGET gmsh::gmsh PROPERTY INTERFACE_LINK_LIBRARIES winmm wsock32 ws2_32 psapi)
else()
    set_property(TARGET gmsh::gmsh PROPERTY INTERFACE_LINK_LIBRARIES ${CMAKE_DL_LIBS})
endif()

unset(_gmsh_prefix)
