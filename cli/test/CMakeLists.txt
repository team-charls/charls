# SPDX-FileCopyrightText: © 2026 Team CharLS
# SPDX-License-Identifier: BSD-3-Clause

add_executable(charls-cli-test
  compare-test.cpp
  decode-test.cpp
  encode-test.cpp
  test-support.cpp
  utility-test.cpp
)

target_precompile_headers(charls-cli-test PRIVATE pch.hpp)

target_include_directories(charls-cli-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../..)

target_link_libraries(charls-cli-test PRIVATE charls-cli-core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(charls-cli-test DISCOVERY_MODE PRE_TEST)
