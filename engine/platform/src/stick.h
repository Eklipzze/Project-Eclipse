// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <algorithm>
#include <cmath>

namespace eclipse::platform {

    // Where a controller stick points. Each value goes from -1 to 1
    struct StickPosition {
        float x = 0.0f;
        float y = 0.0f;
    };

    // A stick at rest never reports exactly 0, and some never quite reach 1.
    // Below the first distance from the center it counts as 0, and from the second one as 1
    constexpr float kStickDeadZone = 0.2f;
    constexpr float kStickFullPush = 0.95f;

    // Uses the distance from the center instead of each direction separately so that
    // small sideways movements still count while the stick is push forward.
    // Implements: NF-10
    inline StickPosition applyDeadZone(StickPosition raw)
    {
        const float distance = std::hypot(raw.x, raw.y);
        if (distance <= kStickDeadZone) {
            return {};
        }

        // Starts from 0 at the edge of the dead zone, so there is no sudden jump
        const float amount = std::min(
            (distance - kStickDeadZone) / (kStickFullPush - kStickDeadZone), 1.0f);
        return {raw.x / distance * amount, raw.y / distance * amount};
    }
} // namespace eclipse::platform
