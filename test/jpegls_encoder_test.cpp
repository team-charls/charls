// SPDX-FileCopyrightText: © 2019 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "charls/jpegls_encoder.hpp"

#include "../src/constants.hpp"
#include "../src/jpeg_marker_code.hpp"
#include "../src/utility.hpp"
#include "charls/jpegls_decoder.hpp"
#include "charls/version.hpp"

#include <array>
#include <tuple>
#include <utility>

#include "jpegls_preset_coding_parameters_test.hpp"
#include "support.hpp"

using std::array;
using std::byte;
using std::ignore;
using std::numeric_limits;
using std::to_integer;
using std::vector;
using namespace std::string_literals;

constexpr size_t serialized_spiff_header_size{34};

#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wnonnull"
#endif

namespace charls::test {

namespace {

void test_by_decoding(const vector<byte>& encoded_source, const frame_info& source_frame_info,
                      const void* expected_destination, const size_t expected_destination_size,
                      const charls::interleave_mode interleave_mode,
                      const color_transformation color_transformation = color_transformation::none)
{
    jpegls_decoder decoder;
    decoder.source(encoded_source);
    decoder.read_header();

    const auto& frame_info{decoder.frame_info()};
    EXPECT_EQ(source_frame_info.width, frame_info.width);
    EXPECT_EQ(source_frame_info.height, frame_info.height);
    EXPECT_EQ(source_frame_info.bits_per_sample, frame_info.bits_per_sample);
    EXPECT_EQ(source_frame_info.component_count, frame_info.component_count);
    ASSERT_TRUE(interleave_mode == decoder.get_interleave_mode());
    ASSERT_TRUE(color_transformation == decoder.color_transformation());

    vector<byte> destination(decoder.get_destination_size());
    decoder.decode(destination);

    EXPECT_EQ(destination.size(), expected_destination_size);

    if (decoder.get_near_lossless() == 0)
    {
        const auto* expected_destination_byte{static_cast<const byte*>(expected_destination)};

        for (size_t i{}; i != expected_destination_size; ++i)
        {
            if (expected_destination_byte[i] != destination[i]) // AreEqual is very slow, pre-test to speed up 50X
            {
                ASSERT_EQ(expected_destination_byte[i], destination[i]);
            }
        }
    }
}

void encode_1_component_with_custom_preset_coding_parameters(const jpegls_pc_parameters& pc_parameters)
{
    constexpr array source{byte{0}, byte{1}, byte{1}, byte{1}, byte{0}};
    constexpr frame_info frame_info{5, 1, 8, 1};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    encoder.preset_coding_parameters(pc_parameters);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode::none);
}

void encode_2_component_with_custom_preset_coding_parameters(const jpegls_pc_parameters& pc_parameters,
                                                             const charls::interleave_mode interleave_mode)
{
    const vector<byte> source(size_t{512} * 512 * 2, byte{0x4F});
    constexpr frame_info frame_info{512, 512, 8, 2};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).preset_coding_parameters(pc_parameters).interleave_mode(interleave_mode);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode);
}

void encode_3_component_with_custom_preset_coding_parameters(const jpegls_pc_parameters& pc_parameters,
                                                             const charls::interleave_mode interleave_mode)
{
    const vector<byte> source(size_t{512} * 512 * 3, byte{0x3F});
    constexpr frame_info frame_info{512, 512, 6, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).preset_coding_parameters(pc_parameters).interleave_mode(interleave_mode);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode);
}

void encode_4_component_with_custom_preset_coding_parameters(const jpegls_pc_parameters& pc_parameters,
                                                             const charls::interleave_mode interleave_mode)
{
    const vector<byte> source(size_t{512} * 512 * 4, byte{0x3F});
    constexpr frame_info frame_info{512, 512, 6, 4};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).preset_coding_parameters(pc_parameters).interleave_mode(interleave_mode);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode);
}

// ReSharper disable CppPassValueParameterByConstReference (iterators are not simple pointers in debug builds)
[[nodiscard]]
vector<byte>::const_iterator find_first_lse_segment(const vector<byte>::const_iterator begin,
                                                    const vector<byte>::const_iterator end) noexcept
// ReSharper restore CppPassValueParameterByConstReference
{
    for (auto it{begin}; it != end; ++it)
    {
        if (constexpr byte lse_marker{0xF8}; *it == byte{0xFF} && it + 1 != end && *(it + 1) == lse_marker)
            return it;
    }

    return end;
}

} // namespace

TEST(jpegls_encoder_test, create_destroy)
{
    // ReSharper disable once CppLocalVariableWithNonTrivialDtorIsNeverUsed
    jpegls_encoder encoder;
}

TEST(jpegls_encoder_test, create_and_move)
{
    jpegls_encoder encoder1;

    jpegls_encoder encoder2(std::move(encoder1));

    jpegls_encoder encoder3;
    array<byte, 10> buffer{};
    encoder3.destination(buffer.data(), buffer.size());
    encoder3 = std::move(encoder2);
}

TEST(jpegls_encoder_test, frame_info_max_and_min)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 1});                                                                      // minimum.
    encoder.frame_info({maximum_width, maximum_height, maximum_bits_per_sample, maximum_component_count}); // maximum.
}

TEST(jpegls_encoder_test, frame_info_bad_width_throws)
{
    jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_argument_width,
                            [&encoder] { encoder.frame_info({minimum_width - 1, 1, 2, 1}); });
    assert_expect_exception(jpegls_errc::invalid_argument_width,
                            [&encoder] { encoder.frame_info({maximum_width + 1, 10, 2, 1}); });
}

TEST(jpegls_encoder_test, frame_info_bad_height_throws)
{
    jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_argument_height,
                            [&encoder] { encoder.frame_info({1, minimum_height - 1, 2, 1}); });
    assert_expect_exception(jpegls_errc::invalid_argument_height,
                            [&encoder] { encoder.frame_info({1, maximum_height + 1, 2, 1}); });
}

TEST(jpegls_encoder_test, frame_info_bad_bits_per_sample_throws)
{
    jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_argument_bits_per_sample, [&encoder] { encoder.frame_info({1, 1, 1, 1}); });
    assert_expect_exception(jpegls_errc::invalid_argument_bits_per_sample,
                            [&encoder] { encoder.frame_info({1, 1, 17, 1}); });
}

TEST(jpegls_encoder_test, frame_info_bad_component_count_throws)
{
    jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_argument_component_count, [&encoder] { encoder.frame_info({1, 1, 2, 0}); });
    assert_expect_exception(jpegls_errc::invalid_argument_component_count,
                            [&encoder] { encoder.frame_info({1, 1, 2, 256}); });
}

TEST(jpegls_encoder_test, interleave_mode)
{
    jpegls_encoder encoder;

    encoder.interleave_mode(interleave_mode::none);
    encoder.interleave_mode(interleave_mode::line);
    encoder.interleave_mode(interleave_mode::sample);
}

TEST(jpegls_encoder_test, interleave_mode_bad_throws)
{
    jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_argument_interleave_mode,
                            [&encoder] { encoder.interleave_mode(static_cast<charls::interleave_mode>(-1)); });
    assert_expect_exception(jpegls_errc::invalid_argument_interleave_mode,
                            [&encoder] { encoder.interleave_mode(static_cast<charls::interleave_mode>(3)); });
}

TEST(jpegls_encoder_test, interleave_mode_does_not_match_component_count_throws)
{
    constexpr frame_info frame_info{512, 512, 8, 1};
    vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    assert_expect_exception(jpegls_errc::invalid_argument_interleave_mode,
                            [&frame_info, &source] { jpegls_encoder::encode(source, frame_info, interleave_mode::sample); });
    assert_expect_exception(jpegls_errc::invalid_argument_interleave_mode,
                            [&frame_info, &source] { jpegls_encoder::encode(source, frame_info, interleave_mode::line); });
}

TEST(jpegls_encoder_test, interleave_mode_is_out_of_range_min_for_component_count_throws)
{
    constexpr frame_info frame_info{512, 512, 8, 1};
    vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    assert_expect_exception(jpegls_errc::invalid_argument_interleave_mode,
                            [&frame_info, &source] { jpegls_encoder::encode(source, frame_info, interleave_mode::sample); });
    assert_expect_exception(jpegls_errc::invalid_argument_interleave_mode,
                            [&frame_info, &source] { jpegls_encoder::encode(source, frame_info, interleave_mode::line); });
}

