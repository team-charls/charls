// SPDX-FileCopyrightText: © 2019 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "../src/jpegls_preset_coding_parameters.hpp"
#include "../src/utility.hpp"

#include "charls/charls.hpp"
#include "support/portable_anymap_file.hpp"

#include <random>

using namespace charls::support;
using std::array;
using std::byte;
using std::mt19937;
using std::uniform_int_distribution;
using std::vector;

namespace charls::test {

namespace {

void triplet_to_planar(vector<byte>& triplet_buffer, const uint32_t width, const uint32_t height)
{
    vector<byte> planar_buffer(triplet_buffer.size());

    const size_t byte_count{static_cast<size_t>(width) * height};
    for (size_t index{}; index != byte_count; index++)
    {
        planar_buffer[index] = triplet_buffer[index * 3 + 0];
        planar_buffer[index + 1 * byte_count] = triplet_buffer[index * 3 + 1];
        planar_buffer[index + 2 * byte_count] = triplet_buffer[index * 3 + 2];
    }
    swap(triplet_buffer, planar_buffer);
}

[[nodiscard]]
portable_anymap_file read_anymap_reference_file(const char* filename, const interleave_mode interleave_mode)
{
    portable_anymap_file reference_file{filename};

    if (interleave_mode == interleave_mode::none && reference_file.component_count() == 3)
    {
        triplet_to_planar(reference_file.image_data(), static_cast<uint32_t>(reference_file.width()),
                          static_cast<uint32_t>(reference_file.height()));
    }

    return reference_file;
}

void check_output(const byte* source, const size_t source_size, const byte* destination, const jpegls_decoder& decoder,
                  const int component_count, const size_t component_size)
{
    for (int component = 0; component < component_count; ++component)
    {
        const byte* component_destination = destination + component_size * component;

        if (const int near_lossless = decoder.get_near_lossless(component); near_lossless == 0)
        {
            for (size_t i{}; i != source_size; ++i)
            {
                if (source[i] != component_destination[i])
                {
                    EXPECT_EQ(source[i], component_destination[i]);
                    break;
                }
            }
        }
        else
        {
            for (size_t i{}; i != source_size; ++i)
            {
                if (abs(static_cast<uint8_t>(source[i]) - static_cast<uint8_t>(component_destination[i])) > near_lossless)
                {
                    EXPECT_TRUE(abs(static_cast<uint8_t>(source[i]) - static_cast<uint8_t>(component_destination[i])) <=
                                near_lossless);
                    break;
                }
            }
        }
    }
}

void test_by_decoding(const vector<byte>& encoded_data, const frame_info& reference_frame_info,
                      const std::vector<byte>& reference_source, const interleave_mode interleave_mode,
                      const color_transformation color_transformation)
{
    jpegls_decoder decoder;
    decoder.source(encoded_data);
    decoder.read_header();

    const auto& frame_info{decoder.frame_info()};
    EXPECT_EQ(reference_frame_info.width, frame_info.width);
    EXPECT_EQ(reference_frame_info.height, frame_info.height);
    EXPECT_EQ(reference_frame_info.bits_per_sample, frame_info.bits_per_sample);
    EXPECT_EQ(reference_frame_info.component_count, frame_info.component_count);
    EXPECT_TRUE(interleave_mode == decoder.get_interleave_mode());
    EXPECT_TRUE(color_transformation == decoder.color_transformation());

    vector<byte> destination(decoder.get_destination_size());
    decoder.decode(destination);

    ASSERT_EQ(destination.size(), reference_source.size());

    if (decoder.get_near_lossless() == 0)
    {
        for (size_t i{}; i != reference_source.size(); ++i)
        {
            if (destination[i] != reference_source[i])
            {
                EXPECT_EQ(destination[i], reference_source[i]);
                break;
            }
        }
    }
}

void encode(const frame_info& frame_info, const std::vector<byte>& source, const size_t expected_size,
            const interleave_mode interleave_mode,
            const color_transformation color_transformation = color_transformation::none,
            const std::int32_t near_lossless = 0, const jpegls_pc_parameters& pc_parameters = {})
{
    jpegls_encoder encoder;
    encoder.frame_info(frame_info)
        .interleave_mode(interleave_mode)
        .color_transformation(color_transformation)
        .near_lossless(near_lossless);

    if (!are_equal(pc_parameters, {}))
    {
        encoder.preset_coding_parameters(pc_parameters);
    }

    vector<byte> encoded_data(encoder.estimated_destination_size());
    encoder.destination(encoded_data);

    const size_t bytes_written{encoder.encode(source)};
    if (expected_size != 0)
    {
        EXPECT_EQ(expected_size, bytes_written);
    }

    encoded_data.resize(bytes_written);
    test_by_decoding(encoded_data, frame_info, source, interleave_mode, color_transformation);
}

void encode(const char* filename, const size_t expected_size, const interleave_mode interleave_mode = interleave_mode::none,
            const color_transformation color_transformation = color_transformation::none,
            const std::int32_t near_lossless = 0, const jpegls_pc_parameters& pc_parameters = {})
{
    const portable_anymap_file reference_file{read_anymap_reference_file(filename, interleave_mode)};

    encode({static_cast<uint32_t>(reference_file.width()), static_cast<uint32_t>(reference_file.height()),
            reference_file.bits_per_sample(), reference_file.component_count()},
           reference_file.image_data(), expected_size, interleave_mode, color_transformation, near_lossless, pc_parameters);
}

vector<byte> create_8_bit_buffer_with_noise(const size_t length, const size_t bit_count, const unsigned int seed)
{
    const auto max_value{(1U << bit_count) - 1U};
    mt19937 generator(seed);
    uniform_int_distribution<uint32_t> distribution(0, max_value);

    vector<byte> buffer(length);
    for (auto& pixel_value : buffer)
    {
        pixel_value = static_cast<byte>(distribution(generator));
    }

    return buffer;
}

vector<byte> create_16_bit_buffer_with_noise(const size_t length, const size_t bit_count, const unsigned int seed)
{
    const auto max_value{static_cast<uint16_t>((1U << bit_count) - 1U)};
    mt19937 generator(seed);
    uniform_int_distribution<uint16_t> distribution{0, max_value};

    const size_t byte_length{length * 2};
    vector<byte> buffer(byte_length);
    for (size_t i{}; i < byte_length; i = i + 2)
    {
        const uint16_t value{distribution(generator)};

        if constexpr (endian::native == endian::little)
        {
            buffer[i] = static_cast<byte>(value);
            buffer[i + 1] = static_cast<byte>(value >> 8);
        }
        else
        {
            buffer[i] = static_cast<byte>(value >> 8);
            buffer[i + 1] = static_cast<byte>(value);
        }
    }

    return buffer;
}

template<size_t Size>
vector<byte> to_bytes(const array<uint16_t, Size>& samples)
{
    const auto* first{reinterpret_cast<const byte*>(samples.data())};
    return {first, first + sizeof(samples)};
}

} // namespace

TEST(encode_test, encode_monochrome_2_bit_lossless)
{
    encode("data/2bit_parrot_150x200.pgm", 2866);
}

TEST(encode_test, encode_monochrome_4_bit_lossless)
{
    encode("data/4bit-monochrome.pgm", 1596);
}

TEST(encode_test, encode_monochrome_12_bit_lossless)
{
    encode("data/test16.pgm", 60077);
}

TEST(encode_test, encode_monochrome_12_bit_lossless_lossy)
{
    encode("data/test16.pgm", 49889, interleave_mode::none, color_transformation::none, 1);
}

TEST(encode_test, encode_monochrome_16_bit_lossless)
{
    encode("data/16-bit-640-480-many-dots.pgm", 4138);
}

TEST(encode_test, encode_2_components_7_bit_interleave_none)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}, byte{70}, byte{80}};
    encode({2, 2, 7, 2}, {data.cbegin(), data.cend()}, 58, interleave_mode::none);
}

