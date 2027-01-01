// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstddef>
#include <filesystem>
#include <string_view>

namespace charls::cli::test {

class temporary_file final
{
public:
    explicit temporary_file(std::string_view suffix);
    ~temporary_file();

    temporary_file(const temporary_file&) = delete;
    temporary_file(temporary_file&&) = delete;
    temporary_file& operator=(const temporary_file&) = delete;
    temporary_file& operator=(temporary_file&&) = delete;

    [[nodiscard]]
    const std::filesystem::path& path() const noexcept;

private:
    std::filesystem::path path_;
};

enum class netpbm_format : std::uint8_t
{
    portable_graymap_binary = 5,
    portable_pixmap_binary = 6
};

void write_pnm_bytes(const std::filesystem::path& filename, netpbm_format format, size_t width, size_t height,
                     uint32_t max_value,
                     const void* pixels, size_t pixel_byte_count);

template<typename Container>
void write_pnm(const std::filesystem::path& filename, const netpbm_format format, const size_t width, const size_t height,
               const uint32_t max_value, const Container& pixels)
{
    write_pnm_bytes(filename, format, width, height, max_value, pixels.data(), pixels.size() * sizeof(typename Container::value_type));
}

void write_string_to_file(const std::filesystem::path& filename, std::string_view text);

} // namespace charls::cli::test
