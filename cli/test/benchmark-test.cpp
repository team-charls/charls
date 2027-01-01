// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "cli/src/benchmark.hpp"

#include "test-support.hpp"
#include "cli/src/encode.hpp"

namespace charls::cli::test {

using std::array;

TEST(benchmark_test, benchmark_encode_grayscale)
{
    const temporary_file first{"-first.ppm"};
    constexpr array pixels1{std::byte{1}, std::byte{2}};
    write_pnm(first.path(), netpbm_format::portable_graymap_binary, 2, 1, 255, pixels1);

    benchmark_encode(first.path(), 1);

    SUCCEED();
}

TEST(benchmark_test, benchmark_encode_pixmap)
{
    const temporary_file first{"-first.ppm"};
    constexpr array pixels1{std::byte{1}, std::byte{2}, std::byte{1}, std::byte{2}, std::byte{1}, std::byte{2}};
    write_pnm(first.path(), netpbm_format::portable_pixmap_binary, 2, 1, 255, pixels1);

    benchmark_encode(first.path(), 1);

    SUCCEED();
}

TEST(benchmark_test, benchmark_decode)
{
    const temporary_file input{".pgm"};
    const temporary_file encoded{".jls"};
    constexpr std::array pixels{std::byte{10}, std::byte{20}, std::byte{30}, std::byte{40}};
    write_pnm(input.path(), netpbm_format::portable_graymap_binary, 2, 2, 255, pixels);

    encode_netpbm(input.path(), encoded.path(), default_interleave_mode, 0, 0);
        
    benchmark_decode(encoded.path(), 1);

    SUCCEED();
}

}
