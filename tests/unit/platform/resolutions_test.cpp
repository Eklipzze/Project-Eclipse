// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "resolutions.h"

#include <doctest/doctest.h>

#include <vector>

using namespace eclipse::platform;

TEST_CASE("Resolutions are sorted by width, then by height, without duplicates")
{
    const std::vector<Size> sizes = sortedWithoutDuplicates(
        {{1920, 1080}, {1280, 800}, {1920, 1080}, {1280, 720}, {800, 600}, {1920, 1080}});

    CHECK(sizes == std::vector<Size>{{800, 600}, {1280, 720}, {1280, 800}, {1920, 1080}});
}

TEST_CASE("An empty list of resolutions stays empty")
{
    CHECK(sortedWithoutDuplicates({}).empty());
}
