# SPDX-FileCopyrightText: © 2026 Team CharLS
# SPDX-License-Identifier: BSD-3-Clause

add_executable(charls-cli-test
  benchmark-test.cpp
  compare-test.cpp
  decode-test.cpp
  encode-test.cpp
  test-support.cpp
  utility-test.cpp
)

target_precompile_headers(charls-cli-test PRIVATE pch.hpp)

target_include_directories(charls-cli-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../..)

if(NOT TARGET GTest::gtest_main)
  find_package(GTest REQUIRED)
endif()

target_link_libraries(charls-cli-test PRIVATE charls-cli-core GTest::gtest_main)

if(WIN32 AND BUILD_SHARED_LIBS)
  add_custom_command(TARGET charls-cli-test POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "$<TARGET_FILE:charls>"
      "$<TARGET_FILE_DIR:charls-cli-test>"
  )
endif()

include(GoogleTest)
gtest_discover_tests(charls-cli-test DISCOVERY_MODE PRE_TEST)
