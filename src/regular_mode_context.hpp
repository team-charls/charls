// SPDX-FileCopyrightText: © 2022 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include "jpegls_algorithm.hpp"
#include "assert.hpp"
#include "utility.hpp"

#include <cstdint>

namespace charls {

/// <summary>
/// JPEG-LS uses arrays of variables: A[0..366], B[0..364], C[0..364] and N[0..366]
/// to maintain the statistic information for the context modeling.
/// As the operations on these variables use the same index it is more efficient to combine A,B,C and N.
/// </summary>
class regular_mode_context final
{
public:
    regular_mode_context() = default;

    explicit regular_mode_context(const int32_t range) noexcept : a_{initialization_value_for_a(range)}
    {
    }

    /// <summary>counter with prediction correction value</summary>
    [[nodiscard]]
    int32_t c() const noexcept
    {
        return c_;
    }

    [[nodiscard]]
    FORCE_INLINE int32_t get_error_correction(const int32_t k) const noexcept
    {
        if (k != 0)
            return 0;

        return bit_wise_sign(2 * b_ + n_ - 1);
    }

    /// <summary>Code segment A.12 – Variables update. ISO 14495-1, page 22</summary>
    FORCE_INLINE void update_variables_and_bias(const int32_t error_value, const int32_t near_lossless,
                                                const int32_t reset_value)
    {
        // Parameter ranges.
        ASSERT(in_range(minimum_theoretical_error_value, maximum_theoretical_error_value, error_value));
        ASSERT(in_range(minimum_near_lossless, maximum_theoretical_near_lossless, near_lossless));
        ASSERT(in_range(minimum_reset_value, maximum_theoretical_reset_value, reset_value));

        // State left by the constructor or the previous call.
        ASSERT(n_ >= 1 && n_ <= reset_value);
        ASSERT(b_ > -n_ && b_ <= 0);

        // The additions below cannot overflow.
        ASSERT(a_ >= 0 && a_ <= std::numeric_limits<int32_t>::max() - std::abs(error_value));

        a_ += std::abs(error_value);
        b_ += error_value * (2 * near_lossless + 1);

        if (UNLIKELY(n_ == reset_value))
        {
            a_ >>= 1;
            b_ >>= 1;
            n_ >>= 1;
        }

        ++n_;
        ASSERT(n_ != 0);

        // This part is from: Code segment A.13 – Update of bias-related variables B[Q] and C[Q]
        constexpr int32_t max_c{127};  // MAX_C: maximum allowed value of C[0..364]. ISO 14495-1, section 3.3
        constexpr int32_t min_c{-128}; // MIN_C: Minimum allowed value of C[0..364]. ISO 14495-1, section 3.3
        if (UNLIKELY(b_ + n_ <= 0))
        {
            b_ += n_;
            if (UNLIKELY(b_ <= -n_))
            {
                b_ = -n_ + 1;
            }
            if (c_ > min_c)
            {
                --c_;
            }
        }
        else if (UNLIKELY(b_ > 0))
        {
            b_ -= n_;
            if (UNLIKELY(b_ > 0))
            {
                b_ = 0;
            }
            if (c_ < max_c)
            {
                ++c_;
            }
        }
    }

    /// <summary>
    /// Computes the Golomb coding parameter using the algorithm as defined in ISO 14495-1, code segment A.10
    /// </summary>
    [[nodiscard]]
    FORCE_INLINE int32_t compute_golomb_coding_parameter() const
    {
        int32_t k{};
        for (; n_ << k < a_ && k < max_k_value; ++k)
        {
            // Purpose of this loop is to calculate 'k', by design no content.
        }

        if (UNLIKELY(k == max_k_value))
            impl::throw_jpegls_error(jpegls_errc::invalid_data);

        return k;
    }

    /// <summary>
    /// O(1) variant of compute_golomb_coding_parameter using countl_zero.
    /// Intended for the encoder where k is not on the critical latency path.
    /// The decoder should use the loop-based version: branch prediction can speculate
    /// on k (which changes slowly between adjacent pixels), overlapping the Golomb
    /// parameter computation with subsequent bit-stream reads.
    /// </summary>
    [[nodiscard]]
    FORCE_INLINE int32_t compute_golomb_coding_parameter_for_encoder() const
    {
        // k = ceil(log2(a/n)), approximated via the difference of leading zero counts.
        // max(0, ...) prevents negative k when n > a.
        int32_t k{std::max(0, countl_zero(static_cast<uint32_t>(n_)) - countl_zero(static_cast<uint32_t>(a_)))};

        // Correction: the CLZ difference can underestimate by 1 when a and n are
        // not exact powers of two. A single comparison fixes this.
        if (n_ << k < a_)
            ++k;

        if (UNLIKELY(k >= max_k_value))
            impl::throw_jpegls_error(jpegls_errc::invalid_data);

        return k;
    }

private:
    // Initialize with the default values as defined in ISO 14495-1, A.8, step 1.d.
    int32_t a_{};
    int32_t b_{};
    int32_t c_{};
    int32_t n_{1};
};

} // namespace charls