TEST(jpegls_encoder_test, interleave_mode_is_out_of_range_max_for_component_count_throws)
{
    constexpr frame_info frame_info{512, 512, 8, 5};
    vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height * 5);

    assert_expect_exception(jpegls_errc::invalid_argument_interleave_mode,
                            [&frame_info, &source] { jpegls_encoder::encode(source, frame_info, interleave_mode::sample); });
    assert_expect_exception(jpegls_errc::invalid_argument_interleave_mode,
                            [&frame_info, &source] { jpegls_encoder::encode(source, frame_info, interleave_mode::line); });
}

TEST(jpegls_encoder_test, near_lossless)
{
    jpegls_encoder encoder;

    encoder.near_lossless(0);   // set lowest value.
    encoder.near_lossless(255); // set highest value.

    ASSERT_TRUE(true); // No exception should be thrown.
}

TEST(jpegls_encoder_test, near_lossless_out_of_range_throws)
{
    jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_argument_near_lossless, [&encoder] { encoder.near_lossless(-1); });
    assert_expect_exception(jpegls_errc::invalid_argument_near_lossless, [&encoder] { encoder.near_lossless(256); });
}

TEST(jpegls_encoder_test, near_lossless_just_in_range_compared_to_max_bit_sample_value)
{
    jpegls_encoder encoder;
    encoder.frame_info({1, 1, 2, 1});
    std::vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);
    const std::vector<byte> pixels(1);

    encoder.near_lossless(1);

    encoder.encode(pixels);
    EXPECT_EQ(destination[0x19], byte{0x80});
}

TEST(jpegls_encoder_test, near_lossless_out_of_range_compared_to_max_bit_sample_value_throws)
{
    jpegls_encoder encoder;
    encoder.frame_info({1, 1, 2, 1});
    std::vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    encoder.near_lossless(2);

    const std::vector<byte> pixels(1);
    assert_expect_exception(jpegls_errc::invalid_argument_near_lossless, [&encoder, &pixels] { encoder.encode(pixels); });
}

TEST(jpegls_encoder_test, near_lossless_just_in_range_compared_to_max_sample_value)
{
    jpegls_encoder encoder;
    encoder.frame_info({1, 1, 8, 1});
    std::vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);
    encoder.preset_coding_parameters({3, 0, 0, 0, 0});

    encoder.near_lossless(1);

    const std::vector<byte> pixels(1);
    encoder.encode(pixels);

    EXPECT_EQ(destination[0x28], byte{0x80});
}

TEST(jpegls_encoder_test, near_lossless_out_of_range_compared_to_max_sample_value_throws)
{
    jpegls_encoder encoder;
    encoder.frame_info({1, 1, 8, 1});
    std::vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);
    encoder.preset_coding_parameters({3, 0, 0, 0, 0});

    encoder.near_lossless(2);

    const std::vector<byte> pixels(1);
    assert_expect_exception(jpegls_errc::invalid_argument_near_lossless, [&encoder, &pixels] { encoder.encode(pixels); });
}

TEST(jpegls_encoder_test, estimated_destination_size_minimal_frame_info)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 1}); // = minimum.
    const auto size{encoder.estimated_destination_size()};
    ASSERT_TRUE(size >= 1024);
}

TEST(jpegls_encoder_test, estimated_destination_size_maximal_frame_info)
{
    jpegls_encoder encoder;

    encoder.frame_info({numeric_limits<uint16_t>::max(), numeric_limits<uint16_t>::max(), 8, 1}); // = maximum.
    const auto size{encoder.estimated_destination_size()};
    constexpr auto expected{static_cast<size_t>(numeric_limits<uint16_t>::max()) * numeric_limits<uint16_t>::max() * 1 * 1};
    ASSERT_TRUE(size >= expected);
}

TEST(jpegls_encoder_test, estimated_destination_size_monochrome_16_bit)
{
    jpegls_encoder encoder;

    encoder.frame_info({100, 100, 16, 1}); // minimum.
    const auto size{encoder.estimated_destination_size()};
    ASSERT_TRUE(size >= size_t{100} * 100 * 2);
}

TEST(jpegls_encoder_test, estimated_destination_size_color_8_bit)
{
    jpegls_encoder encoder;

    encoder.frame_info({2000, 2000, 8, 3});
    const auto size{encoder.estimated_destination_size()};
    ASSERT_TRUE(size >= size_t{2000} * 2000 * 3);
}

TEST(jpegls_encoder_test, estimated_destination_size_very_wide)
{
    jpegls_encoder encoder;

    encoder.frame_info({numeric_limits<uint16_t>::max(), 1, 8, 1});
    const auto size{encoder.estimated_destination_size()};
    ASSERT_TRUE(size >= static_cast<size_t>(numeric_limits<uint16_t>::max()) + 1024U);
}

TEST(jpegls_encoder_test, estimated_destination_size_very_high)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, numeric_limits<uint16_t>::max(), 8, 1});
    const auto size{encoder.estimated_destination_size()};
    ASSERT_TRUE(size >= static_cast<size_t>(numeric_limits<uint16_t>::max()) + 1024U);
}

TEST(jpegls_encoder_test, estimated_destination_size_too_soon_throws)
{
    const jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_operation, [&encoder] { ignore = encoder.estimated_destination_size(); });
}

TEST(jpegls_encoder_test, estimated_destination_size_thath_causes_overflow_throws)
{
    jpegls_encoder encoder;

    encoder.frame_info({maximum_width, maximum_height, 8, 1});

#if INTPTR_MAX == INT64_MAX
    const auto size{encoder.estimated_destination_size()};
    ASSERT_TRUE(size != 0); // actual value already checked in other test functions.
#elif INTPTR_MAX == INT32_MAX
    assert_expect_exception(jpegls_errc::parameter_value_not_supported,
                            [&encoder] { ignore = encoder.estimated_destination_size(); });
#else
#error Unknown pointer size or missing size macros!
#endif
}

TEST(jpegls_encoder_test, destination)
{
    jpegls_encoder encoder;

    vector<byte> destination(200);
    encoder.destination(destination);
}

TEST(jpegls_encoder_test, destination_can_be_set_multiple_times_before_writing)
{
    jpegls_encoder encoder;

    vector<byte> destination0(1);
    encoder.destination(destination0);

    vector<byte> destination1(serialized_spiff_header_size + 2);
    encoder.destination(destination1);

    // Write a SPIFF header to verify that destination was updated.
    encoder.frame_info({1, 1, 2, 4}); // Must be set to use write_standard_spiff_header
    encoder.write_standard_spiff_header(spiff_color_space::grayscale);
    EXPECT_EQ(serialized_spiff_header_size + 2, encoder.bytes_written());
}

TEST(jpegls_encoder_test, destination_can_not_be_set_after_writing_throws)
{
    jpegls_encoder encoder;

    vector<byte> destination(200);
    encoder.destination(destination);

    // Write a SPIFF header to use the set destination
    encoder.frame_info({1, 1, 2, 4}); // Must be set to use write_standard_spiff_header
    encoder.write_standard_spiff_header(spiff_color_space::cie_lab);

    assert_expect_exception(jpegls_errc::invalid_operation, [&encoder, &destination] { encoder.destination(destination); });
}

TEST(jpegls_encoder_test, write_standard_spiff_header)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 4});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    encoder.write_standard_spiff_header(spiff_color_space::cmyk);

    EXPECT_EQ(serialized_spiff_header_size + 2, encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a APP8 with SPIFF has been written (details already verified by jpeg_stream_writer_test).
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::application_data8), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{32}, destination[5]);
    EXPECT_EQ(byte{'S'}, destination[6]);
    EXPECT_EQ(byte{'P'}, destination[7]);
    EXPECT_EQ(byte{'I'}, destination[8]);
    EXPECT_EQ(byte{'F'}, destination[9]);
    EXPECT_EQ(byte{'F'}, destination[10]);
    EXPECT_EQ(byte{}, destination[11]);
}

TEST(jpegls_encoder_test, write_standard_spiff_header_with_non_matching_color_space)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 4});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    encoder.write_standard_spiff_header(spiff_color_space::rgb); // by design not checked.

    EXPECT_EQ(serialized_spiff_header_size + 2, encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a APP8 with SPIFF has been written (details already verified by jpeg_stream_writer_test).
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::application_data8), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{32}, destination[5]);
    EXPECT_EQ(byte{'S'}, destination[6]);
    EXPECT_EQ(byte{'P'}, destination[7]);
    EXPECT_EQ(byte{'I'}, destination[8]);
    EXPECT_EQ(byte{'F'}, destination[9]);
    EXPECT_EQ(byte{'F'}, destination[10]);
    EXPECT_EQ(byte{}, destination[11]);
}

