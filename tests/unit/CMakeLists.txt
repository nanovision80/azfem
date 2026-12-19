# SPDX-License-Identifier: GPL-3.0-or-later

find_package(Catch2 3 REQUIRED)
include(Catch)

add_executable(unit_tests smoke_test.cpp)
target_link_libraries(unit_tests PRIVATE Catch2::Catch2WithMain)
catch_discover_tests(unit_tests)
