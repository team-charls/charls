// SPDX-FileCopyrightText: © 2017 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

// C++20 provides std::endian, use for now compiler macros.
#ifdef _MSC_VER
#define CHARLS_SUPPORT_LITTLE_ENDIAN_ARCHITECTURE // MSVC++ compiler supports only little endian platforms.
#elif __GNUC__
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define CHARLS_SUPPORT_LITTLE_ENDIAN_ARCHITECTURE
#endif
#else
#error "Unknown compiler"
#endif


/// <summary>
/// PNM format uses the most significant byte first format (big endian).
/// On little endian architectures, the bytes of 16-bit samples must be swapped before writing or after reading.
/// </summary>
template<typename ForwardIteratorBegin, typename ForwardIteratorEnd>
void swap_endian_format_for_16_bit([[maybe_unused]] const std::uint32_t max_sample_value,
                                   [[maybe_unused]] const ForwardIteratorBegin begin,
                                   [[maybe_unused]] const ForwardIteratorEnd end)
{
#ifdef CHARLS_SUPPORT_LITTLE_ENDIAN_ARCHITECTURE

    if (max_sample_value > 255U)
    {
        for (auto i{begin}; i != end; i += 2)
        {
            std::iter_swap(i, i + 1);
        }
    }
#endif
}
