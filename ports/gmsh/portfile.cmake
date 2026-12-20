# SPDX-License-Identifier: GPL-3.0-or-later

# Gmsh só como biblioteca estática com o módulo de malha (DESIGN, D7). A porta oficial do vcpkg
# não serve: desliga a malha e deixa ligado o contrib/untangle, cujo código não é livre.

vcpkg_download_distfile(archive
    URLS "https://gmsh.info/src/gmsh-${VERSION}-source.tgz"
    FILENAME "gmsh-${VERSION}-source.tgz"
    SHA512 9e05267e3d2bae54eeab21b384ab5cc85383e8040ed622ff859485fabd3dc9fc4b5a87d9d58acf3fc5573471d9c3c8e0831df4f44ae196d1a26ecbe9c613753c
)
vcpkg_extract_source_archive(source_path ARCHIVE "${archive}")

# Todo módulo opcional que o Gmsh liga por padrão fica desligado, menos o Mesh. Ficam também o
# Eigen (o malhador 2D inverte matrizes), usado a partir do vcpkg para ser o mesmo do core, e o
# tinyobjloader (MIT), que o Gmsh 4.15.2 inclui sempre.
set(disabled_modules
    ALGLIB ANN BAMG BLOSSOM CAIRO CGNS DINTEGRATION DOMHEX FLTK GEOMETRYCENTRAL GETDP GMM GMP
    HXT KBIPACK MATHEX MED MESQUITE METIS MMG MPEG_ENCODE NETGEN NII2MESH OCC OCC_CAF ONELAB
    ONELAB_METAMODEL OPENMP OPTHOM PARSER PLUGINS POST PRO QUADMESHINGTOOLS QUADTRI SOLVER TESTS
    TINYXML2 TOUCHBAR UNTANGLE VOROPP WINSLOWUNTANGLER)
set(options
    -DENABLE_BUILD_LIB=ON
    -DENABLE_MESH=ON
    -DENABLE_EIGEN=ON
    -DENABLE_SYSTEM_CONTRIB=ON)
foreach(module IN LISTS disabled_modules)
    list(APPEND options "-DENABLE_${module}=OFF")
endforeach()
# Com o Eigen, alguns objetos passam do limite de seções do COFF comum (32 767).
if(VCPKG_TARGET_IS_MINGW)
    list(APPEND options "-DCMAKE_CXX_FLAGS=-Wa,-mbig-obj")
endif()

# O CMake do Gmsh grava doc/texinfo/version.texi na pasta do código-fonte: as configurações de
# depuração e de release, se rodarem ao mesmo tempo, disputam esse arquivo.
vcpkg_cmake_configure(SOURCE_PATH "${source_path}" DISABLE_PARALLEL_CONFIGURE OPTIONS ${options})
# Só a biblioteca: o executável gmsh recompilaria todas as fontes.
vcpkg_cmake_build(TARGET lib)

set(library "${VCPKG_TARGET_STATIC_LIBRARY_PREFIX}gmsh${VCPKG_TARGET_STATIC_LIBRARY_SUFFIX}")
file(INSTALL "${CURRENT_BUILDTREES_DIR}/${TARGET_TRIPLET}-rel/${library}"
     DESTINATION "${CURRENT_PACKAGES_DIR}/lib")
# Com VCPKG_BUILD_TYPE=release, como nos triplets do projeto (D46), não há versão de depuração.
if(NOT VCPKG_BUILD_TYPE)
    file(INSTALL "${CURRENT_BUILDTREES_DIR}/${TARGET_TRIPLET}-dbg/${library}"
         DESTINATION "${CURRENT_PACKAGES_DIR}/debug/lib")
endif()
file(INSTALL "${source_path}/api/gmsh.h" DESTINATION "${CURRENT_PACKAGES_DIR}/include")
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/gmsh-config.cmake"
     DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")
vcpkg_install_copyright(FILE_LIST "${source_path}/LICENSE.txt" "${source_path}/CREDITS.txt")
