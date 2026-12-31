// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace charls::support {

// Purpose: This class can read an image stored in the Portable Arbitrary Map Format (PAM).
// Remark: Minimal checking is done on the input file: it is assumed that the file is well-formed.
class portable_arbitrary_map final
{
public:
    /// <exception cref="ifstream::failure">Thrown when the input file cannot be read.</exception>
    explicit portable_arbitrary_map(const std::filesystem::path& filename)
    {
        std::ifstream file;
        file.exceptions(std::ios::eofbit | std::ios::failbit | std::ios::badbit);
        file.open(filename, std::ios_base::in | std::ios_base::binary);

        std::string magic;
        file >> magic;
        if (magic != "P7")
            throw std::runtime_error("Not a PAM file (expected P7)");

        parse_header(file);

        bits_per_sample_ = log_2(max_value_ + 1);

        const int bytes_per_sample{(bits_per_sample_ + 7) / 8};
        image_data_.resize(static_cast<size_t>(width_) * height_ * bytes_per_sample * component_count_);
        file.read(reinterpret_cast<char*>(image_data_.data()), static_cast<std::streamsize>(image_data_.size()));
    }

    [[nodiscard]]
    uint32_t width() const noexcept
    {
        return width_;
    }

    [[nodiscard]]
    uint32_t height() const noexcept
    {
        return height_;
    }

    [[nodiscard]]
    int32_t component_count() const noexcept
    {
        return component_count_;
    }

    [[nodiscard]]
    int32_t bits_per_sample() const noexcept
    {
        return bits_per_sample_;
    }

    [[nodiscard]]
    uint16_t max_value() const noexcept
    {
        return max_value_;
    }

    [[nodiscard]]
    std::vector<std::byte>& image_data() noexcept
    {
        return image_data_;
    }

private:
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

    void parse_header(std::istream& file)
    {
        std::optional<uint32_t> width;
        std::optional<uint32_t> height;
        std::optional<int32_t> depth;
        std::optional<uint16_t> max_value;

        std::string token;
        while (file >> token && token != "ENDHDR")
        {
            if (token == "WIDTH")
                try_read_once(file, width);
            else if (token == "HEIGHT")
                try_read_once(file, height);
            else if (token == "DEPTH")
                try_read_once(file, depth);
            else if (token == "MAXVAL")
                try_read_once(file, max_value);
            else
            {
                // Skip unknown tokens and their values (rest of the line).
                std::string ignored_line;
                std::getline(file, ignored_line);
            }
        }
        file.ignore();

        width_ = width.value_or(0);
        height_ = height.value_or(0);
        component_count_ = depth.value_or(0);
        max_value_ = max_value.value_or(0);
    }

    template<typename T>
    static bool try_read_once(std::istream& file, std::optional<T>& target)
    {
        if (target.has_value())
            throw std::runtime_error("Duplicate entry");

        T value;
        if (!(file >> value))
            throw std::runtime_error("Failed to read value");

        target = std::move(value);
        return true;
    }

    uint32_t width_{};
    uint32_t height_{};
    int32_t component_count_{};
    uint16_t max_value_{};
    int32_t bits_per_sample_{};
    std::vector<std::byte> image_data_;
};

} // namespace charls::support
