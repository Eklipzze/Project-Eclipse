// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/random.h>

#include <eclipse/core/assert.h>

#include <bit>

namespace eclipse::core {

    // This is PCG32 by Melissa O'Neill, from https://www.pcg-random.org. It is small and fast,
    // and its numbers are much better than those of rand(). We don't use the standard library,
    // because its random numbers in a range are different on Windows and Linux.
    // Never change the numbers here, or every seed gives something else than before

    Random::Random(std::uint64_t seed)
    {
        next();
        m_state += seed;
        next();
    }

    std::uint32_t Random::next()
    {
        const std::uint64_t old = m_state;

        // Too large results lose their highest bits, which is what makes it look random
        m_state = old * 6364136223846793005u + 109u;

        // The highest bits are the most random, so they choose how far to turn the others
        const auto mixed = static_cast<std::uint32_t>(((old >> 18) ^ old) >> 27);
        return std::rotr(mixed, static_cast<int>(old >> 59));
    }

    int Random::between(int lowest, int highest)
    {
        ECLIPSE_ASSERT(lowest <= highest, "There is no number from {} to {}", lowest, highest);
        if (lowest > highest) {
            return lowest;
        }

        // Without a sign, because the distance can be too large for an int
        const auto start = static_cast<std::uint32_t>(lowest);
        const std::uint32_t count = static_cast<std::uint32_t>(highest) - start + 1;
        if (count == 0) {
            return static_cast<int>(next()); // every int is allowed, which is one too many to count
        }

        // Like dealing all numbers to the players of a card game. If some are left over, a few
        // players would get one more. So leave those out, and try again
        const std::uint32_t leftOver = (0u - count) % count;
        std::uint32_t number = next();
        while (number < leftOver) {
            number = next();
        }
        return static_cast<int>(start + number % count);
    }

    float Random::fraction()
    {
        // A float holds 24 bits exactly. With more, it could be rounded up to 1
        constexpr float kStep = 1.0f / (1 << 24);
        return static_cast<float>(next() >> 8) * kStep;
    }

    bool Random::chance(float probability)
    {
        return fraction() < probability;
    }

    std::uint64_t Random::state() const
    {
        return m_state;
    }

    void Random::setState(std::uint64_t state)
    {
        m_state = state;
    }
} // namespace eclipse::core