TEST(jpegls_encoder_test, write_standard_spiff_header_without_destination_throws)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 4});

    assert_expect_exception(jpegls_errc::invalid_operation,
                            [&encoder] { encoder.write_standard_spiff_header(spiff_color_space::cmyk); });
}

TEST(jpegls_encoder_test, write_standard_spiff_header_without_frame_info_throws)
{
    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_operation,
                            [&encoder] { encoder.write_standard_spiff_header(spiff_color_space::cmyk); });
}

TEST(jpegls_encoder_test, write_standard_spiff_header_twice_throws)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 4});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);
    encoder.write_standard_spiff_header(spiff_color_space::cmyk);

    assert_expect_exception(jpegls_errc::invalid_operation,
                            [&encoder] { encoder.write_standard_spiff_header(spiff_color_space::cmyk); });
}

TEST(jpegls_encoder_test, write_spiff_header)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 1});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    spiff_header spiff_header{};
    spiff_header.width = 1;
    spiff_header.height = 1;
    encoder.write_spiff_header(spiff_header);

    EXPECT_EQ(serialized_spiff_header_size + 2, encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a APP8 with SPIFF has been written (details already verified by jpeg_stream_writer_test).
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::application_data8), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{32}, destination[5]);
    EXPECT_EQ(byte{'S'}, destination[6]);
    EXPECT_EQ(byte{'P'}, destination[7]);
    EXPECT_EQ(byte{'I'}, destination[8]);
    EXPECT_EQ(byte{'F'}, destination[9]);
    EXPECT_EQ(byte{'F'}, destination[10]);
    EXPECT_EQ(byte{}, destination[11]);
}

TEST(jpegls_encoder_test, write_spiff_header_invalid_height_throws)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 1});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    spiff_header spiff_header{};
    spiff_header.width = 1;

    assert_expect_exception(jpegls_errc::invalid_argument_height,
                            [&encoder, &spiff_header] { encoder.write_spiff_header(spiff_header); });
    EXPECT_EQ(size_t{}, encoder.bytes_written());

    spiff_header.height = maximum_height + 1;
    assert_expect_exception(jpegls_errc::invalid_argument_height,
                            [&encoder, &spiff_header] { encoder.write_spiff_header(spiff_header); });
    EXPECT_EQ(size_t{}, encoder.bytes_written());
}

TEST(jpegls_encoder_test, write_spiff_header_invalid_width_throws)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 1});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    spiff_header spiff_header{};
    spiff_header.height = 1;

    assert_expect_exception(jpegls_errc::invalid_argument_width,
                            [&encoder, &spiff_header] { encoder.write_spiff_header(spiff_header); });
    EXPECT_EQ(size_t{}, encoder.bytes_written());

    spiff_header.width = maximum_width + 1;
    assert_expect_exception(jpegls_errc::invalid_argument_width,
                            [&encoder, &spiff_header] { encoder.write_spiff_header(spiff_header); });
    EXPECT_EQ(size_t{}, encoder.bytes_written());
}

TEST(jpegls_encoder_test, write_spiff_entry)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 4});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);
    encoder.write_standard_spiff_header(spiff_color_space::cmyk);

    encoder.write_spiff_entry(spiff_entry_tag::image_title, "test", 4);

    EXPECT_EQ(size_t{48}, encoder.bytes_written());
}

TEST(jpegls_encoder_test, write_spiff_entry_twice)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 4});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);
    encoder.write_standard_spiff_header(spiff_color_space::cmyk);

    encoder.write_spiff_entry(spiff_entry_tag::image_title, "test", 4);
    encoder.write_spiff_entry(spiff_entry_tag::image_title, "test", 4);

    EXPECT_EQ(size_t{60}, encoder.bytes_written());
}

TEST(jpegls_encoder_test, write_empty_spiff_entry)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 4});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);
    encoder.write_standard_spiff_header(spiff_color_space::cmyk);

    encoder.write_spiff_entry(spiff_entry_tag::image_title, nullptr, 0);

    EXPECT_EQ(size_t{44}, encoder.bytes_written());
}

TEST(jpegls_encoder_test, write_spiff_entry_with_invalid_tag_throws)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 1});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);
    encoder.write_standard_spiff_header(spiff_color_space::grayscale);

    assert_expect_exception(jpegls_errc::invalid_argument, [&encoder] {
        constexpr int32_t spiff_end_of_directory_entry_type_value{1};
        encoder.write_spiff_entry(spiff_end_of_directory_entry_type_value, "test", 4);
    });
}

TEST(jpegls_encoder_test, write_spiff_entry_with_invalid_size_throws)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 3});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);
    encoder.write_standard_spiff_header(spiff_color_space::rgb);

    assert_expect_exception(jpegls_errc::invalid_argument_size, [&encoder] {
        const vector<byte> spiff_entry(65528 + 1);
        encoder.write_spiff_entry(spiff_entry_tag::image_title, spiff_entry.data(), spiff_entry.size());
    });
}

TEST(jpegls_encoder_test, write_spiff_entry_without_spiff_header_throws)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 1});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_operation, [&encoder] {
        const vector<byte> spiff_entry(65528);
        encoder.write_spiff_entry(spiff_entry_tag::image_title, spiff_entry.data(), spiff_entry.size());
    });
}

TEST(jpegls_encoder_test, write_spiff_end_of_directory_entry)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 1});

    vector<byte> destination(300);
    encoder.destination(destination);

    encoder.write_standard_spiff_header(spiff_color_space::none);
    encoder.write_spiff_end_of_directory_entry();

    EXPECT_EQ(byte{0xFF}, destination[44]);
    EXPECT_EQ(byte{0xD8}, destination[45]); // 0xD8 = SOI: Marks the start of an image.
}

TEST(jpegls_encoder_test, write_spiff_end_of_directory_entry_before_header_throws)
{
    jpegls_encoder encoder;

    vector<byte> destination(300);
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_operation, [&encoder] { encoder.write_spiff_end_of_directory_entry(); });
}

TEST(jpegls_encoder_test, write_spiff_end_of_directory_entry_twice_throws)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 1});

    vector<byte> destination(300);
    encoder.destination(destination);

    encoder.write_standard_spiff_header(spiff_color_space::none);
    encoder.write_spiff_end_of_directory_entry();

    assert_expect_exception(jpegls_errc::invalid_operation, [&encoder] { encoder.write_spiff_end_of_directory_entry(); });
}

TEST(jpegls_encoder_test, write_comment)
{
    jpegls_encoder encoder;

    array<byte, 10> destination;
    encoder.destination(destination);

    encoder.write_comment("123");

    EXPECT_EQ(size_t{10}, encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a COM segment has been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::comment), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{2 + 4}, destination[5]);
    EXPECT_EQ(byte{'1'}, destination[6]);
    EXPECT_EQ(byte{'2'}, destination[7]);
    EXPECT_EQ(byte{'3'}, destination[8]);
    EXPECT_EQ(byte{}, destination[9]);
}

TEST(jpegls_encoder_test, write_empty_comment)
{
    jpegls_encoder encoder;

    vector<byte> destination(6);
    encoder.destination(destination);

    encoder.write_comment("");

    EXPECT_EQ(size_t{6}, encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a COM segment has been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::comment), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{2}, destination[5]);
}

TEST(jpegls_encoder_test, write_empty_comment_buffer)
{
    jpegls_encoder encoder;

    vector<byte> destination(6);
    encoder.destination(destination);

    encoder.write_comment(nullptr, 0);

    EXPECT_EQ(size_t{6}, encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a COM segment has been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::comment), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{2}, destination[5]);
}

TEST(jpegls_encoder_test, write_max_comment)
{
    jpegls_encoder encoder;

    vector<byte> destination(2 + 2 + static_cast<size_t>(numeric_limits<uint16_t>::max()));
    encoder.destination(destination);

    constexpr size_t max_size_comment_data{static_cast<size_t>(numeric_limits<uint16_t>::max()) - 2};
    const vector<byte> data(max_size_comment_data);
    encoder.write_comment(data.data(), data.size());

    EXPECT_EQ(destination.size(), encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a COM segment has been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::comment), destination[3]);
    EXPECT_EQ(byte{255}, destination[4]);
    EXPECT_EQ(byte{255}, destination[5]);
}

