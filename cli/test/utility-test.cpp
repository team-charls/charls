// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "cli/src/utility.hpp"

#include "test-support.hpp"

#include <fstream>

namespace charls::cli::test {

using std::vector;
using std::istringstream;
using std::byte;

TEST(utility_test, read_and_write_file)
{
    const temporary_file file{".bin"};
    constexpr std::array data{byte{1}, byte{2}, byte{255}};
    write_file(file.path(), data.data(), data.size());

    EXPECT_EQ(read_file(file.path()), vector(data.begin(), data.end()));
}

} // namespace charls::cli::test
