// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "cli/src/decode.hpp"

#include "test-support.hpp"

#include "cli/src/compare.hpp"
#include "cli/src/encode.hpp"

#include <string_view>

namespace charls::cli::test {

namespace {

using std::string_view;

TEST(decode_test, decode_pgm_round_trip)
{
    const temporary_file input{".pgm"};
    const temporary_file encoded{".jls"};
    const temporary_file decoded{".pnm"};
    constexpr std::array pixels{std::byte{10}, std::byte{20}, std::byte{30}, std::byte{40}};
    write_pnm(input.path(), netpbm_format::portable_graymap_binary, 2, 2, 255, pixels);

    encode_netpbm(input.path(), encoded.path(), default_interleave_mode, 0, 0);
    decode_to_pnm(encoded.path(), decoded.path());

    EXPECT_TRUE(compare_netpbm(input.path(), decoded.path()));
}

TEST(decode_test, decode_planar_ppm_round_trip)
{
    const temporary_file input{".ppm"};
    const temporary_file encoded{".jls"};
    const temporary_file decoded{".pnm"};
    constexpr std::array pixels{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}, std::byte{6}};
    write_pnm(input.path(), netpbm_format::portable_pixmap_binary, 2, 1, 255, pixels);

    encode_netpbm(input.path(), encoded.path(), 0, 0, 0);
    decode_to_pnm(encoded.path(), decoded.path());

    EXPECT_TRUE(compare_netpbm(input.path(), decoded.path()));
}

TEST(decode_test, decode_16_bit_pgm_round_trip)
{
    const temporary_file input{".pgm"};
    const temporary_file encoded{".jls"};
    const temporary_file decoded{".pnm"};
    constexpr std::array pixels{std::uint16_t{0}, std::uint16_t{1}, std::uint16_t{2}, std::uint16_t{3},
                                std::uint16_t{4}, std::uint16_t{5}, std::uint16_t{6}, std::uint16_t{1023}};
    write_pnm(input.path(), netpbm_format::portable_graymap_binary, 4, 2, 1023, pixels);

    encode_netpbm(input.path(), encoded.path(), 0, 0, 0);
    decode_to_pnm(encoded.path(), decoded.path());

    EXPECT_TRUE(compare_netpbm(input.path(), decoded.path()));
}

TEST(decode_test, decode_2_component_count_throws)
{
    const temporary_file input{".pam"};
    const temporary_file encoded{".jls"};
    const temporary_file decoded{".pnm"};
    constexpr string_view pam_data{"P7\nWIDTH 1\nHEIGHT 1\nDEPTH 2\nMAXVAL 255\nTUPLTYPE GRAYSCALE_ALPHA\nENDHDR\n\x01\x02"};
    write_string_to_file(input.path(), pam_data);

    encode_netpbm(input.path(), encoded.path(), default_interleave_mode, 0, 0);

    EXPECT_THROW(decode_to_pnm(encoded.path(), decoded.path()), std::runtime_error);
}

}

} // namespace charls::cli::test
