// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "stick.h"

#include <doctest/doctest.h>

using namespace eclipse::platform;

TEST_CASE("A stick at rest gives exactly 0")
{
    for (const StickPosition& raw : {StickPosition{0.0f, 0.0f}, StickPosition{0.08f, -0.05f},
                                     StickPosition{-0.19f, 0.0f}, StickPosition{0.13f, 0.13f}}) {
        const StickPosition stick = applyDeadZone(raw);
        CHECK(stick.x == 0.0f);
        CHECK(stick.y == 0.0f);
    }
}

TEST_CASE("A stick pushed all the way gives 1, even if it stops a little early")
{
    CHECK(applyDeadZone({1.0f, 0.0f}).x == 1.0f);
    CHECK(applyDeadZone({0.0f, -1.0f}).y == -1.0f);
    CHECK(applyDeadZone({-0.96f, 0.0f}).x == -1.0f);
}

TEST_CASE("A stick starts slowly at the edge of the dead zone")
{
    const float edge = applyDeadZone({0.21f, 0.0f}).x;
    CHECK(edge > 0.0f);
    CHECK(edge < 0.02f);

    // Halfway between the dead zone and a full push
    CHECK(applyDeadZone({0.575f, 0.0f}).x == doctest::Approx(0.5f));
}

TEST_CASE("A diagonal push keeps its direction and does not go past 1")
{
    const StickPosition corner = applyDeadZone({1.0f, 1.0f}); // some sticks reach the corners
    CHECK(corner.x == corner.y);
    CHECK(corner.x == doctest::Approx(0.7071f));

    // A small sideways part still counts while the stick is pushed forward
    CHECK(applyDeadZone({0.1f, 0.9f}).x > 0.0f);
}
