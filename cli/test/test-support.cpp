// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "test-support.hpp"

#include "cli/src/utility.hpp"

#include <algorithm>
#include <string_view>
#include <vector>

namespace charls::cli::test {

using std::string;

namespace {

std::filesystem::path temporary_path(const std::string_view suffix)
{
    const auto* const test_info{testing::UnitTest::GetInstance()->current_test_info()};
    string filename{"charls-cli-"};
    filename += test_info->test_suite_name();
    filename += '-';
    filename += test_info->name();
    filename += suffix;
    return std::filesystem::temp_directory_path() / filename;
}

} // namespace


temporary_file::temporary_file(const std::string_view suffix) : path_{temporary_path(suffix)}
{
    std::filesystem::remove(path_);
}

temporary_file::~temporary_file()
{
    std::error_code error;
    std::filesystem::remove(path_, error);
}

const std::filesystem::path& temporary_file::path() const noexcept
{
    return path_;
}

void write_pnm_bytes(const std::filesystem::path& filename, const int magic_number, const size_t width,
                     const size_t height, const int max_value, const std::byte* const pixels,
                     const size_t pixel_byte_count)
{
    const string header{"P" + std::to_string(magic_number) + "\n" + std::to_string(width) + " " +
                             std::to_string(height) + "\n" + std::to_string(max_value) + "\n"};
    std::vector<std::byte> data(header.size() + pixel_byte_count);
    std::transform(header.begin(), header.end(), data.begin(),
                   [](const char value) { return static_cast<std::byte>(value); });
    std::copy_n(pixels, pixel_byte_count, data.begin() + static_cast<std::ptrdiff_t>(header.size()));
    write_file(filename, data.data(), data.size());
}

} // namespace charls::cli::test
