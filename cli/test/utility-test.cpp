// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "test-support.hpp"

#include "cli/src/utility.hpp"

#include <fstream>

namespace charls::cli::test {

using std::vector;
using std::istringstream;
using std::byte;

TEST(utility_test, read_pnm_header)
{
    istringstream input{"P6\n# comment\n2 3\n255\n"};

    EXPECT_EQ(read_pnm_header(input), (vector{6, 2, 3, 255}));
}

TEST(utility_test, malformed_pnm_header_stops_at_end_of_file)
{
    istringstream input{"P5\n"};

    EXPECT_LT(read_pnm_header(input).size(), 4);
}

TEST(utility_test, read_and_write_file)
{
    const temporary_file file{".bin"};
    constexpr std::array data{byte{1}, byte{2}, byte{255}};
    write_file(file.path(), data.data(), data.size());

    EXPECT_EQ(read_file(file.path()), vector(data.begin(), data.end()));
}

TEST(utility_test, swap_empty_and_single_byte_buffers)
{
    vector<byte> empty;
    vector single{byte{1}};

    fix_endian(&empty, true);
    fix_endian(&single, false);

    EXPECT_TRUE(empty.empty());
    EXPECT_EQ(single, vector{byte{1}});
}

} // namespace charls::cli::test
