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
using std::string_view;
using std::byte;

namespace {

[[nodiscard]]
std::filesystem::path temporary_path(const string_view suffix)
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


temporary_file::temporary_file(const string_view suffix) : path_{temporary_path(suffix)}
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

void write_pnm_bytes(const std::filesystem::path& filename, const netpbm_format format, const size_t width,
                     const size_t height,
                     const int max_value, const void* const pixels_raw, const size_t pixel_byte_count)
{
    const auto* pixels{static_cast<const byte*>(pixels_raw)};

    const string header{"P" + std::to_string(static_cast<uint8_t>(format)) + "\n" + std::to_string(width) + " " + std::to_string(height) +
                        "\n" + std::to_string(max_value) + "\n"};
    std::vector<byte> data(header.size() + pixel_byte_count);
    memcpy(data.data(), header.data(), header.size());
    std::copy_n(pixels, pixel_byte_count, data.begin() + static_cast<std::ptrdiff_t>(header.size()));

#ifdef TEST_SUPPORT_LITTLE_ENDIAN_ARCHITECTURE
    // PNM requires 16-bit samples to be stored in big-endian order.
    if (max_value > 255)
    {
        assert(pixel_byte_count % 2 == 0);
        for (size_t i{header.size()}; i + 1 < data.size(); i += 2)
        {
            std::swap(data[i], data[i + 1]);
        }
    }
#endif

    write_file(filename, data.data(), data.size());
}

} // namespace charls::cli::test
