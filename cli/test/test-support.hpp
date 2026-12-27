// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstddef>
#include <filesystem>
#include <string_view>

// C++20 provides std::endian, use for now compiler macros.
#ifdef _MSC_VER
#define TEST_SUPPORT_LITTLE_ENDIAN_ARCHITECTURE // MSVC++ compiler supports only little endian platforms.
#elif __GNUC__
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define TEST_SUPPORT_LITTLE_ENDIAN_ARCHITECTURE
#endif
#else
#error "Unknown compiler"
#endif

namespace charls::cli::test {

class temporary_file
{
public:
    explicit temporary_file(std::string_view suffix);
    ~temporary_file();

    temporary_file(const temporary_file&) = delete;
    temporary_file& operator=(const temporary_file&) = delete;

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
                     int max_value,
                     const void* pixels, size_t pixel_byte_count);

template<typename Container>
void write_pnm(const std::filesystem::path& filename, const netpbm_format format, const size_t width, const size_t height,
               const int max_value, const Container& pixels)
{
    write_pnm_bytes(filename, format, width, height, max_value, pixels.data(), pixels.size() * sizeof(typename Container::value_type));
}

} // namespace charls::cli::test
