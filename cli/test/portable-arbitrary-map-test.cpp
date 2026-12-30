// SPDX-FileCopyrightText: © 2019 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include <support/portable_arbitrary_map.hpp>

#include "test-support.hpp"
#include "cli/src/utility.hpp"
#include "support/endian.hpp"

namespace charls::cli::test {

using std::array;
using std::byte;
using std::uint16_t;
using std::vector;
using namespace support;

TEST(portable_arbitrary_map_test, read_1_1_1)
{
    const temporary_file input{".pam"};
    constexpr array pixels{uint16_t{0}, uint16_t{1}, uint16_t{2}, uint16_t{3},
                           uint16_t{4}, uint16_t{5}, uint16_t{6}, uint16_t{1023}};

    constexpr auto* const header{"P7\nWIDTH 1\nHEIGHT 1\nDEPTH 1\nMAXVAL 1\nTUPLTYPE GRAYSCALE\nENDHDR\n"};
    const vector header_bytes(reinterpret_cast<const byte*>(header), reinterpret_cast<const byte*>(header) + strlen(header));
    vector pam_data{header_bytes};

    pam_data.insert(pam_data.end(), reinterpret_cast<const byte*>(pixels.data()),
                    reinterpret_cast<const byte*>(pixels.data()) + sizeof(pixels));

    swap_endian_format_for_16_bit(1023, pam_data.begin() + static_cast<std::ptrdiff_t>(strlen(header)), pam_data.end());
    write_file(input.path(), pam_data.data(), pam_data.size());

    portable_arbitrary_map pam_file(input.path());

    EXPECT_EQ(pam_file.width(), 1);
    EXPECT_EQ(pam_file.height(), 1);
    EXPECT_EQ(pam_file.component_count(), 1);
    EXPECT_EQ(pam_file.bits_per_sample(), 1);
}

TEST(portable_arbitrary_map_test, read_file_with_width_twice_throws)
{
    const temporary_file input{".pam"};
    constexpr array pixels{uint16_t{0}, uint16_t{1}, uint16_t{2}, uint16_t{3},
                           uint16_t{4}, uint16_t{5}, uint16_t{6}, uint16_t{1023}};

    constexpr auto* const header{"P7\nWIDTH 1\nHEIGHT 1\nDEPTH 1\nMAXVAL 1\nTUPLTYPE GRAYSCALE\nWIDTH 1\nENDHDR\n"};
    const vector header_bytes(reinterpret_cast<const byte*>(header), reinterpret_cast<const byte*>(header) + strlen(header));
    vector pam_data{header_bytes};

    pam_data.insert(pam_data.end(), reinterpret_cast<const byte*>(pixels.data()),
                    reinterpret_cast<const byte*>(pixels.data()) + sizeof(pixels));

    swap_endian_format_for_16_bit(1023, pam_data.begin() + static_cast<std::ptrdiff_t>(strlen(header)), pam_data.end());
    write_file(input.path(), pam_data.data(), pam_data.size());

    EXPECT_THROW(portable_arbitrary_map{input.path()}, std::runtime_error);
}

} // namespace charls::cli::test