TEST(encode_test, encode_2_components_7_bit_interleave_line)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}, byte{70}, byte{80}};
    encode({2, 2, 7, 2}, {data.cbegin(), data.cend()}, 47, interleave_mode::line);
}

TEST(encode_test, encode_2_components_7_bit_interleave_sample)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}, byte{70}, byte{80}};
    encode({2, 2, 7, 2}, {data.cbegin(), data.cend()}, 47, interleave_mode::sample);
}

TEST(encode_test, encode_2_components_8_bit_interleave_none)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}, byte{70}, byte{80}};
    encode({2, 2, 8, 2}, {data.cbegin(), data.cend()}, 53, interleave_mode::none);
}

TEST(encode_test, encode_2_components_8_bit_interleave_line)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}, byte{70}, byte{80}};
    encode({2, 2, 8, 2}, {data.cbegin(), data.cend()}, 43, interleave_mode::line);
}

TEST(encode_test, encode_2_components_8_bit_interleave_sample)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}, byte{70}, byte{80}};
    encode({2, 2, 8, 2}, {data.cbegin(), data.cend()}, 43, interleave_mode::sample);
}

TEST(encode_test, encode_2_components_8_bit_interleave_sample_run_mode)
{
    constexpr array data{byte{10}, byte{10}, byte{10}, byte{10}, byte{10}, byte{10}, byte{10}, byte{10}};
    encode({2, 2, 8, 2}, {data.cbegin(), data.cend()}, 36, interleave_mode::sample);
}

