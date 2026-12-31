// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/terminal.h>

#include <doctest/doctest.h>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

using namespace eclipse::platform;

TEST_CASE("The terminal uses UTF-8 for a while, and then its old setting again")
{
    const UINT before = GetConsoleOutputCP();
    if (before == 0) {
        MESSAGE("Skipped, because there is no terminal");
        return;
    }

    constexpr UINT kOldEncoding = 437; // the one that Windows uses in the USA
    REQUIRE(SetConsoleOutputCP(kOldEncoding));
    {
        const Utf8Terminal utf8;
        CHECK(GetConsoleOutputCP() == CP_UTF8);
    }
    CHECK(GetConsoleOutputCP() == kOldEncoding);

    SetConsoleOutputCP(before);
}
#endif