TEST(jpegls_encoder_test, write_two_comment)
{
    jpegls_encoder encoder;

    array<byte, 14> destination;
    encoder.destination(destination);

    encoder.write_comment("123");
    encoder.write_comment("");

    EXPECT_EQ(destination.size(), encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that the COM segments have been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::comment), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{2 + 4}, destination[5]);
    EXPECT_EQ(byte{'1'}, destination[6]);
    EXPECT_EQ(byte{'2'}, destination[7]);
    EXPECT_EQ(byte{'3'}, destination[8]);
    EXPECT_EQ(byte{}, destination[9]);

    EXPECT_EQ(byte{0xFF}, destination[10]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::comment), destination[11]);
    EXPECT_EQ(byte{}, destination[12]);
    EXPECT_EQ(byte{2}, destination[13]);
}

TEST(jpegls_encoder_test, write_too_large_comment_throws)
{
    jpegls_encoder encoder;

    vector<byte> destination(2 + 2 + static_cast<size_t>(numeric_limits<uint16_t>::max()) + 1);
    encoder.destination(destination);

    constexpr size_t max_size_comment_data{static_cast<size_t>(numeric_limits<uint16_t>::max()) - 2};
    const vector<byte> data(max_size_comment_data + 1);

    assert_expect_exception(jpegls_errc::invalid_argument_size,
                            [&encoder, &data] { ignore = encoder.write_comment(data.data(), data.size()); });
}

TEST(jpegls_encoder_test, write_comment_null_pointer_with_size_throws)
{
    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument, [&encoder] {
        MSVC_WARNING_SUPPRESS_NEXT_LINE(6387) // argument> may be null.
        ignore = encoder.write_comment(nullptr, 1);
    });
}

TEST(jpegls_encoder_test, write_comment_after_encode_throws)
{
    const vector source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};

    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);
    encoder.frame_info({3, 1, 16, 1});
    ignore = encoder.encode(source);

    assert_expect_exception(jpegls_errc::invalid_operation,
                            [&encoder] { ignore = encoder.write_comment("after-encoding"); });
}

TEST(jpegls_encoder_test, write_comment_before_encode)
{
    const vector source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    constexpr frame_info frame_info{3, 1, 16, 1};

    jpegls_encoder encoder;
    vector<byte> encoded(100);
    encoder.destination(encoded);
    encoder.frame_info(frame_info);

    encoder.write_comment("my comment");

    encoded.resize(encoder.encode(source));
    test_by_decoding(encoded, frame_info, source.data(), source.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, write_application_data)
{
    jpegls_encoder encoder;

    array<byte, 10> destination;
    encoder.destination(destination);

    constexpr array application_data{byte{1}, byte{2}, byte{3}, byte{4}};
    encoder.write_application_data(1, application_data.data(), application_data.size());

    EXPECT_EQ(size_t{10}, encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a APPn segment has been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::application_data1), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{2 + 4}, destination[5]);
    EXPECT_EQ(byte{1}, destination[6]);
    EXPECT_EQ(byte{2}, destination[7]);
    EXPECT_EQ(byte{3}, destination[8]);
    EXPECT_EQ(byte{4}, destination[9]);
}

TEST(jpegls_encoder_test, write_empty_application_data)
{
    jpegls_encoder encoder;

    vector<byte> destination(6);
    encoder.destination(destination);

    encoder.write_application_data(2, nullptr, 0);

    EXPECT_EQ(size_t{6}, encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a APPn segment has been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::application_data2), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{2}, destination[5]);
}

TEST(jpegls_encoder_test, write_max_application_data)
{
    jpegls_encoder encoder;

    vector<byte> destination(2 + 2 + static_cast<size_t>(numeric_limits<uint16_t>::max()));
    encoder.destination(destination);

    constexpr size_t max_size_application_data{static_cast<size_t>(numeric_limits<uint16_t>::max()) - 2};
    const vector<byte> data(max_size_application_data);
    encoder.write_application_data(15, data.data(), data.size());

    EXPECT_EQ(destination.size(), encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a APPn segment has been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::application_data15), destination[3]);
    EXPECT_EQ(byte{255}, destination[4]);
    EXPECT_EQ(byte{255}, destination[5]);
}

TEST(jpegls_encoder_test, write_two_application_data)
{
    jpegls_encoder encoder;

    array<byte, 14> destination;
    encoder.destination(destination);

    constexpr array application_data{byte{1}, byte{2}, byte{3}, byte{4}};
    encoder.write_application_data(0, application_data.data(), application_data.size());
    encoder.write_application_data(8, nullptr, 0);

    EXPECT_EQ(destination.size(), encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that the COM segments have been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::application_data0), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{2 + 4}, destination[5]);
    EXPECT_EQ(byte{1}, destination[6]);
    EXPECT_EQ(byte{2}, destination[7]);
    EXPECT_EQ(byte{3}, destination[8]);
    EXPECT_EQ(byte{4}, destination[9]);

    EXPECT_EQ(byte{0xFF}, destination[10]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::application_data8), destination[11]);
    EXPECT_EQ(byte{}, destination[12]);
    EXPECT_EQ(byte{2}, destination[13]);
}

TEST(jpegls_encoder_test, write_too_large_application_data_throws)
{
    jpegls_encoder encoder;

    vector<byte> destination(2 + 2 + static_cast<size_t>(numeric_limits<uint16_t>::max()) + 1);
    encoder.destination(destination);

    constexpr size_t max_size_application_data{static_cast<size_t>(numeric_limits<uint16_t>::max()) - 2};
    const vector<byte> data(max_size_application_data + 1);

    assert_expect_exception(jpegls_errc::invalid_argument_size,
                            [&encoder, &data] { ignore = encoder.write_application_data(0, data.data(), data.size()); });
}

TEST(jpegls_encoder_test, write_application_data_null_pointer_with_size_throws)
{
    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument, [&encoder] {
        MSVC_WARNING_SUPPRESS_NEXT_LINE(6387)
        ignore = encoder.write_application_data(0, nullptr, 1);
    });
}

TEST(jpegls_encoder_test, write_application_data_after_encode_throws)
{
    const vector source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};

    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);
    encoder.frame_info({3, 1, 16, 1});
    ignore = encoder.encode(source);

    assert_expect_exception(jpegls_errc::invalid_operation,
                            [&encoder] { ignore = encoder.write_application_data(0, nullptr, 0); });
}

TEST(jpegls_encoder_test, write_application_data_with_bad_id_throws)
{
    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument, [&encoder] {
        MSVC_WARNING_SUPPRESS_NEXT_LINE(6387)
        ignore = encoder.write_application_data(-1, nullptr, 0);
    });

    assert_expect_exception(jpegls_errc::invalid_argument, [&encoder] {
        MSVC_WARNING_SUPPRESS_NEXT_LINE(6387)
        ignore = encoder.write_application_data(16, nullptr, 0);
    });
}

TEST(jpegls_encoder_test, write_application_data_before_encode)
{
    constexpr array source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    constexpr frame_info frame_info{3, 1, 16, 1};

    jpegls_encoder encoder;
    vector<byte> encoded(100);
    encoder.destination(encoded);
    encoder.frame_info(frame_info);

    encoder.write_application_data(11, nullptr, 0);

    encoded.resize(encoder.encode(source));
    test_by_decoding(encoded, frame_info, source.data(), source.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, write_mapping_table)
{
    jpegls_encoder encoder;

    array<byte, 10> destination;
    encoder.destination(destination);

    constexpr array table_data{byte{0}};
    encoder.write_mapping_table(1, 1, table_data);

    EXPECT_EQ(size_t{10}, encoder.bytes_written());

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a JPEG-LS preset segment with the table has been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::jpegls_preset_parameters), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{6}, destination[5]);
    EXPECT_EQ(byte{2}, destination[6]);
    EXPECT_EQ(byte{1}, destination[7]);
    EXPECT_EQ(byte{1}, destination[8]);
    EXPECT_EQ(byte{}, destination[9]);
}

