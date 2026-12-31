// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <chrono>
#include <cstdint>
#include <ratio>

namespace eclipse::platform {

    /*
    * Splits time into equal steps of 1/60 second, so gameplay runs at the same speed at any
    * frame rate. Time that is too short for a step counts toward the next frame.
    *
    * Implements: NF-03
    */
    class FixedStep {
    public:
        static constexpr int kStepsPerSecond = 60;

        // The length of one step, for gameplay math such as
        // position += velocity * kStepSeconds
        static constexpr float kStepSeconds = 1.0f / kStepsPerSecond;

        // A slower frame than this makes the game slower. Otherwise the extra steps would
        // make the next frame slower too, and so on until the game is stuck
        static constexpr int kMaxSteps = 4;

        // Call once per frame with the time since the last frame.
        // Returns how many steps to run now, from 0 to kMaxSteps
        int advance(std::chrono::nanoseconds passed);

        // How far the time is between the last step and the next one, from 0 to 1.
        // For drawing things between the places where the last two steps put them
        float blend() const;

    private:
        // 1/60 second is not a whole number of nanoseconds, but it is of these.
        // This way nothing is ever rounded, however long the game runs
        using Time = std::chrono::duration<std::int64_t,
            std::ratio_divide<std::nano, std::ratio<kStepsPerSecond>>>;
        static constexpr Time kStep = Time(std::chrono::seconds(1)) / kStepsPerSecond;

        Time m_left{0};     // always less than a step
    };
} // namespace eclipse::platform