TEST(encode_test, encode_2_components_10_bit_interleave_sample)
{
    constexpr array<uint16_t, 8> samples{0x010A, 0x0114, 0x011E, 0x0128, 0x0132, 0x013C, 0x0146, 0x0150};
    const auto* first{reinterpret_cast<const byte*>(samples.data())};

    encode({2, 2, 10, 2}, {first, first + sizeof(samples)}, 45, interleave_mode::sample);
}

TEST(encode_test, encode_2_components_12_bit_interleave_sample)
{
    constexpr array<uint16_t, 8> samples{0x010A, 0x0114, 0x011E, 0x0128, 0x0132, 0x013C, 0x0146, 0x0150};
    const auto* first{reinterpret_cast<const byte*>(samples.data())};

    encode({2, 2, 12, 2}, {first, first + sizeof(samples)}, 41, interleave_mode::sample);
}

TEST(encode_test, encode_2_components_15_bit_interleave_none)
{
    constexpr array<uint16_t, 8> samples{0x010A, 0x0114, 0x011E, 0x0128, 0x0132, 0x013C, 0x0146, 0x0150};
    const auto* first{reinterpret_cast<const byte*>(samples.data())};

    encode({2, 2, 15, 2}, {first, first + sizeof(samples)}, 52, interleave_mode::none);
}

TEST(encode_test, encode_2_components_15_bit_interleave_line)
{
    constexpr array<uint16_t, 8> samples{0x010A, 0x0114, 0x011E, 0x0128, 0x0132, 0x013C, 0x0146, 0x0150};
    const auto* first{reinterpret_cast<const byte*>(samples.data())};

    encode({2, 2, 15, 2}, {first, first + sizeof(samples)}, 43, interleave_mode::line);
}

TEST(encode_test, encode_2_components_15_bit_interleave_sample)
{
    constexpr array<uint16_t, 8> samples{0x010A, 0x0114, 0x011E, 0x0128, 0x0132, 0x013C, 0x0146, 0x0150};
    const auto* first{reinterpret_cast<const byte*>(samples.data())};

    encode({2, 2, 15, 2}, {first, first + sizeof(samples)}, 43, interleave_mode::sample);
}

TEST(encode_test, encode_2_components_16_bit_interleave_none)
{
    constexpr array<uint16_t, 8> samples{0x010A, 0x0114, 0x011E, 0x0128, 0x0132, 0x013C, 0x0146, 0x0150};
    const auto* first{reinterpret_cast<const byte*>(samples.data())};

    encode({2, 2, 16, 2}, {first, first + sizeof(samples)}, 52, interleave_mode::none);
}

