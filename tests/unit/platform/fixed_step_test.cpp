// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/fixed_step.h>

#include <doctest/doctest.h>

#include <chrono>
#include <cstdint>

using namespace eclipse::platform;
using namespace std::chrono_literals;

TEST_CASE("There are 60 steps per second at any frame rate, even after an hour")
{
    for (const int framesPerSecond : {30, 60, 144}) {
        CAPTURE(framesPerSecond);
        const std::chrono::nanoseconds frame = std::chrono::nanoseconds(1s) / framesPerSecond;
        FixedStep fixedStep;

        std::chrono::nanoseconds time = 0ns;
        std::int64_t steps = 0;
        int mostSteps = 0;
        while (time < 1h) {
            const int now = fixedStep.advance(frame);
            time += frame;
            steps += now;
            mostSteps = now > mostSteps ? now : mostSteps;
        }

        // The frames are rounded to nanoseconds, so the time is not exactly an hour
        CHECK(steps == time.count() * 60 / 1'000'000'000);
        CHECK(mostSteps == (framesPerSecond == 30 ? 2 : 1));
    }
}

TEST_CASE("Time that is too short for a step counts toward the next frame")
{
    FixedStep fixedStep;

    CHECK(fixedStep.advance(10ms) == 0);
    CHECK(fixedStep.advance(10ms) == 1); // 20 ms, and a step is 16.67 ms
    CHECK(fixedStep.advance(10ms) == 0);
    CHECK(fixedStep.advance(10ms) == 1);
}

TEST_CASE("A slow frame gives several steps, but never more than 4")
{
    CHECK(FixedStep().advance(34ms) == 2);
    CHECK(FixedStep().advance(67ms) == 4);
    CHECK(FixedStep().advance(84ms) == 4);
}

TEST_CASE("The frame after a long pause is normal again")
{
    FixedStep fixedStep;

    CHECK(fixedStep.advance(10s) == 4);
    CHECK(fixedStep.advance(17ms) == 1);
    CHECK(fixedStep.advance(17ms) == 1);
}

TEST_CASE("No time, or time that goes backward, gives no steps")
{
    FixedStep fixedStep;
    fixedStep.advance(10ms);

    CHECK(fixedStep.advance(0ns) == 0);
    CHECK(fixedStep.advance(-1h) == 0);
    CHECK(fixedStep.blend() == doctest::Approx(0.6f)); // the 10 ms still count
}

TEST_CASE("The blend goes from 0 to 1 between two steps")
{
    FixedStep fixedStep;
    CHECK(fixedStep.blend() == 0.0f);

    fixedStep.advance(5ms);
    CHECK(fixedStep.blend() == doctest::Approx(0.3f));
    fixedStep.advance(10ms);
    CHECK(fixedStep.blend() == doctest::Approx(0.9f));
    fixedStep.advance(5ms); // 20 ms, so one step and 3.33 ms
    CHECK(fixedStep.blend() == doctest::Approx(0.2f));
}
