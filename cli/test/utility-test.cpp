// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "test-support.hpp"

#include "cli/src/utility.hpp"

#include <fstream>

namespace charls::cli::test {

TEST(utility_test, read_pnm_header)
{
    std::istringstream input{"P6\n# comment\n2 3\n255\n"};

    EXPECT_EQ(read_pnm_header(input), (std::vector<int>{6, 2, 3, 255}));
}

TEST(utility_test, malformed_pnm_header_stops_at_end_of_file)
{
    std::istringstream input{"P5\n"};

    EXPECT_LT(read_pnm_header(input).size(), 4);
}

TEST(utility_test, read_and_write_file)
{
    const temporary_file file{".bin"};
    const std::array data{std::byte{1}, std::byte{2}, std::byte{255}};
    write_file(file.path(), data.data(), data.size());

    EXPECT_EQ(read_file(file.path()), std::vector<std::byte>(data.begin(), data.end()));
}

TEST(utility_test, swap_empty_and_single_byte_buffers)
{
    std::vector<std::byte> empty;
    std::vector<std::byte> single{std::byte{1}};

    fix_endian(&empty, true);
    fix_endian(&single, false);

    EXPECT_TRUE(empty.empty());
    EXPECT_EQ(single, std::vector<std::byte>{std::byte{1}});
}

} // namespace charls::cli::test
