// SPDX-FileCopyrightText: © 2010 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp"

#include "utility.hpp"

#include "support/portable_anymap_file.hpp"

#include <ratio>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

using std::byte;
using std::ifstream;
using std::ios;
using std::milli;
using std::ofstream;
using std::runtime_error;
using std::string;
using std::stringstream;
using std::throw_with_nested;
using std::vector;
using std::filesystem::path;
using std::ios_base;
namespace fs = std::filesystem;
using namespace charls::support;

namespace charls::cli {

ofstream open_output_stream(const path& filename)
try
{
    ofstream stream;
    stream.exceptions(ios::eofbit | ios::failbit | ios::badbit);
    stream.open(filename, ios::out | ios::binary);

    return stream;
}
catch (const ios_base::failure&)
{
    throw_with_nested(runtime_error("Failed to open file: " + filename.string()));
}


ifstream open_input_stream(const path& filename)
try
{
    ifstream stream;
    stream.exceptions(ios::eofbit | ios::failbit | ios::badbit);
    stream.open(filename, ios::in | ios::binary);

    return stream;
}
catch (const ios_base::failure&)
{
    throw_with_nested(runtime_error("Failed to open file: " + filename.string()));
}


vector<byte> read_file(const path& filename)
{
    ifstream input{open_input_stream(filename)};

    try
    {
        input.seekg(0, ios::end);
        const auto byte_count_file{static_cast<size_t>(input.tellg())};
        input.seekg(0, ios::beg);

        vector<byte> buffer(byte_count_file);
        read(input, buffer);

        return buffer;
    }
    catch (const ios_base::failure&)
    {
        throw_with_nested(runtime_error("Failed to read from file: " + fs::absolute(filename).string()));
    }
}


void write_file(const path& filename, const void* data, const size_t size)
{
    ofstream output;
    output.exceptions(ios::eofbit | ios::failbit | ios::badbit);
    output.open(filename, ios::out | ios::binary);
    output.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
    output.close(); // close explicitly to get exception on failure.
}

} // namespace charls::cli
