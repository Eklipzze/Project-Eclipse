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


TEST_CASE("computerInfo describes this computer")
{
    const eclipse::platform::ComputerInfo computer = eclipse::platform::computerInfo();
    CAPTURE(computer.processor);

    // Every computer that runs our tests tells its name
    REQUIRE_FALSE(computer.processor.empty());
    CHECK(computer.processor != "Unknown processor");
    CHECK(computer.processor.front() != ' ');
    CHECK(computer.processor.back() != ' ');

    CHECK(computer.threads >= 1);
    CHECK(computer.memory >= 1024); // in MiB. Less means the unit is wrong
}