TEST(encode_test, encode_2_components_16_bit_interleave_line)
{
    constexpr array<uint16_t, 8> samples{0x010A, 0x0114, 0x011E, 0x0128, 0x0132, 0x013C, 0x0146, 0x0150};
    const auto* first{reinterpret_cast<const byte*>(samples.data())};

    encode({2, 2, 16, 2}, {first, first + sizeof(samples)}, 44, interleave_mode::line);
}

TEST(encode_test, encode_2_components_16_bit_interleave_sample)
{
    constexpr array<uint16_t, 8> samples{0x010A, 0x0114, 0x011E, 0x0128, 0x0132, 0x013C, 0x0146, 0x0150};
    const auto* first{reinterpret_cast<const byte*>(samples.data())};

    encode({2, 2, 16, 2}, {first, first + sizeof(samples)}, 44, interleave_mode::sample);
}

TEST(encode_test, encode_color_8_bit_interleave_none_lossless)
{
    encode("data/test8.ppm", 102248);
}

TEST(encode_test, encode_color_8_bit_interleave_line_lossless)
{
    encode("data/test8.ppm", 100615, interleave_mode::line);
}

TEST(encode_test, encode_color_8_bit_interleave_sample_lossless)
{
    encode("data/test8.ppm", 99734, interleave_mode::sample);
}

TEST(encode_test, encode_color_8_bit_interleave_line_hp1)
{
    encode("data/test8.ppm", 91617, interleave_mode::line, color_transformation::hp1);
}

TEST(encode_test, encode_color_8_bit_interleave_sample_hp1)
{
    encode("data/test8.ppm", 91463, interleave_mode::sample, color_transformation::hp1);
}

TEST(encode_test, encode_color_8_bit_interleave_line_hp2)
{
    encode("data/test8.ppm", 91693, interleave_mode::line, color_transformation::hp2);
}

TEST(encode_test, encode_color_8_bit_interleave_sample_hp2)
{
    encode("data/test8.ppm", 91457, interleave_mode::sample, color_transformation::hp2);
}

TEST(encode_test, encode_color_8_bit_interleave_line_hp3)
{
    encode("data/test8.ppm", 91993, interleave_mode::line, color_transformation::hp3);
}

TEST(encode_test, encode_color_8_bit_interleave_sample_hp3)
{
    encode("data/test8.ppm", 91862, interleave_mode::sample, color_transformation::hp3);
}

TEST(encode_test, encode_monochrome_16_bit_interleave_none_custom_reset)
{
    jpegls_pc_parameters pc_parameters{0, 0, 0, 0, 256};
    encode("data/test16.pgm", 60614, interleave_mode::none, color_transformation::none, 0, pc_parameters);
}

TEST(encode_test, encode_monochrome_16_bit_interleave_none)
{
    constexpr array<uint16_t, 4> samples{0x0A00, 0x1400, 0x1E00, 0x2800};
    encode({2, 2, 16, 1}, to_bytes(samples), 36, interleave_mode::none);
}

TEST(encode_test, encode_color_16_bit_interleave_none)
{
    constexpr array<uint16_t, 3> samples{0x140A, 0x281E, 0x3C32};
    encode({1, 1, 16, 3}, to_bytes(samples), 66, interleave_mode::none);
}

TEST(encode_test, encode_color_16_bit_interleave_line)
{
    constexpr array<uint16_t, 3> samples{0x140A, 0x281E, 0x3C32};
    encode({1, 1, 16, 3}, to_bytes(samples), 45, interleave_mode::line);
}

TEST(encode_test, encode_color_16_bit_interleave_sample)
{
    constexpr array<uint16_t, 12> samples{0,      0,      0,       // row 0, pixel 0
                                          0,      0,      0,       // row 0, pixel 1
                                          0x0A01, 0x1401, 0x1E01,  // row 1, pixel 0
                                          0x2801, 0x3201, 0x3C01}; // row 1, pixel 1

    encode({2, 2, 16, 3}, to_bytes(samples), 51, interleave_mode::sample);
}

