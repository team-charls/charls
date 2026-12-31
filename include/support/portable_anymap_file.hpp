// SPDX-FileCopyrightText: © 2017 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <sstream>
#include <string>
#include <vector>

#include "endian.hpp"

namespace charls::support {

// Purpose: this class can read an image stored in the Portable Anymap Format (PNM).
//          The 2 binary formats P5 and P6 are supported:
//          Portable GrayMap: P5 = binary, extension = .pgm, 0-2^16 (gray scale)
//          Portable PixMap: P6 = binary, extension.ppm, range 0-2^16 (RGB)
class portable_anymap_file final
{
public:
    /// <exception cref="ifstream::failure">Thrown when the input file cannot be read.</exception>
    explicit portable_anymap_file(const std::filesystem::path& filename)
    {
        std::ifstream pnm_file;
        pnm_file.exceptions(std::ios::eofbit | std::ios::failbit | std::ios::badbit);
        pnm_file.open(filename, std::ios_base::in | std::ios_base::binary);

        const std::vector header_info{read_header(pnm_file)};
        if (header_info.size() != 4)
            throw std::runtime_error("Incorrect PNM header");

        if (!(header_info[0] == 5 || header_info[0] == 6))
            throw std::runtime_error("Not a P5 or P6 file");

        component_count_ = header_info[0] == 6 ? 3 : 1;
        width_ = header_info[1];
        height_ = header_info[2];
        max_value_ = static_cast<uint16_t>(header_info[3]);
        bits_per_sample_ = log_2(max_value_ + 1);

        const int bytes_per_sample{(bits_per_sample_ + 7) / 8};
        input_buffer_.resize(static_cast<size_t>(width_) * height_ * bytes_per_sample * component_count_);
        pnm_file.read(reinterpret_cast<char*>(input_buffer_.data()), static_cast<std::streamsize>(input_buffer_.size()));

        convert_to_little_endian_if_needed();
    }

    [[nodiscard]]
    int width() const noexcept
    {
        return width_;
    }

    [[nodiscard]]
    int height() const noexcept
    {
        return height_;
    }

    [[nodiscard]]
    int component_count() const noexcept
    {
        return component_count_;
    }

    [[nodiscard]]
    int bits_per_sample() const noexcept
    {
        return bits_per_sample_;
    }

    [[nodiscard]]
    int max_value() const noexcept
    {
        return (1 << bits_per_sample_) - 1;
    }

    std::vector<std::byte>& image_data() noexcept
    {
        return input_buffer_;
    }

    [[nodiscard]]
    const std::vector<std::byte>& image_data() const noexcept
    {
        return input_buffer_;
    }

private:
    static std::vector<int> read_header(std::istream& pnm_file)
    {
        std::vector<int> result;

        // All portable anymap format (PNM) start with the character P.
        if (const auto first{static_cast<char>(pnm_file.get())}; first != 'P')
            throw std::istream::failure("Missing P");

        while (result.size() < 4)
        {
            std::string bytes;
            std::getline(pnm_file, bytes);
            std::stringstream line(bytes);

            while (result.size() < 4)
            {
                int value{-1};
                line >> value;
                if (value <= 0)
                    break;

                result.push_back(value);
            }
        }
        return result;
    }

    [[nodiscard]]
    static constexpr int32_t log_2(const int32_t n) noexcept
    {
        int32_t x{};
        while (n > (1 << x))
        {
            ++x;
        }
        return x;
    }

    void convert_to_little_endian_if_needed() noexcept
    {
        const uint32_t max_value{(1U << bits_per_sample_) - 1};
        swap_endian_format_for_16_bit(max_value, input_buffer_);
    }

    int component_count_;
    int width_;
    int height_;
    uint16_t max_value_;
    int bits_per_sample_;
    std::vector<std::byte> input_buffer_;
};

} // namespace charls::support
