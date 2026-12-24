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
