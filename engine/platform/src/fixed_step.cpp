// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/fixed_step.h>

#include <cstdint>

namespace eclipse::platform {

    int FixedStep::advance(std::chrono::nanoseconds passed)
    {
        if (passed <= std::chrono::nanoseconds::zero()) {
            return 0;
        }

        m_left += passed;
        const std::int64_t steps = m_left / kStep;
        m_left %= kStep; // also drops the steps above the limit

        return steps < kMaxSteps ? static_cast<int>(steps) : kMaxSteps;
    }

    float FixedStep::blend() const
    {
        return static_cast<float>(m_left.count()) / static_cast<float>(kStep.count());
    }
} // namespace eclipse::platform
