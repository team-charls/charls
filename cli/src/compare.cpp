// SPDX-FileCopyrightText: © 2026 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#include "pch.hpp" // IWYU pragma: keep

#include "compare.hpp"

#include "utility.hpp"
#include "support/portable_anymap_file.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <vector>

namespace charls::cli {

using std::cout;
using std::ifstream;
using std::ios;
using namespace support;

bool compare_netpbm(const std::filesystem::path& filename1, const std::filesystem::path& filename2)
{
    portable_anymap_file pnm_file1(filename1);
    portable_anymap_file pnm_file2(filename2);

    if (pnm_file1.component_count() != pnm_file2.component_count())
    {
        cout << "Header type " << pnm_file1.component_count() << " is not equal with type " << pnm_file2.component_count() << "\n";
        return false;
    }

    if (pnm_file1.width() != pnm_file2.width())
    {
        cout << "Width " << pnm_file1.width() << " is not equal with width " << pnm_file2.width() << "\n";
        return false;
    }

    if (pnm_file1.height() != pnm_file2.height())
    {
        cout << "Height " << pnm_file1.height() << " is not equal with height " << pnm_file2.height() << "\n";
        return false;
    }

    if (pnm_file1.max_value() != pnm_file2.max_value())
    {
        cout << "max-value " << pnm_file1.max_value() << " is not equal with max-value " << pnm_file2.max_value() << "\n";
        return false;
    }

    if (!std::equal(pnm_file1.image_data().begin(), pnm_file1.image_data().end(), pnm_file2.image_data().begin()))
    {
        cout << "Values of the 2 files are different\n";
        return false;
    }

    cout << "Values of the 2 files are equal\n";
    return true;
}

} // namespace charls::cli