TEST(jpegls_encoder_test, write_mapping_table_before_encode)
{
    constexpr array table_data{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    constexpr array source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    constexpr frame_info frame_info{3, 1, 16, 1};

    jpegls_encoder encoder;
    vector<byte> encoded(100);
    encoder.destination(encoded);
    encoder.frame_info(frame_info);

    encoder.write_mapping_table(1, 1, table_data);

    encoded.resize(encoder.encode(source));
    test_by_decoding(encoded, frame_info, source.data(), source.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, write_mapping_table_with_bad_table_id_throws)
{
    constexpr array table_data{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument,
                            [&encoder, &table_data] { ignore = encoder.write_mapping_table(0, 1, table_data); });

    assert_expect_exception(jpegls_errc::invalid_argument,
                            [&encoder, &table_data] { ignore = encoder.write_mapping_table(256, 1, table_data); });
}

TEST(jpegls_encoder_test, write_mapping_table_with_bad_entry_size_throws)
{
    constexpr array table_data{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument,
                            [&encoder, &table_data] { ignore = encoder.write_mapping_table(1, 0, table_data); });

    assert_expect_exception(jpegls_errc::invalid_argument,
                            [&encoder, &table_data] { ignore = encoder.write_mapping_table(1, 256, table_data); });
}

TEST(jpegls_encoder_test, write_mapping_table_with_too_small_table_throws)
{
    constexpr array table_data{byte{0}};
    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument_size,
                            [&encoder, &table_data] { ignore = encoder.write_mapping_table(1, 2, table_data); });
}

TEST(jpegls_encoder_test, write_mapping_table_null_pointer_with_size_throws)
{
    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument, [&encoder] {
        MSVC_WARNING_SUPPRESS_NEXT_LINE(6387)
        ignore = encoder.write_mapping_table(1, 1, nullptr, 1);
    });
}

TEST(jpegls_encoder_test, write_mapping_table_after_encode_throws)
{
    constexpr array table_data{byte{0}};
    const vector source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};

    jpegls_encoder encoder;

    vector<byte> destination(100);
    encoder.destination(destination);
    encoder.frame_info({3, 1, 16, 1});
    ignore = encoder.encode(source);

    assert_expect_exception(jpegls_errc::invalid_operation,
                            [&encoder, &table_data] { ignore = encoder.write_mapping_table(1, 1, table_data); });
}

TEST(jpegls_encoder_test, create_abbreviated_format)
{
    jpegls_encoder encoder;

    array<byte, 12> destination;
    encoder.destination(destination);

    constexpr array table_data{byte{0}};
    encoder.write_mapping_table(1, 1, table_data);
    const size_t bytes_written{encoder.create_abbreviated_format()};

    EXPECT_EQ(size_t{12}, bytes_written);

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[0]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::start_of_image), destination[1]);

    // Verify that a JPEG-LS preset segment with the table has been written.
    EXPECT_EQ(byte{0xFF}, destination[2]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::jpegls_preset_parameters), destination[3]);
    EXPECT_EQ(byte{}, destination[4]);
    EXPECT_EQ(byte{6}, destination[5]);
    EXPECT_EQ(byte{2}, destination[6]);
    EXPECT_EQ(byte{1}, destination[7]);
    EXPECT_EQ(byte{1}, destination[8]);
    EXPECT_EQ(byte{}, destination[9]);

    // Check that SOI marker has been written.
    EXPECT_EQ(byte{0xFF}, destination[10]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::end_of_image), destination[11]);
}

TEST(jpegls_encoder_test, create_abbreviated_format_with_no_tables_throws)
{
    jpegls_encoder encoder;

    array<byte, 12> destination;
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_operation, [&encoder] { ignore = encoder.create_abbreviated_format(); });
}

TEST(jpegls_encoder_test, set_preset_coding_parameters)
{
    jpegls_encoder encoder;

    constexpr jpegls_pc_parameters pc_parameters{};
    encoder.preset_coding_parameters(pc_parameters);

    // No explicit test possible, code should remain stable.
    ASSERT_TRUE(true);
}

TEST(jpegls_encoder_test, set_preset_coding_parameters_negative_values_throws)
{
    jpegls_encoder encoder;

    constexpr jpegls_pc_parameters bad_pc_parameters_max_value{-1, 0, 0, 0, 0};
    assert_expect_exception(jpegls_errc::invalid_argument_jpegls_pc_parameters, [&encoder, &bad_pc_parameters_max_value] {
        encoder.preset_coding_parameters(bad_pc_parameters_max_value);
    });

    constexpr jpegls_pc_parameters bad_pc_parameters_threshold1{0, -1, 0, 0, 0};
    assert_expect_exception(jpegls_errc::invalid_argument_jpegls_pc_parameters, [&encoder, &bad_pc_parameters_threshold1] {
        encoder.preset_coding_parameters(bad_pc_parameters_threshold1);
    });

    constexpr jpegls_pc_parameters bad_pc_parameters_threshold2{0, 0, -1, 0, 0};
    assert_expect_exception(jpegls_errc::invalid_argument_jpegls_pc_parameters, [&encoder, &bad_pc_parameters_threshold2] {
        encoder.preset_coding_parameters(bad_pc_parameters_threshold2);
    });

    constexpr jpegls_pc_parameters bad_pc_parameters_threshold3{0, 0, 0, -1, 0};
    assert_expect_exception(jpegls_errc::invalid_argument_jpegls_pc_parameters, [&encoder, &bad_pc_parameters_threshold3] {
        encoder.preset_coding_parameters(bad_pc_parameters_threshold3);
    });

    constexpr jpegls_pc_parameters bad_pc_parameters_reset{0, 0, 0, 0, -1};
    assert_expect_exception(jpegls_errc::invalid_argument_jpegls_pc_parameters, [&encoder, &bad_pc_parameters_reset] {
        encoder.preset_coding_parameters(bad_pc_parameters_reset);
    });
}

TEST(jpegls_encoder_test, set_preset_coding_parameters_bad_values_throws)
{
    constexpr array source{byte{0}, byte{1}, byte{1}, byte{1}, byte{0}};
    constexpr frame_info frame_info{5, 1, 8, 1};
    jpegls_encoder encoder;

    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    constexpr jpegls_pc_parameters bad_pc_parameters{1, 1, 1, 1, 1};
    encoder.preset_coding_parameters(bad_pc_parameters);

    assert_expect_exception(jpegls_errc::invalid_argument_jpegls_pc_parameters,
                            [&encoder, &source] { ignore = encoder.encode(source); });
}

TEST(jpegls_encoder_test, set_preset_coding_parameters_bad_maximum_sample_value_throws)
{
    constexpr array source{byte{0}, byte{1}, byte{1}, byte{1}, byte{0}};
    constexpr frame_info frame_info{5, 1, 8, 1};
    jpegls_encoder encoder;

    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    constexpr jpegls_pc_parameters bad_pc_parameters{256, 0, 0, 0, 0};
    encoder.preset_coding_parameters(bad_pc_parameters);

    assert_expect_exception(jpegls_errc::invalid_argument_jpegls_pc_parameters,
                            [&encoder, &source] { ignore = encoder.encode(source); });
}

TEST(jpegls_encoder_test, encode_1_component_with_preset_coding_parameters_non_default_values)
{
    encode_1_component_with_custom_preset_coding_parameters({1, 0, 0, 0, 0});
    encode_1_component_with_custom_preset_coding_parameters({0, 1, 0, 0, 0});
    encode_1_component_with_custom_preset_coding_parameters({0, 0, 4, 0, 0});
    encode_1_component_with_custom_preset_coding_parameters({0, 0, 0, 8, 0});
    encode_1_component_with_custom_preset_coding_parameters({0, 1, 2, 3, 0});
    encode_1_component_with_custom_preset_coding_parameters({0, 0, 0, 0, 63});
}

TEST(jpegls_encoder_test, encode_2_component_with_preset_coding_parameters_non_default_values)
{
    encode_2_component_with_custom_preset_coding_parameters({1, 0, 0, 0, 0}, interleave_mode::sample);
    encode_2_component_with_custom_preset_coding_parameters({0, 1, 0, 0, 0}, interleave_mode::line);
    encode_2_component_with_custom_preset_coding_parameters({0, 0, 4, 0, 0}, interleave_mode::none);
    encode_2_component_with_custom_preset_coding_parameters({0, 0, 0, 8, 0}, interleave_mode::sample);
    encode_2_component_with_custom_preset_coding_parameters({0, 1, 2, 3, 0}, interleave_mode::line);
    encode_2_component_with_custom_preset_coding_parameters({0, 0, 0, 0, 61}, interleave_mode::none);
    encode_2_component_with_custom_preset_coding_parameters({0, 0, 0, 0, 32}, interleave_mode::sample);
    encode_2_component_with_custom_preset_coding_parameters({0, 0, 0, 0, 59}, interleave_mode::line);
}