TEST(encode_test, encode_color_16_bit_interleave_line_hp1)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}};
    encode({1, 1, 16, 3}, {data.cbegin(), data.cend()}, 59, interleave_mode::line, color_transformation::hp1);
}

TEST(encode_test, encode_color_16_bit_interleave_sample_hp1)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}};
    encode({1, 1, 16, 3}, {data.cbegin(), data.cend()}, 59, interleave_mode::sample, color_transformation::hp1);
}

TEST(encode_test, encode_color_16_bit_interleave_line_hp2)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}};
    encode({1, 1, 16, 3}, {data.cbegin(), data.cend()}, 59, interleave_mode::line, color_transformation::hp2);
}

TEST(encode_test, encode_color_16_bit_interleave_sample_hp2)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}};
    encode({1, 1, 16, 3}, {data.cbegin(), data.cend()}, 59, interleave_mode::sample, color_transformation::hp2);
}

TEST(encode_test, encode_color_16_bit_interleave_line_hp3)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}};
    encode({1, 1, 16, 3}, {data.cbegin(), data.cend()}, 55, interleave_mode::line, color_transformation::hp3);
}

TEST(encode_test, encode_color_16_bit_interleave_sample_hp3)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}, byte{50}, byte{60}};
    encode({1, 1, 16, 3}, {data.cbegin(), data.cend()}, 55, interleave_mode::sample, color_transformation::hp3);
}

TEST(encode_test, encode_4_components_8_bit_interleave_none)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}};
    encode({1, 1, 8, 4}, {data.cbegin(), data.cend()}, 75, interleave_mode::none);
}

TEST(encode_test, encode_4_components_8_bit_interleave_line)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}};
    encode({1, 1, 8, 4}, {data.cbegin(), data.cend()}, 47, interleave_mode::line);
}

TEST(encode_test, encode_4_components_8_bit_interleave_sample)
{
    constexpr array data{byte{10}, byte{20}, byte{30}, byte{40}};
    encode({1, 1, 8, 4}, {data.cbegin(), data.cend()}, 47, interleave_mode::sample);
}

TEST(encode_test, encode_4_components_8_bit_interleave_sample_run_mode)
{
    constexpr array data{byte{10}, byte{10}, byte{10}, byte{10}, byte{10}, byte{10}, byte{10}, byte{10}};
    encode({2, 1, 8, 4}, {data.cbegin(), data.cend()}, 47, interleave_mode::sample);
}

TEST(encode_test, encode_4_components_16_bit_interleave_none)
{
    constexpr array<uint16_t, 4> samples{0x140A, 0x281E, 0x3C32, 0x5046};
    encode({1, 1, 16, 4}, to_bytes(samples), 86, interleave_mode::none);
}

TEST(encode_test, encode_4_components_16_bit_interleave_line)
{
    constexpr array<uint16_t, 4> samples{0x140A, 0x281E, 0x3C32, 0x5046};
    encode({1, 1, 16, 4}, to_bytes(samples), 52, interleave_mode::line);
}

TEST(encode_test, encode_4_components_16_bit_interleave_sample)
{
    constexpr array<uint16_t, 16> samples{0,      0,      0,      0,       // row 0, pixel 0
                                          0,      0,      0,      0,       // row 0, pixel 1
                                          0x0A01, 0x1401, 0x1E01, 0x2801,  // row 1, pixel 0
                                          0x3201, 0x3C01, 0x4601, 0x5001}; // row 1, pixel 1

    encode({2, 2, 16, 4}, to_bytes(samples), 61, interleave_mode::sample);
}

