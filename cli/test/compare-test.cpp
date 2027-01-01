// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "cli/src/compare.hpp"

#include "test-support.hpp"

namespace charls::cli::test {

using std::array;

TEST(compare_test, different_component_count)
{
    const temporary_file first{"-first.ppm"};
    constexpr array pixels1{std::byte{1}, std::byte{2}};
    write_pnm(first.path(), netpbm_format::portable_graymap_binary, 2, 1, 255, pixels1);

    const temporary_file second{"-second.ppm"};
    constexpr array pixels2{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}, std::byte{6}};
    write_pnm(second.path(), netpbm_format::portable_pixmap_binary, 2, 1, 255, pixels2);

    EXPECT_FALSE(compare_netpbm(first.path(), second.path()));
}

TEST(compare_test, different_height)
{
    const temporary_file first{"-first.ppm"};
    constexpr array pixels1{std::byte{1}, std::byte{2}};
    write_pnm(first.path(), netpbm_format::portable_graymap_binary, 2, 1, 255, pixels1);

    const temporary_file second{"-second.ppm"};
    constexpr array pixels2{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}};
    write_pnm(second.path(), netpbm_format::portable_graymap_binary, 2, 2, 255, pixels2);

    EXPECT_FALSE(compare_netpbm(first.path(), second.path()));
}

TEST(compare_test, different_max_value)
{
    const temporary_file first{"-first.ppm"};
    constexpr array pixels1{std::byte{1}, std::byte{2}};
    write_pnm(first.path(), netpbm_format::portable_graymap_binary, 2, 1, 254, pixels1);

    const temporary_file second{"-second.ppm"};
    constexpr array pixels2{std::byte{1}, std::byte{2}};
    write_pnm(second.path(), netpbm_format::portable_graymap_binary, 2, 1, 255, pixels2);

    EXPECT_FALSE(compare_netpbm(first.path(), second.path()));
}

TEST(compare_test, equal_rgb_images)
{
    const temporary_file first{"-first.ppm"};
    const temporary_file second{"-second.ppm"};
    constexpr array pixels{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}, std::byte{6}};
    write_pnm(first.path(), netpbm_format::portable_pixmap_binary, 2, 1, 255, pixels);
    write_pnm(second.path(), netpbm_format::portable_pixmap_binary, 2, 1, 255, pixels);

    EXPECT_TRUE(compare_netpbm(first.path(), second.path()));
}

TEST(compare_test, detects_difference_in_rgb_pixels)
{
    const temporary_file first{"-first.ppm"};
    const temporary_file second{"-second.ppm"};
    constexpr array first_pixels{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}, std::byte{6}};
    constexpr array second_pixels{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}, std::byte{7}};
    write_pnm(first.path(), netpbm_format::portable_pixmap_binary, 2, 1, 255, first_pixels);
    write_pnm(second.path(), netpbm_format::portable_pixmap_binary, 2, 1, 255, second_pixels);

    EXPECT_FALSE(compare_netpbm(first.path(), second.path()));
}

TEST(compare_test, detects_difference_in_16_bit_pixels)
{
    const temporary_file first{"-first.pgm"};
    const temporary_file second{"-second.pgm"};
    constexpr array first_pixels{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}};
    constexpr array second_pixels{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{5}};
    write_pnm(first.path(), netpbm_format::portable_graymap_binary, 2, 1, 1023, first_pixels);
    write_pnm(second.path(), netpbm_format::portable_graymap_binary, 2, 1, 1023, second_pixels);

    EXPECT_FALSE(compare_netpbm(first.path(), second.path()));
}

TEST(compare_test, detects_different_image_metadata)
{
    const temporary_file first{"-first.pgm"};
    const temporary_file second{"-second.pgm"};
    constexpr array pixels{std::byte{1}, std::byte{2}};
    write_pnm(first.path(), netpbm_format::portable_graymap_binary, 2, 1, 255, pixels);
    write_pnm(second.path(), netpbm_format::portable_graymap_binary, 1, 2, 255, pixels);

    EXPECT_FALSE(compare_netpbm(first.path(), second.path()));
}

} // namespace charls::cli::test
