// SPDX-FileCopyrightText: © 2019 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "test-support.hpp"

#include <charls/jpegls_decoder.hpp>
#include "cli/src/compare.hpp"
#include "cli/src/decode.hpp"
#include "cli/src/encode.hpp"
#include "cli/src/utility.hpp"

namespace charls::cli::test {

TEST(encode_test, encode_pgm)
{
    const temporary_file input{".pgm"};
    const temporary_file output{".jls"};
    constexpr std::array pixels{std::byte{10}, std::byte{20}, std::byte{30}, std::byte{40}};
    write_pnm(input.path(), 5, 2, 2, 255, pixels);

    encode_netpbm(input.path(), output.path(), 0, 0, 0);

    const jpegls_decoder decoder{read_file(output.path()), true};
    const auto actual_frame_info{decoder.frame_info()};
    EXPECT_EQ(actual_frame_info.width, 2);
    EXPECT_EQ(actual_frame_info.height, 2);
    EXPECT_EQ(actual_frame_info.bits_per_sample, 8);
    EXPECT_EQ(actual_frame_info.component_count, 1);
    EXPECT_EQ(decoder.get_interleave_mode(), interleave_mode::none);
    EXPECT_EQ(decoder.get_near_lossless(), 0);
    EXPECT_EQ(decoder.color_transformation(), color_transformation::none);

    std::vector<std::byte> decoded(decoder.get_destination_size());
    jpegls_decoder{read_file(output.path()), true}.decode(decoded);
    EXPECT_EQ(decoded, std::vector<std::byte>(pixels.begin(), pixels.end()));
}

TEST(encode_test, encode_ppm_without_interleaving)
{
    const temporary_file input{".ppm"};
    const temporary_file output{".jls"};
    const std::array pixels{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}, std::byte{6}};
    write_pnm(input.path(), 6, 2, 1, 255, pixels);

    encode_netpbm(input.path(), output.path(), 0, 0, 0);

    const auto encoded{read_file(output.path())};
    const jpegls_decoder decoder{encoded, true};
    const auto actual_frame_info{decoder.frame_info()};
    EXPECT_EQ(actual_frame_info.width, 2);
    EXPECT_EQ(actual_frame_info.height, 1);
    EXPECT_EQ(actual_frame_info.bits_per_sample, 8);
    EXPECT_EQ(actual_frame_info.component_count, 3);
    EXPECT_EQ(decoder.get_interleave_mode(), interleave_mode::none);
    EXPECT_EQ(decoder.get_near_lossless(), 0);

    std::vector<std::byte> decoded(decoder.get_destination_size());
    jpegls_decoder{encoded, true}.decode(decoded);
    EXPECT_EQ(decoded, (std::vector<std::byte>{std::byte{1}, std::byte{4}, std::byte{2}, std::byte{5}, std::byte{3},
                                               std::byte{6}}));
}

TEST(encode_test, encode_16_bit_pgm)
{
    const temporary_file input{".pgm"};
    const temporary_file output{".jls"};
    const std::array pixels{std::byte{0}, std::byte{1}, std::byte{1}, std::byte{2}, std::byte{2}, std::byte{3}};
    write_pnm(input.path(), 5, 3, 1, 1023, pixels);

    encode_netpbm(input.path(), output.path(), default_interleave_mode, 0, 0);

    const jpegls_decoder decoder{read_file(output.path()), true};
    const auto actual_frame_info{decoder.frame_info()};
    EXPECT_EQ(actual_frame_info.width, 3);
    EXPECT_EQ(actual_frame_info.height, 1);
    EXPECT_EQ(actual_frame_info.bits_per_sample, 10);
    EXPECT_EQ(actual_frame_info.component_count, 1);
}

TEST(encode_test, encode_16_bit_pam)
{
    const temporary_file input{".pam"};
    const temporary_file encoded{".jls"};
    const temporary_file decoded{".pnm"};
    const std::array pixels{std::byte{0}, std::byte{1}, std::byte{1}, std::byte{2}, std::byte{2}, std::byte{3},
                            std::byte{3}, std::byte{4}};
    constexpr auto* const header{"P7\nWIDTH 2\nHEIGHT 2\nDEPTH 1\nMAXVAL 1023\nTUPLTYPE GRAYSCALE\nENDHDR\n"};
    const std::vector<std::byte> header_bytes(
        reinterpret_cast<const std::byte*>(header), reinterpret_cast<const std::byte*>(header) + std::strlen(header));
    std::vector<std::byte> pam_data{header_bytes};
    pam_data.insert(pam_data.end(), pixels.begin(), pixels.end());
    write_file(input.path(), pam_data.data(), pam_data.size());

    encode_netpbm(input.path(), encoded.path(), default_interleave_mode, 0, 0);
    decode_to_pnm(encoded.path(), decoded.path());

    const std::array pgm_pixels{pixels};
    const temporary_file expected{".pgm"};
    write_pnm(expected.path(), 5, 2, 2, 1023, pgm_pixels);
    EXPECT_TRUE(compare_netpbm(expected.path(), decoded.path()));
}

TEST(encode_test, reject_non_binary_pnm)
{
    const temporary_file input{".pgm"};
    const temporary_file output{".jls"};
    const std::array pixels{std::byte{10}};
    write_pnm(input.path(), 2, 1, 1, 255, pixels);

    EXPECT_THROW(encode_netpbm(input.path(), output.path(), 0, 0, 0), std::runtime_error);
}

TEST(encode_test, reject_incomplete_pnm_header)
{
    const temporary_file input{".pgm"};
    const temporary_file output{".jls"};
    const std::array data{static_cast<char>('P'), static_cast<char>('5'), static_cast<char>('\n')};
    write_file(input.path(), data.data(), data.size());

    EXPECT_THROW(encode_netpbm(input.path(), output.path(), 0, 0, 0), std::runtime_error);
}

} // namespace charls::cli::test