TEST(encode_test, encode_with_different_lossless_values)
{
    jpegls_encoder encoder;
    encoder.frame_info({2, 2, 8, 3});

    constexpr array data{byte{24}, byte{23}, byte{22}, byte{21}};

    vector<byte> encoded_data(encoder.estimated_destination_size());
    encoder.destination(encoded_data);

    encoder.near_lossless(0);
    encoder.encode_components(data, 1);
    encoder.near_lossless(2);
    encoder.encode_components(data, 1);
    encoder.near_lossless(10);
    encoder.encode_components(data, 1);

    jpegls_decoder decoder(encoded_data, true);

    vector<byte> destination(decoder.get_destination_size());
    decoder.decode(destination);

    check_output(data.data(), data.size(), destination.data(), decoder, 3,
                 static_cast<size_t>(decoder.frame_info().height) * decoder.frame_info().width);

    EXPECT_EQ(0, decoder.get_near_lossless(0));
    EXPECT_EQ(2, decoder.get_near_lossless(1));
    EXPECT_EQ(10, decoder.get_near_lossless(2));
}

TEST(encode_test, encode_with_different_preset_coding_parameters)
{
    jpegls_encoder encoder;
    encoder.frame_info({2, 2, 8, 3});

    constexpr array data{byte{24}, byte{23}, byte{22}, byte{21}};

    vector<byte> encoded_data(encoder.estimated_destination_size());
    encoder.destination(encoded_data);

    encoder.preset_coding_parameters({});
    encoder.encode_components(data, 1);
    encoder.preset_coding_parameters({25, 10, 20, 22, 64});
    encoder.encode_components(data, 1);
    encoder.preset_coding_parameters({25, 0, 0, 0, 3});
    encoder.encode_components(data, 1);

    jpegls_decoder decoder(encoded_data, true);

    vector<byte> destination(decoder.get_destination_size());
    decoder.decode(destination);

    check_output(data.data(), data.size(), destination.data(), decoder, 3,
                 static_cast<size_t>(decoder.frame_info().height) * decoder.frame_info().width);
}

TEST(encode_test, encode_with_different_interleave_modes_none_first)
{
    jpegls_encoder encoder;
    encoder.frame_info({8, 2, 8, 4});

    constexpr array component0{byte{24}, byte{23}, byte{22}, byte{21}, byte{20}, byte{19}, byte{18}, byte{17},
                               byte{16}, byte{15}, byte{14}, byte{13}, byte{12}, byte{11}, byte{10}, byte{9}};

    constexpr array component_1_and_2_and_3{byte{24}, byte{16}, byte{23}, byte{15}, byte{22}, byte{14}, byte{21}, byte{13},
                                            byte{20}, byte{12}, byte{19}, byte{11}, byte{18}, byte{10}, byte{17}, byte{9},
                                            byte{24}, byte{16}, byte{23}, byte{15}, byte{22}, byte{14}, byte{21}, byte{13},
                                            byte{20}, byte{12}, byte{19}, byte{11}, byte{18}, byte{10}, byte{17}, byte{9},
                                            byte{24}, byte{16}, byte{23}, byte{15}, byte{22}, byte{14}, byte{21}, byte{13},
                                            byte{20}, byte{12}, byte{19}, byte{11}, byte{18}, byte{10}, byte{17}, byte{9}};

    vector<byte> encoded_data(encoder.estimated_destination_size());
    encoder.destination(encoded_data);

    encoder.interleave_mode(interleave_mode::none);
    encoder.encode_components(component0, 1);
    encoder.interleave_mode(interleave_mode::sample);
    encoder.encode_components(component_1_and_2_and_3, 3);

    jpegls_decoder decoder(encoded_data, true);

    vector<byte> destination(decoder.get_destination_size());
    decoder.decode(destination);

    check_output(component0.data(), component0.size(), destination.data(), decoder, 1, size_t{8} * 2);
    check_output(component_1_and_2_and_3.data(), component_1_and_2_and_3.size(), destination.data() + size_t{8} * 2, decoder,
                 1, size_t{8} * 2 * 3);
    EXPECT_EQ(interleave_mode::none, decoder.get_interleave_mode(0));
    EXPECT_EQ(interleave_mode::sample, decoder.get_interleave_mode(1));
    EXPECT_EQ(interleave_mode::sample, decoder.get_interleave_mode(2));
    EXPECT_EQ(interleave_mode::sample, decoder.get_interleave_mode(3));
}

