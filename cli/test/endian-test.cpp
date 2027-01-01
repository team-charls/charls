// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "support/endian.hpp"

#include "test-support.hpp"

namespace charls::cli::test {

using std::byte;
using std::istringstream;
using std::vector;

using namespace support;

TEST(endian_test, swap_empty_buffers)
{
    vector<byte> empty;

    swap_endian_format_for_16_bit(300, empty);

    EXPECT_TRUE(empty.empty());
}

TEST(endian_test, swap_byte_buffers)
{
    vector buffer{byte{1}, byte{2}};

    swap_endian_format_for_16_bit(300, buffer);

    vector<byte> expected;
    if constexpr (endian::native == endian::little)
    {
        expected = {byte{2}, byte{1}};
    }
    else
    {
        expected = {byte{1}, byte{2}};
    }

    EXPECT_EQ(buffer, expected);
}


} // namespace charls::cli::test
