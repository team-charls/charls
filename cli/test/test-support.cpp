// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "test-support.hpp"

#include <cli/src/utility.hpp>
#include <support/endian.hpp>

#include <algorithm>
#include <string_view>
#include <vector>

namespace charls::cli::test {

using std::byte;
using std::ios;
using std::ofstream;
using std::string;
using std::string_view;
namespace fs = std::filesystem;
using namespace support;

namespace {

[[nodiscard]]
fs::path temporary_path(const string_view suffix)
{
    const auto* const test_info{testing::UnitTest::GetInstance()->current_test_info()};
    string filename{"charls-cli-"};
    filename += test_info->test_suite_name();
    filename += '-';
    filename += test_info->name();
    filename += suffix;
    return fs::temp_directory_path() / filename;
}

} // namespace


temporary_file::temporary_file(const string_view suffix) : path_{temporary_path(suffix)}
{
    fs::remove(path_);
}

temporary_file::~temporary_file()
{
    std::error_code error;
    fs::remove(path_, error);
}

const fs::path& temporary_file::path() const noexcept
{
    return path_;
}

void write_pnm_bytes(const fs::path& filename, const netpbm_format format, const size_t width, const size_t height,
                     const uint32_t max_value, const void* const pixels_raw, const size_t pixel_byte_count)
{
    const auto* pixels{static_cast<const byte*>(pixels_raw)};

    const string header{"P" + std::to_string(static_cast<uint8_t>(format)) + "\n" + std::to_string(width) + " " +
                        std::to_string(height) + "\n" + std::to_string(max_value) + "\n"};
    std::vector<byte> data(header.size() + pixel_byte_count);
    memcpy(data.data(), header.data(), header.size());
    std::copy_n(pixels, pixel_byte_count, data.begin() + static_cast<std::ptrdiff_t>(header.size()));

    swap_endian_format_for_16_bit(max_value, data.begin() + static_cast<std::ptrdiff_t>(header.size()), data.end());
    write_file(filename, data.data(), data.size());
}

void write_string_to_file(const fs::path& filename, const string_view text)
{
    ofstream output;
    output.exceptions(ios::eofbit | ios::failbit | ios::badbit);
    output.open(filename, ios::out | ios::binary);
    output.write(text.data(), static_cast<std::streamsize>(text.size()));
    output.close(); // close explicitly to get exception on failure.
}


} // namespace charls::cli::test
