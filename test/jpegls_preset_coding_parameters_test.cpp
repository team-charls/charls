// SPDX-FileCopyrightText: © 2019 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "../src/jpegls_preset_coding_parameters.hpp"

#include "charls/public_types.h"

#include "jpegls_preset_coding_parameters_test.hpp"


static bool operator==(const charls_jpegls_pc_parameters& lhs, const charls_jpegls_pc_parameters& rhs) noexcept
{
    return lhs.maximum_sample_value == rhs.maximum_sample_value && lhs.threshold1 == rhs.threshold1 &&
           lhs.threshold2 == rhs.threshold2 && lhs.threshold3 == rhs.threshold3 && lhs.reset_value == rhs.reset_value;
}


namespace charls::test {

TEST(jpegls_preset_coding_parameters_test, clamp)
{
    constexpr int32_t actual1{clamp(10, 5, 255)};
    EXPECT_EQ(10, actual1);

    constexpr int32_t actual2{clamp(255, 6, 255)};
    EXPECT_EQ(255, actual2);

    constexpr int32_t actual3{clamp(256, 7, 255)};
    EXPECT_EQ(7, actual3);

    constexpr int32_t actual4{clamp(20, 30, 255)};
    EXPECT_EQ(30, actual4);
}

TEST(jpegls_preset_coding_parameters_test, table_c3)
{
    const auto parameters{compute_default(255, 0)};

    EXPECT_EQ(255, parameters.maximum_sample_value);
    EXPECT_EQ(3, parameters.threshold1);
    EXPECT_EQ(7, parameters.threshold2);
    EXPECT_EQ(21, parameters.threshold3);
    EXPECT_EQ(64, parameters.reset_value);
}

TEST(jpegls_preset_coding_parameters_test, max_value_lossless)
{
    constexpr auto expected{compute_defaults_using_reference_implementation(std::numeric_limits<uint16_t>::max(), 0)};
    const auto parameters{compute_default(65535, 0)};

    EXPECT_EQ(expected.max_value, parameters.maximum_sample_value);
    EXPECT_EQ(expected.t1, parameters.threshold1);
    EXPECT_EQ(expected.t2, parameters.threshold2);
    EXPECT_EQ(expected.t3, parameters.threshold3);
    EXPECT_EQ(expected.reset, parameters.reset_value);
}

TEST(jpegls_preset_coding_parameters_test, min_value_lossless)
{
    constexpr auto expected{compute_defaults_using_reference_implementation(3, 0)};
    const auto parameters{compute_default(3, 0)};

    EXPECT_EQ(expected.max_value, parameters.maximum_sample_value);
    EXPECT_EQ(expected.t1, parameters.threshold1);
    EXPECT_EQ(expected.t2, parameters.threshold2);
    EXPECT_EQ(expected.t3, parameters.threshold3);
    EXPECT_EQ(expected.reset, parameters.reset_value);
}

TEST(jpegls_preset_coding_parameters_test, min_high_value_lossless)
{
    constexpr auto expected{compute_defaults_using_reference_implementation(128, 0)};
    const auto parameters{compute_default(128, 0)};

    EXPECT_EQ(expected.max_value, parameters.maximum_sample_value);
    EXPECT_EQ(expected.t1, parameters.threshold1);
    EXPECT_EQ(expected.t2, parameters.threshold2);
    EXPECT_EQ(expected.t3, parameters.threshold3);
    EXPECT_EQ(expected.reset, parameters.reset_value);
}

TEST(jpegls_preset_coding_parameters_test, max_low_value_lossless)
{
    constexpr auto expected{compute_defaults_using_reference_implementation(127, 0)};
    const auto parameters{compute_default(127, 0)};

    EXPECT_EQ(expected.max_value, parameters.maximum_sample_value);
    EXPECT_EQ(expected.t1, parameters.threshold1);
    EXPECT_EQ(expected.t2, parameters.threshold2);
    EXPECT_EQ(expected.t3, parameters.threshold3);
    EXPECT_EQ(expected.reset, parameters.reset_value);
}

TEST(jpegls_preset_coding_parameters_test, max_value_max_lossy)
{
    constexpr auto expected{compute_defaults_using_reference_implementation(std::numeric_limits<uint16_t>::max(), 255)};
    const auto parameters{compute_default(65535, 255)};

    EXPECT_EQ(expected.max_value, parameters.maximum_sample_value);
    EXPECT_EQ(expected.t1, parameters.threshold1);
    EXPECT_EQ(expected.t2, parameters.threshold2);
    EXPECT_EQ(expected.t3, parameters.threshold3);
    EXPECT_EQ(expected.reset, parameters.reset_value);
}

TEST(jpegls_preset_coding_parameters_test, min_value_max_lossy)
{
    constexpr auto expected{compute_defaults_using_reference_implementation(3, 1)};
    const auto parameters{compute_default(3, 1)};

    EXPECT_EQ(expected.max_value, parameters.maximum_sample_value);
    EXPECT_EQ(expected.t1, parameters.threshold1);
    EXPECT_EQ(expected.t2, parameters.threshold2);
    EXPECT_EQ(expected.t3, parameters.threshold3);
    EXPECT_EQ(expected.reset, parameters.reset_value);
}

TEST(jpegls_preset_coding_parameters_test, is_valid_default)
{
    constexpr auto bits_per_sample{16};
    constexpr auto maximum_component_value{(1 << bits_per_sample) - 1};
    constexpr jpegls_pc_parameters expected_validated{maximum_component_value, 18, 67, 276, 64};
    constexpr jpegls_pc_parameters pc_parameters{};

    jpegls_pc_parameters validated{};
    EXPECT_TRUE(is_valid(pc_parameters, maximum_component_value, 0, &validated));
    EXPECT_EQ(validated, expected_validated);
}

TEST(jpegls_preset_coding_parameters_test, is_valid_thresholds_zero)
{
    constexpr auto bits_per_sample{16};
    constexpr auto maximum_component_value{(1 << bits_per_sample) - 1};
    constexpr jpegls_pc_parameters expected_validated{maximum_component_value, 18, 67, 276, 63};
    constexpr jpegls_pc_parameters pc_parameters{maximum_component_value, 0, 0, 0, 63};

    jpegls_pc_parameters validated{};
    EXPECT_TRUE(is_valid(pc_parameters, maximum_component_value, 0, &validated));
    EXPECT_EQ(validated, expected_validated);
}

TEST(jpegls_preset_coding_parameters_test, is_valid_checks_order_after_applying_default_thresholds)
{
    // At MAXVAL 255 and NEAR 0 the default thresholds are 3, 7 and 21.
    constexpr jpegls_pc_parameters expected_validated_not_updated{};
    jpegls_pc_parameters validated{};
    EXPECT_FALSE(is_valid({255, 8, 0, 0, 0}, 255, 0, &validated));
    EXPECT_EQ(validated, expected_validated_not_updated);

    EXPECT_FALSE(is_valid({255, 0, 22, 0, 0}, 255, 0, &validated));
    EXPECT_EQ(validated, expected_validated_not_updated);

    constexpr jpegls_pc_parameters expected_validated1{255, 7, 7, 21, 64};
    EXPECT_TRUE(is_valid({255, 7, 0, 0, 0}, 255, 0, &validated));
    EXPECT_EQ(validated, expected_validated1);

    constexpr jpegls_pc_parameters expected_validated2{255, 3, 21, 21, 64};
    EXPECT_TRUE(is_valid({255, 0, 21, 0, 0}, 255, 0, &validated));
    EXPECT_EQ(validated, expected_validated2);
}

TEST(jpegls_preset_coding_parameters_test, is_default_nothing_set)
{
    const auto default_parameters{compute_default(255, 0)};

    constexpr jpegls_pc_parameters pc_parameters{};

    EXPECT_TRUE(is_default(pc_parameters, default_parameters));
}

TEST(jpegls_preset_coding_parameters_test, is_default_same_as_default)
{
    const auto default_parameters{compute_default(255, 0)};

    const jpegls_pc_parameters pc_parameters{compute_default(255, 0)};

    EXPECT_TRUE(is_default(pc_parameters, default_parameters));
}

TEST(jpegls_preset_coding_parameters_test, is_default_same_as_default_except_threshold2)
{
    const auto default_parameters{compute_default(255, 0)};

    jpegls_pc_parameters pc_parameters{compute_default(255, 0)};
    ++pc_parameters.threshold2;

    EXPECT_FALSE(is_default(pc_parameters, default_parameters));
}

TEST(jpegls_preset_coding_parameters_test, is_default_same_as_default_except_threshold3)
{
    const auto default_parameters{compute_default(255, 0)};

    jpegls_pc_parameters pc_parameters{compute_default(255, 0)};
    ++pc_parameters.threshold3;

    EXPECT_FALSE(is_default(pc_parameters, default_parameters));
}

TEST(jpegls_preset_coding_parameters_test, is_default_same_as_default_except_reset)
{
    const auto default_parameters{compute_default(255, 0)};

    jpegls_pc_parameters pc_parameters{compute_default(255, 0)};
    ++pc_parameters.reset_value;

    EXPECT_FALSE(is_default(pc_parameters, default_parameters));
}

} // namespace charls::test
