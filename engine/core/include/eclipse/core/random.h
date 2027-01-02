// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <cstdint>

namespace eclipse::core {

    /*
    * Random numbers that start from a seed. The same seed always gives the same numbers, on
    * every system, so a bug in loot or an encounter can be repeated.
    *
    *   Random random(seed);
    *   const int gold = random.between(5, 20);
    *   if (random.chance(0.25f)) { ... }
    *
    * Every system has its own Random with its own seed, so a new random number in one system
    * doesn't change the others. It can't be copied, because a copy would give the same numbers
    * again. Pass it by reference.
    *
    * Use only one random number per statement. In add(random.next(), random.next()), each
    * compiler may choose which one comes first.
    */
    class Random {
    public:
        explicit Random(std::uint64_t seed);
        Random(const Random&) = delete;
        Random& operator=(const Random&) = delete;
        Random(Random&&) = default;
        Random& operator=(Random&&) = default;

        // A whole number from lowest to highest. Both can come up, and all are equally likely
        int between(int lowest, int highest);

        // A decimal number from 0 to 1. It can be 0, but is always a bit less than 1
        float fraction();

        // True this often: 0 is never, 0.25 is 25% of the time, and 1 is always
        bool chance(float probability);

        // Any whole number with 32 bits. The other functions are made from this one
        std::uint32_t next();

        // For saves. After setState(), the same numbers come as after state() was called.
        // Every number is a valid state
        std::uint64_t state() const;
        void setState(std::uint64_t state);

    private:
        std::uint64_t m_state = 0;
    };
} // namespace eclipse::core