TEST(jpegls_encoder_test, encode_3_component_with_preset_coding_parameters_non_default_values)
{
    encode_3_component_with_custom_preset_coding_parameters({1, 0, 0, 0, 0}, interleave_mode::sample);
    encode_3_component_with_custom_preset_coding_parameters({0, 1, 0, 0, 0}, interleave_mode::line);
    encode_3_component_with_custom_preset_coding_parameters({0, 0, 4, 0, 0}, interleave_mode::none);
    encode_3_component_with_custom_preset_coding_parameters({0, 0, 0, 8, 0}, interleave_mode::sample);
    encode_3_component_with_custom_preset_coding_parameters({0, 1, 2, 3, 0}, interleave_mode::line);
    encode_3_component_with_custom_preset_coding_parameters({0, 0, 0, 0, 62}, interleave_mode::none);
    encode_3_component_with_custom_preset_coding_parameters({0, 0, 0, 0, 31}, interleave_mode::sample);
    encode_3_component_with_custom_preset_coding_parameters({0, 0, 0, 0, 63}, interleave_mode::line);
}

TEST(jpegls_encoder_test, encode_4_component_with_preset_coding_parameters_non_default_values)
{
    encode_4_component_with_custom_preset_coding_parameters({1, 0, 0, 0, 0}, interleave_mode::sample);
    encode_4_component_with_custom_preset_coding_parameters({0, 1, 0, 0, 0}, interleave_mode::line);
    encode_4_component_with_custom_preset_coding_parameters({0, 0, 4, 0, 0}, interleave_mode::none);
    encode_4_component_with_custom_preset_coding_parameters({0, 0, 0, 8, 0}, interleave_mode::sample);
    encode_4_component_with_custom_preset_coding_parameters({0, 1, 2, 3, 0}, interleave_mode::line);
    encode_4_component_with_custom_preset_coding_parameters({0, 0, 0, 0, 62}, interleave_mode::none);
    encode_4_component_with_custom_preset_coding_parameters({0, 0, 0, 0, 31}, interleave_mode::sample);
    encode_4_component_with_custom_preset_coding_parameters({0, 0, 0, 0, 63}, interleave_mode::line);
}

TEST(jpegls_encoder_test, set_color_transformation_bad_value_throws)
{
    jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_argument_color_transformation,
                            [&encoder] { encoder.color_transformation(static_cast<color_transformation>(100)); });
}

TEST(jpegls_encoder_test, set_table_id)
{
    constexpr array source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    constexpr frame_info frame_info{3, 1, 16, 1};
    jpegls_encoder encoder;
    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    encoder.set_mapping_table_id(0, 1);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);
    jpegls_decoder decoder(destination, true);
    vector<byte> destination_decoded(decoder.get_destination_size());
    decoder.decode(destination_decoded);
    EXPECT_EQ(1, decoder.get_mapping_table_id(0));
}

TEST(jpegls_encoder_test, set_table_id_clear_id)
{
    constexpr array source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    constexpr frame_info frame_info{3, 1, 16, 1};
    jpegls_encoder encoder;
    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    encoder.set_mapping_table_id(0, 1);
    encoder.set_mapping_table_id(0, 0);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);
    jpegls_decoder decoder(destination, true);
    vector<byte> destination_decoded(decoder.get_destination_size());
    decoder.decode(destination_decoded);
    EXPECT_EQ(0, decoder.get_mapping_table_id(0));
}

TEST(jpegls_encoder_test, set_table_id_bad_component_index_throws)
{
    jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_argument, [&encoder] { encoder.set_mapping_table_id(-1, 0); });
}

TEST(jpegls_encoder_test, set_table_id_bad_id_throws)
{
    jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_argument, [&encoder] { encoder.set_mapping_table_id(0, -1); });
}

TEST(jpegls_encoder_test, encode_without_destination_throws)
{
    jpegls_encoder encoder;

    encoder.frame_info({1, 1, 2, 1});
    vector<byte> source(20);
    assert_expect_exception(jpegls_errc::invalid_operation, [&encoder, &source] { ignore = encoder.encode(source); });
}

TEST(jpegls_encoder_test, encode_without_frame_info_throws)
{
    jpegls_encoder encoder;

    vector<byte> destination(20);
    encoder.destination(destination);
    const vector<byte> source(20);
    assert_expect_exception(jpegls_errc::invalid_operation, [&encoder, &source] { ignore = encoder.encode(source); });
}

TEST(jpegls_encoder_test, encode_with_spiff_header)
{
    constexpr array source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}};
    constexpr frame_info frame_info{5, 1, 8, 1};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    encoder.write_standard_spiff_header(spiff_color_space::grayscale);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, encode_with_color_transformation)
{
    constexpr array source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    constexpr frame_info frame_info{2, 1, 8, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).color_transformation(color_transformation::hp1).interleave_mode(interleave_mode::sample);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode::sample,
                     color_transformation::hp1);
}

TEST(jpegls_encoder_test, encode_16_bit)
{
    constexpr array source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    constexpr frame_info frame_info{3, 1, 16, 1};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, simple_encode)
{
    const vector source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};

    constexpr frame_info frame_info{3, 1, 16, 1};
    const auto encoded{jpegls_encoder::encode(source, frame_info)};

    test_by_decoding(encoded, frame_info, source.data(), source.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, encode_with_stride_interleave_none_8_bit)
{
    constexpr array<byte, 30> source{byte{100}, byte{100}, byte{100}, byte{0},   byte{0},   byte{0},   byte{0},  byte{0},
                                     byte{0},   byte{0},   byte{150}, byte{150}, byte{150}, byte{0},   byte{0},  byte{0},
                                     byte{0},   byte{0},   byte{0},   byte{0},   byte{200}, byte{200}, byte{200}};
    constexpr frame_info frame_info{3, 1, 8, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source, 10)};
    destination.resize(bytes_written);

    constexpr array expected_destination{byte{100}, byte{100}, byte{100}, byte{150}, byte{150},
                                         byte{150}, byte{200}, byte{200}, byte{200}};
    test_by_decoding(destination, frame_info, expected_destination.data(), expected_destination.size(),
                     interleave_mode::none);
}

TEST(jpegls_encoder_test, encode_with_stride_interleave_none_8_bit_small_image)
{
    constexpr array source{byte{100}, byte{99}, byte{0}, byte{0}, byte{101}, byte{98}};
    constexpr frame_info frame_info{2, 2, 8, 1};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source, 4)};
    destination.resize(bytes_written);

    constexpr array expected_destination{byte{100}, byte{99}, byte{101}, byte{98}};
    test_by_decoding(destination, frame_info, expected_destination.data(), expected_destination.size(),
                     interleave_mode::none);
}

TEST(jpegls_encoder_test, encode_with_stride_interleave_none_16_bit)
{
    constexpr array<uint16_t, 30> source{100, 100, 100, 0, 0, 0, 0, 0, 0,   0,   150, 150,
                                         150, 0,   0,   0, 0, 0, 0, 0, 200, 200, 200};
    constexpr frame_info frame_info{3, 1, 16, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source, 10 * sizeof(uint16_t))};
    destination.resize(bytes_written);

    constexpr array<uint16_t, 9> expected_destination{100, 100, 100, 150, 150, 150, 200, 200, 200};
    test_by_decoding(destination, frame_info, expected_destination.data(), expected_destination.size() * sizeof(uint16_t),
                     interleave_mode::none);
}

TEST(jpegls_encoder_test, encode_with_stride_interleave_sample_8_bit)
{
    constexpr array source{byte{100}, byte{150}, byte{200}, byte{100}, byte{150},
                           byte{200}, byte{100}, byte{150}, byte{200}, byte{0}};
    constexpr frame_info frame_info{3, 1, 8, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::sample);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source, 10)};
    destination.resize(bytes_written);

    constexpr array expected_destination{byte{100}, byte{150}, byte{200}, byte{100}, byte{150},
                                         byte{200}, byte{100}, byte{150}, byte{200}};
    test_by_decoding(destination, frame_info, expected_destination.data(), expected_destination.size(),
                     interleave_mode::sample);
}

TEST(jpegls_encoder_test, encode_with_stride_interleave_sample_16_bit)
{
    constexpr array<uint16_t, 10> source{100, 150, 200, 100, 150, 200, 100, 150, 200, 0};
    constexpr frame_info frame_info{3, 1, 16, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::sample);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source, 10 * sizeof(uint16_t))};
    destination.resize(bytes_written);

    constexpr array<uint16_t, 9> expected_destination{100, 150, 200, 100, 150, 200, 100, 150, 200};
    test_by_decoding(destination, frame_info, expected_destination.data(), expected_destination.size() * sizeof(uint16_t),
                     interleave_mode::sample);
}

