# SPDX-FileCopyrightText: © 2026 Team CharLS
# SPDX-License-Identifier: BSD-3-Clause

add_library(charls-cli-core STATIC "")

target_sources(charls-cli-core
  PRIVATE
    src/benchmark.cpp
    src/benchmark.hpp
    src/compare.cpp
    src/compare.hpp
    src/decode.cpp
    src/decode.hpp
    src/encode.cpp
    src/encode.hpp
    src/pch.hpp
    src/utility.cpp
    src/utility.hpp
)

target_precompile_headers(charls-cli-core PRIVATE src/pch.hpp)

target_link_libraries(charls-cli-core PUBLIC charls)

if(CHARLS_CPP_STANDARD_LIBRARY_HARDENING)
  enable_cpp_standard_library_hardening(charls-cli-core)
endif()

add_executable(charls-cli "")

target_sources(charls-cli
  PRIVATE
    src/main.cpp
)

target_precompile_headers(charls-cli PRIVATE src/pch.hpp)

if(CHARLS_CPP_STANDARD_LIBRARY_HARDENING)
  enable_cpp_standard_library_hardening(charls-cli)
endif()

# Use argparse provided by vcpkg. Prefer system/vcpkg first
# and fall back to fetching the project so builds work without vcpkg configured.
find_package(argparse QUIET)
if(NOT argparse_FOUND)
  include(FetchContent)
  FetchContent_Declare(
    argparse
    GIT_REPOSITORY https://github.com/p-ranav/argparse.git
    GIT_TAG 3eda91b2e1ce7d569f84ba295507c4cd8fd96910
  )
  FetchContent_MakeAvailable(argparse)
endif()

if(WIN32 AND MSVC)
  # Only add the manifest file when building a Windows app
  target_sources(charls-cli PRIVATE src/app.manifest)
endif()

set_target_properties(charls-cli PROPERTIES CXX_VISIBILITY_PRESET hidden)

target_link_libraries(charls-cli PRIVATE charls-cli-core)
target_link_libraries(charls-cli PRIVATE argparse::argparse)

if(CHARLS_BUILD_TESTS)
  add_subdirectory(test)
endif()
