// SPDX-FileCopyrightText: © 2019 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "test-support.hpp"

#include "cli/src/compare.hpp"
#include "cli/src/decode.hpp"
#include "cli/src/encode.hpp"
#include "cli/src/utility.hpp"
#include <charls/jpegls_decoder.hpp>

namespace charls::cli::test {

using std::array;
using std::byte;
using std::uint16_t;
using std::vector;

TEST(encode_test, encode_pgm)
{
    const temporary_file input{".pgm"};
    const temporary_file output{".jls"};
    constexpr array pixels{byte{10}, byte{20}, byte{30}, byte{40}};
    write_pnm(input.path(), netpbm_format::portable_graymap_binary, 2, 2, 255, pixels);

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

    vector<std::byte> decoded(decoder.get_destination_size());
    jpegls_decoder{read_file(output.path()), true}.decode(decoded);
    EXPECT_EQ(decoded, vector(pixels.begin(), pixels.end()));
}

TEST(encode_test, encode_ppm_without_interleaving)
{
    const temporary_file input{".ppm"};
    const temporary_file output{".jls"};
    constexpr array pixels{byte{1}, byte{2}, byte{3}, byte{4}, byte{5}, byte{6}};
    write_pnm(input.path(), netpbm_format::portable_pixmap_binary, 2, 1, 255, pixels);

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

    vector<byte> decoded(decoder.get_destination_size());
    jpegls_decoder{encoded, true}.decode(decoded);
    EXPECT_EQ(decoded, (vector{byte{1}, byte{4}, byte{2}, byte{5}, byte{3}, byte{6}}));
}

TEST(encode_test, encode_16_bit_pgm)
{
    const temporary_file input{".pgm"};
    const temporary_file output{".jls"};
    constexpr array pixels{byte{0}, byte{1}, byte{1}, byte{2}, byte{2}, byte{3}};
    write_pnm(input.path(), netpbm_format::portable_graymap_binary, 3, 1, 1023, pixels);

    encode_netpbm(input.path(), output.path(), default_interleave_mode, 0, 0);

    const jpegls_decoder decoder{read_file(output.path()), true};
    const auto actual_frame_info{decoder.frame_info()};
    EXPECT_EQ(actual_frame_info.width, 3);
    EXPECT_EQ(actual_frame_info.height, 1);
    EXPECT_EQ(actual_frame_info.bits_per_sample, 10);
    EXPECT_EQ(actual_frame_info.component_count, 1);
}

TEST(encode_test, encode_16_bit_grayscale_pam)
{
    const temporary_file input{".pam"};
    const temporary_file encoded{".jls"};
    const temporary_file decoded{".pnm"};
    constexpr array pixels{uint16_t{0}, uint16_t{1}, uint16_t{2}, uint16_t{3},
                           uint16_t{4}, uint16_t{5}, uint16_t{6}, uint16_t{1023}};

    constexpr auto* const header{"P7\nWIDTH 2\nHEIGHT 2\nDEPTH 1\nMAXVAL 1023\nTUPLTYPE GRAYSCALE\nENDHDR\n"};
    const vector header_bytes(reinterpret_cast<const byte*>(header),
                              reinterpret_cast<const byte*>(header) + std::strlen(header));
    vector pam_data{header_bytes};

    pam_data.insert(pam_data.end(), reinterpret_cast<const byte*>(pixels.data()),
                    reinterpret_cast<const byte*>(pixels.data()) + sizeof(pixels));

#ifdef TEST_SUPPORT_LITTLE_ENDIAN_ARCHITECTURE
    // Pam requires 16-bit samples to be stored in big-endian order.
    {
        for (size_t i{std::strlen(header)}; i + 1 < pam_data.size(); i += 2)
        {
            std::swap(pam_data[i], pam_data[i + 1]);
        }
    }
#endif

    write_file(input.path(), pam_data.data(), pam_data.size());

    encode_netpbm(input.path(), encoded.path(), default_interleave_mode, 0, 0);
    decode_to_pnm(encoded.path(), decoded.path());

    constexpr array pgm_pixels{pixels};
    const temporary_file expected{".pgm"};
    write_pnm(expected.path(), netpbm_format::portable_graymap_binary, 2, 2, 1023, pgm_pixels);
    EXPECT_TRUE(compare_netpbm(expected.path(), decoded.path()));
}

TEST(encode_test, reject_non_binary_pnm)
{
    const temporary_file input{".pgm"};
    const temporary_file output{".jls"};
    constexpr array pixels{byte{10}};
    write_pnm(input.path(), static_cast<netpbm_format>(2), 1, 1, 255, pixels);

    EXPECT_THROW(encode_netpbm(input.path(), output.path(), 0, 0, 0), std::runtime_error);
}

TEST(encode_test, reject_incomplete_pnm_header)
{
    const temporary_file input{".pgm"};
    const temporary_file output{".jls"};
    constexpr array data{'P', '5', '\n'};
    write_file(input.path(), data.data(), data.size());

    EXPECT_THROW(encode_netpbm(input.path(), output.path(), 0, 0, 0), std::runtime_error);
}

} // namespace charls::cli::test
