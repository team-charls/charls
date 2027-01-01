// SPDX-FileCopyrightText: © 2017 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <iterator>

namespace charls::support {

// C++20 provides std::endian: provide for C++17 our own version.
enum class endian
{
#ifdef _MSC_VER
    little = 0,
    big = 1,
    native = little
#elif __GNUC__
    little = __ORDER_LITTLE_ENDIAN__,
    big = __ORDER_BIG_ENDIAN__,
    native = __BYTE_ORDER__
#else
#error "Unknown compiler"
#endif
};


/// <summary>
/// PNM format uses the most significant byte first format (big endian).
/// On little endian architectures, the bytes of 16-bit samples must be swapped before writing or after reading.
/// </summary>
template<typename ForwardIteratorBegin, typename ForwardIteratorEnd>
void swap_endian_format_for_16_bit([[maybe_unused]] const std::uint32_t max_sample_value,
                                   [[maybe_unused]] const ForwardIteratorBegin begin,
                                   [[maybe_unused]] const ForwardIteratorEnd end) noexcept
{
    if constexpr (endian::native == endian::little)
    {
        if (max_sample_value > 255U)
        {
            for (auto i{begin}; i != end; i += 2)
            {
                std::iter_swap(i, i + 1);
            }
        }
    }
}

template<typename Container>
void swap_endian_format_for_16_bit(const std::uint32_t max_sample_value, Container& buffer) noexcept
{
    swap_endian_format_for_16_bit(max_sample_value, std::begin(buffer), std::end(buffer));
}

} // namespace charls::support
