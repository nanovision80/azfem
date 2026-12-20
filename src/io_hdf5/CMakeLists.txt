# SPDX-License-Identifier: GPL-3.0-or-later

add_library(io_hdf5
    hdf5_io.cpp
    read_result.cpp
    write_result.cpp
    write_vtu.cpp)
target_link_libraries(io_hdf5 PUBLIC core PRIVATE hdf5::hdf5-static)
