// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>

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

void write_pnm_bytes(const std::filesystem::path& filename, int magic_number, size_t width, size_t height, int max_value,
                     const std::byte* pixels, size_t pixel_byte_count);

template<typename Container>
void write_pnm(const std::filesystem::path& filename, const int magic_number, const size_t width, const size_t height,
               const int max_value, const Container& pixels)
{
    write_pnm_bytes(filename, magic_number, width, height, max_value, pixels.data(), pixels.size());
}

} // namespace charls::cli::test