TEST(jpegls_encoder_test, encode_with_bad_stride_interleave_none_throws)
{
    constexpr array<byte, 21> source{byte{100}, byte{100}, byte{100}, byte{0},   byte{0},   byte{0},   byte{0},
                                     byte{0},   byte{0},   byte{0},   byte{150}, byte{150}, byte{150}, byte{0},
                                     byte{0},   byte{0},   byte{0},   byte{0},   byte{0},   byte{0},   byte{200}};
    constexpr frame_info frame_info{2, 2, 8, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument_size, [&encoder, &source] { ignore = encoder.encode(source, 4); });
}

TEST(jpegls_encoder_test, encode_with_bad_stride_interleave_sample_throws)
{
    constexpr array<byte, 12> source{byte{100}, byte{150}, byte{200}, byte{100}, byte{150},
                                     byte{200}, byte{100}, byte{150}, byte{200}};
    constexpr frame_info frame_info{2, 2, 8, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::sample);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument_size, [&encoder, &source] { ignore = encoder.encode(source, 7); });
}

TEST(jpegls_encoder_test, encode_with_too_small_stride_interleave_none_throws)
{
    constexpr array source{byte{100}, byte{100}, byte{100}, byte{},    byte{},    byte{},    byte{},
                           byte{},    byte{},    byte{},    byte{150}, byte{150}, byte{150}, byte{},
                           byte{},    byte{},    byte{},    byte{},    byte{},    byte{},    byte{200}};
    constexpr frame_info frame_info{2, 1, 8, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument_stride,
                            [&encoder, &source] { ignore = encoder.encode(source, 1); });
}

TEST(jpegls_encoder_test, encode_with_too_small_stride_interleave_sample_throws)
{
    constexpr array<byte, 12> source{byte{100}, byte{150}, byte{200}, byte{100}, byte{150},
                                     byte{200}, byte{100}, byte{150}, byte{200}};
    constexpr frame_info frame_info{2, 1, 8, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::sample);
    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    assert_expect_exception(jpegls_errc::invalid_argument_stride,
                            [&encoder, &source] { ignore = encoder.encode(source, 5); });
}

TEST(jpegls_encoder_test, encode_1_component_4_bit_with_high_bits_set)
{
    const vector source(size_t{512} * 512, byte{0xFF});
    constexpr frame_info frame_info{512, 512, 4, 1};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    const vector expected(size_t{512} * 512, byte{15});
    test_by_decoding(destination, frame_info, expected.data(), expected.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, encode_1_component_12_bit_with_high_bits_set)
{
    const vector source(size_t{512} * 512 * 2, byte{0xFF});
    constexpr frame_info frame_info{512, 512, 12, 1};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    const vector<uint16_t> expected(size_t{512} * 512, 4095);
    test_by_decoding(destination, frame_info, expected.data(), expected.size() * sizeof(uint16_t), interleave_mode::none);
}

TEST(jpegls_encoder_test, encode_3_components_6_bit_with_high_bits_set_interleave_mode_sample)
{
    const vector source(size_t{512} * 512 * 3, byte{0xFF});
    constexpr frame_info frame_info{512, 512, 6, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::sample);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    const vector expected(size_t{512} * 512 * 3, byte{63});
    test_by_decoding(destination, frame_info, expected.data(), expected.size(), interleave_mode::sample);
}

TEST(jpegls_encoder_test, encode_3_components_6_bit_with_high_bits_set_interleave_mode_line)
{
    const vector source(size_t{512} * 512 * 3, byte{0xFF});
    constexpr frame_info frame_info{512, 512, 6, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::line);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    const vector expected(size_t{512} * 512 * 3, byte{63});
    test_by_decoding(destination, frame_info, expected.data(), expected.size(), interleave_mode::line);
}

TEST(jpegls_encoder_test, encode_3_components_10_bit_with_high_bits_set_interleave_mode_sample)
{
    const vector source(size_t{512} * 512 * 2 * 3, byte{0xFF});
    constexpr frame_info frame_info{512, 512, 10, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::sample);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    const vector<uint16_t> expected(size_t{512} * 512 * 3, 1023);
    test_by_decoding(destination, frame_info, expected.data(), expected.size() * 2, interleave_mode::sample);
}

TEST(jpegls_encoder_test, encode_3_components_10_bit_with_high_bits_set_interleave_mode_line)
{
    const vector source(size_t{512} * 512 * 2 * 3, byte{0xFF});
    constexpr frame_info frame_info{512, 512, 10, 3};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::line);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    const vector<uint16_t> expected(size_t{512} * 512 * 3, 1023);
    test_by_decoding(destination, frame_info, expected.data(), expected.size() * 2, interleave_mode::line);
}

TEST(jpegls_encoder_test, encode_4_components_5_bit_with_high_bits_set_interleave_mode_line)
{
    const vector source(size_t{512} * 512 * 4, byte{0xFF});
    constexpr frame_info frame_info{512, 512, 5, 4};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::line);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    const vector expected(size_t{512} * 512 * 4, byte{31});
    test_by_decoding(destination, frame_info, expected.data(), expected.size(), interleave_mode::line);
}

TEST(jpegls_encoder_test, encode_4_components_7_bit_with_high_bits_set_interleave_mode_sample)
{
    const vector source(size_t{512} * 512 * 4, byte{0xFF});
    constexpr frame_info frame_info{512, 512, 7, 4};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::sample);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    const vector expected(size_t{512} * 512 * 4, byte{127});
    test_by_decoding(destination, frame_info, expected.data(), expected.size(), interleave_mode::sample);
}

TEST(jpegls_encoder_test, encode_4_components_11_bit_with_high_bits_set_interleave_mode_line)
{
    const vector source(size_t{512} * 512 * 2 * 4, byte{0xFF});
    constexpr frame_info frame_info{512, 512, 11, 4};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::line);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    const vector<uint16_t> expected(size_t{512} * 512 * 4, 2047);
    test_by_decoding(destination, frame_info, expected.data(), expected.size() * 2, interleave_mode::line);
}

TEST(jpegls_encoder_test, encode_4_components_13_bit_with_high_bits_set_interleave_mode_sample)
{
    const vector source(size_t{512} * 512 * 2 * 4, byte{0xFF});
    constexpr frame_info frame_info{512, 512, 13, 4};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).interleave_mode(interleave_mode::sample);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    const vector<uint16_t> expected(size_t{512} * 512 * 4, 8191);
    test_by_decoding(destination, frame_info, expected.data(), expected.size() * 2, interleave_mode::sample);
}

TEST(jpegls_encoder_test, rewind)
{
    constexpr array source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    constexpr frame_info frame_info{3, 1, 16, 1};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written1{encoder.encode(source)};
    destination.resize(bytes_written1);

    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode::none);

    const vector destination_backup(destination);

    encoder.rewind();
    const size_t bytes_written2{encoder.encode(source)};

    EXPECT_EQ(bytes_written1, bytes_written2);
    ASSERT_TRUE(destination_backup == destination);
}

TEST(jpegls_encoder_test, rewind_before_destination)
{
    constexpr array source{byte{0}, byte{1}, byte{2}, byte{3}, byte{4}, byte{5}};
    constexpr frame_info frame_info{3, 1, 16, 1};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.rewind();
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, encode_image_odd_size)
{
    constexpr frame_info frame_info{512, 512, 8, 1};
    const vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    const auto destination{jpegls_encoder::encode(source, frame_info)};

    EXPECT_EQ(size_t{99}, destination.size());
    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, encode_image_odd_size_forced_even)
{
    constexpr frame_info frame_info{512, 512, 8, 1};
    const vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    const auto destination{
        jpegls_encoder::encode(source, frame_info, interleave_mode::none, encoding_options::even_destination_size)};

    EXPECT_EQ(size_t{100}, destination.size());
    test_by_decoding(destination, frame_info, source.data(), source.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, encode_image_forced_version_comment)
{
    constexpr frame_info frame_info{512, 512, 8, 1};
    const vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    const auto encoded_source{
        jpegls_encoder::encode(source, frame_info, interleave_mode::none, encoding_options::include_version_number)};

    jpegls_decoder decoder;
    decoder.source(encoded_source);

    const char* actual_data{};
    size_t actual_size{};
    decoder.at_comment([&actual_data, &actual_size](const void* data, const size_t size) noexcept {
        actual_data = static_cast<const char*>(data);
        actual_size = size;
    });

    decoder.read_header();

    const std::string expected{"charls "s + charls_get_version_string()};

    EXPECT_EQ(expected.size() + 1, actual_size);
    ASSERT_TRUE(memcmp(expected.data(), actual_data, actual_size) == 0);
}

TEST(jpegls_encoder_test, encode_image_include_pc_parameters_jai)
{
    constexpr frame_info frame_info{1, 1, 16, 1};
    const vector<uint16_t> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination).encoding_options(encoding_options::include_pc_parameters_jai);

    const size_t bytes_written{encoder.encode(source)};
    destination.resize(bytes_written);

    EXPECT_EQ(size_t{43}, bytes_written);

    EXPECT_EQ(byte{0xFF}, destination[15]);
    EXPECT_EQ(static_cast<byte>(jpeg_marker_code::jpegls_preset_parameters), destination[16]);

    // Segment size.
    EXPECT_EQ(byte{}, destination[17]);
    EXPECT_EQ(byte{13}, destination[18]);

    // Parameter ID.
    EXPECT_EQ(byte{0x1}, destination[19]);

    // MaximumSampleValue
    EXPECT_EQ(byte{255}, destination[20]);
    EXPECT_EQ(byte{255}, destination[21]);

    constexpr thresholds expected{compute_defaults_using_reference_implementation(std::numeric_limits<uint16_t>::max(), 0)};

    const int32_t threshold1{to_integer<int32_t>(destination[22]) << 8 | to_integer<int32_t>(destination[23])};
    EXPECT_EQ(expected.t1, threshold1);

    const int32_t threshold2{to_integer<int32_t>(destination[24]) << 8 | to_integer<int32_t>(destination[25])};
    EXPECT_EQ(expected.t2, threshold2);

    const int32_t threshold3{to_integer<int32_t>(destination[26]) << 8 | to_integer<int32_t>(destination[27])};
    EXPECT_EQ(expected.t3, threshold3);

    const int32_t reset{to_integer<int32_t>(destination[28] << 8) | to_integer<int32_t>(destination[29])};
    EXPECT_EQ(expected.reset, reset);
}

