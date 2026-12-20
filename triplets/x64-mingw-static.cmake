# SPDX-License-Identifier: GPL-3.0-or-later

# As variáveis do triplet x64-mingw-static do vcpkg, mas com as dependências só em release
# (DESIGN, D46). O nosso código continua em Debug; com o GCC, misturar as duas não muda a ABI.
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_ENV_PASSTHROUGH_UNTRACKED PATH)
set(VCPKG_CMAKE_SYSTEM_NAME MinGW)
set(VCPKG_BUILD_TYPE release)
