// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/os_info.h>

#include <doctest/doctest.h>

#include <string>

TEST_CASE("osName returns a supported operating system")
{
    const std::string name = eclipse::platform::osName();
    const bool supported = name == "Windows" || name == "Linux";

    CAPTURE(name);
    CHECK(supported);
}