TEST(jpegls_encoder_test, encode_image_with_include_pc_parameters_jai_not_set)
{
    constexpr frame_info frame_info{1, 1, 16, 1};
    const vector<uint16_t> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);
    encoder.encoding_options(encoding_options::none);

    const size_t bytes_written{encoder.encode(source)};

    EXPECT_EQ(size_t{28}, bytes_written);
}

TEST(jpegls_encoder_test, set_invalid_encode_options_throws)
{
    jpegls_encoder encoder;

    assert_expect_exception(jpegls_errc::invalid_argument_encoding_options,
                            [&encoder] { encoder.encoding_options(static_cast<encoding_options>(8)); });
}

TEST(jpegls_encoder_test, large_image_contains_lse_for_oversize_image_dimension)
{
    constexpr frame_info frame_info{numeric_limits<uint16_t>::max() + 1U, 1, 16, 1};
    const vector<uint16_t> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    EXPECT_EQ(size_t{46}, bytes_written);

    destination.resize(bytes_written);
    const auto it{find_first_lse_segment(destination.cbegin(), destination.cend())};
    ASSERT_TRUE(it != destination.cend());
}

TEST(jpegls_encoder_test, encode_oversized_image)
{
    constexpr frame_info frame_info{numeric_limits<uint16_t>::max() + 1U, 1, 8, 1};
    const vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    const auto encoded_source{jpegls_encoder::encode(source, frame_info)};

    test_by_decoding(encoded_source, frame_info, source.data(), source.size(), interleave_mode::none);
}

TEST(jpegls_encoder_test, image_contains_no_preset_coding_parameters_by_default)
{
    constexpr frame_info frame_info{512, 512, 8, 1};
    const vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    EXPECT_EQ(size_t{99}, bytes_written);

    destination.resize(bytes_written);
    const auto it{find_first_lse_segment(destination.cbegin(), destination.cend())};
    ASSERT_TRUE(it == destination.cend());
}

TEST(jpegls_encoder_test, image_contains_no_preset_coding_parameters_if_configured_pc_is_default)
{
    constexpr frame_info frame_info{512, 512, 8, 1};
    const vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).preset_coding_parameters({255, 3, 7, 21, 64});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    EXPECT_EQ(size_t{99}, bytes_written);

    destination.resize(bytes_written);
    const auto it{find_first_lse_segment(destination.cbegin(), destination.cend())};
    ASSERT_TRUE(it == destination.cend());
}

TEST(jpegls_encoder_test, image_contains_preset_coding_parameters_if_configured_pc_is_non_default)
{
    constexpr frame_info frame_info{512, 512, 8, 1};
    const vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).preset_coding_parameters({255, 3, 7, 21, 65});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    EXPECT_EQ(size_t{114}, bytes_written);

    destination.resize(bytes_written);
    const auto it{find_first_lse_segment(destination.cbegin(), destination.cend())};
    ASSERT_FALSE(it == destination.cend());
}

TEST(jpegls_encoder_test, image_contains_preset_coding_parameters_if_configured_pc_has_diff_max_value)
{
    constexpr frame_info frame_info{512, 512, 8, 1};
    const vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);

    jpegls_encoder encoder;
    encoder.frame_info(frame_info).preset_coding_parameters({100, 0, 0, 0, 0});

    vector<byte> destination(encoder.estimated_destination_size());
    encoder.destination(destination);

    const size_t bytes_written{encoder.encode(source)};
    EXPECT_EQ(size_t{114}, bytes_written);

    destination.resize(bytes_written);
    const auto it{find_first_lse_segment(destination.cbegin(), destination.cend())};
    ASSERT_FALSE(it == destination.cend());
}

TEST(jpegls_encoder_test, encode_to_buffer_with_uint16_size_works)
{
    // These are compile time checks to detect issues with overloads that have similar conversions.
    constexpr frame_info frame_info{100, 100, 8, 1};

    jpegls_encoder encoder;
    encoder.frame_info(frame_info);

    vector<byte> destination(encoder.estimated_destination_size());

    void* data1{destination.data()};
    const auto size1{static_cast<uint16_t>(destination.size())};
    encoder.destination(data1, size1);

    vector<byte> source(static_cast<size_t>(frame_info.width) * frame_info.height);
    void* data2{source.data()};
    const auto size2{static_cast<uint16_t>(source.size())};

    // Set 1 value to prevent complains about const (check for null to prevent warning in GCC13/14)
    if (auto* p{static_cast<uint8_t*>(data2)}; p)
    {
        *p = 7;

        // size2 is not a perfect match and needs a conversion.
        ignore = encoder.encode(data2, size2);
    }
}

TEST(jpegls_encoder_test, encode_non_8_or_16_bit_with_color_transformation_throws)
{
    constexpr frame_info frame_info{2, 1, 10, 3};
    jpegls_encoder encoder;

    vector<byte> destination(40);
    encoder.destination(destination)
        .frame_info(frame_info)
        .color_transformation(color_transformation::hp3)
        .interleave_mode(interleave_mode::sample);
    const vector<byte> source(20);
    assert_expect_exception(jpegls_errc::invalid_argument_color_transformation,
                            [&encoder, &source] { ignore = encoder.encode(source); });
}

TEST(jpegls_encoder_test, encode_non_3_components_with_color_transformations_throws)
{
    constexpr frame_info frame_info{2, 1, 8, 4};
    jpegls_encoder encoder;

    vector<byte> destination(40);
    encoder.destination(destination)
        .frame_info(frame_info)
        .color_transformation(color_transformation::hp3)
        .interleave_mode(interleave_mode::sample);
    const vector<byte> source(20);
    assert_expect_exception(jpegls_errc::invalid_argument_color_transformation,
                            [&encoder, &source] { ignore = encoder.encode(source); });
}

TEST(jpegls_encoder_test, encode_lossy_with_color_transformations_throws)
{
    constexpr frame_info frame_info{2, 1, 8, 3};
    jpegls_encoder encoder;

    vector<byte> destination(40);
    encoder.destination(destination)
        .frame_info(frame_info)
        .color_transformation(color_transformation::hp1)
        .interleave_mode(interleave_mode::sample)
        .near_lossless(1);
    const vector<byte> source(20);
    assert_expect_exception(jpegls_errc::invalid_argument_color_transformation,
                            [&encoder, &source] { ignore = encoder.encode(source); });
}

TEST(jpegls_encoder_test, encode_planar_with_color_transformations_throws)
{
    constexpr frame_info frame_info{2, 1, 8, 3};
    jpegls_encoder encoder;

    vector<byte> destination(40);
    encoder.destination(destination).frame_info(frame_info).color_transformation(color_transformation::hp2);
    const vector<byte> source(20);
    assert_expect_exception(jpegls_errc::invalid_argument_color_transformation,
                            [&encoder, &source] { ignore = encoder.encode(source); });
}

} // namespace charls::test

#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif
