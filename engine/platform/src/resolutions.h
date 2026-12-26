#pragma once

#include <eclipse/platform/window.h>

#include <algorithm>
#include <tuple>
#include <vector>

namespace eclipse::platform {

    // Sorts by width, then by height, smallest first and removes duplicates
    inline std::vector<Size> sortedWithoutDuplicates(std::vector<Size> sizes)
    {
        std::sort(sizes.begin(), sizes.end(), [](Size a, Size b) {
            return std::tie(a.width, a.height) < std::tie(b.width, b.height);
        });

        // unique() moves the duplicates to the end, and erase() removes them
        sizes.erase(std::unique(sizes.begin(), sizes.end()), sizes.end());
        return sizes;
    }
} // namespace eclipse::platform