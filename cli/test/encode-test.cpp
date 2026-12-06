// SPDX-FileCopyrightText: © 2019 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include <include/charls/charls.hpp>

#include "cli/src/encode.hpp"
#include "cli/src/utility.hpp"

namespace charls::cli::test {

TEST(encode_test, encode_pgm)
{
    encode_netpbm("data/tulips-gray-8bit-512-512.pgm", "data/tulips-gray-8bit-512-512-test-cli.jls", 0, 0, 0);

    auto buffer = read_file("data/tulips-gray-8bit-512-512-test-cli.jls");

    jpegls_decoder decoder(buffer, true);
    ASSERT_EQ(decoder.get_interleave_mode(), interleave_mode::none);
    ASSERT_EQ(decoder.get_near_lossless(), 0);
    ASSERT_EQ(decoder.color_transformation(), color_transformation::none);
}

} // namespace charls::cli::test