TEST(encode_test, encode_with_different_interleave_modes_sample_first)
{
    jpegls_encoder encoder;
    encoder.frame_info({8, 2, 8, 4});

    constexpr array component_0_and_1_and_2{byte{24}, byte{16}, byte{23}, byte{15}, byte{22}, byte{14}, byte{21}, byte{13},
                                            byte{20}, byte{12}, byte{19}, byte{11}, byte{18}, byte{10}, byte{17}, byte{9},
                                            byte{24}, byte{16}, byte{23}, byte{15}, byte{22}, byte{14}, byte{21}, byte{13},
                                            byte{20}, byte{12}, byte{19}, byte{11}, byte{18}, byte{10}, byte{17}, byte{9},
                                            byte{24}, byte{16}, byte{23}, byte{15}, byte{22}, byte{14}, byte{21}, byte{13},
                                            byte{20}, byte{12}, byte{19}, byte{11}, byte{18}, byte{10}, byte{17}, byte{9}};

    constexpr array component3{byte{24}, byte{23}, byte{22}, byte{21}, byte{20}, byte{19}, byte{18}, byte{17},
                               byte{16}, byte{15}, byte{14}, byte{13}, byte{12}, byte{11}, byte{10}, byte{9}};

    vector<byte> encoded_data(encoder.estimated_destination_size());
    encoder.destination(encoded_data);

    encoder.interleave_mode(interleave_mode::sample);
    encoder.encode_components(component_0_and_1_and_2, 3);
    encoder.interleave_mode(interleave_mode::none);
    encoder.encode_components(component3, 1);

    jpegls_decoder decoder(encoded_data, true);

    vector<byte> destination(decoder.get_destination_size());
    decoder.decode(destination);

    check_output(component_0_and_1_and_2.data(), component_0_and_1_and_2.size(), destination.data(), decoder, 1,
                 size_t{8} * 2 * 3);
    check_output(component3.data(), component3.size(), destination.data() + size_t{8} * 2 * 3, decoder, 1, size_t{8} * 2);
    EXPECT_EQ(interleave_mode::sample, decoder.get_interleave_mode(0));
    EXPECT_EQ(interleave_mode::sample, decoder.get_interleave_mode(1));
    EXPECT_EQ(interleave_mode::sample, decoder.get_interleave_mode(2));
    EXPECT_EQ(interleave_mode::none, decoder.get_interleave_mode(3));
}

TEST(encode_test, encode_8_bit_noise)
{
    for (size_t bit_depth{8}; bit_depth >= 2; --bit_depth)
    {
        const frame_info frame_info{512, 512, static_cast<int32_t>(bit_depth), 1};

        const auto source{
            create_8_bit_buffer_with_noise(static_cast<size_t>(frame_info.width) * frame_info.height, bit_depth, 21344)};

        encode(frame_info, source, 0, interleave_mode::none);
    }
}

TEST(encode_test, encode_16_bit_noise)
{
    for (size_t bit_depth{16}; bit_depth > 8; --bit_depth)
    {
        const frame_info frame_info{512, 512, static_cast<int32_t>(bit_depth), 1};

        const auto source{
            create_16_bit_buffer_with_noise(static_cast<size_t>(frame_info.width) * frame_info.height, bit_depth, 21344)};

        encode(frame_info, source, 0, interleave_mode::none);
    }
}

TEST(encode_test, encode_16_bit_noise_custom_threshold)
{
    for (size_t bit_depth{16}; bit_depth > 8; --bit_depth)
    {
        const frame_info frame_info{512, 512, static_cast<int32_t>(bit_depth), 1};

        const auto source{
            create_16_bit_buffer_with_noise(static_cast<size_t>(frame_info.width) * frame_info.height, bit_depth, 21344)};

        constexpr jpegls_pc_parameters pc_parameters{0, 4, 0, 0, 0};

        encode(frame_info, source, 0, interleave_mode::none, color_transformation::none, 0, pc_parameters);
    }
}

} // namespace charls::test
