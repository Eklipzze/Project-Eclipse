// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/random.h>

#include "assert_settings.h"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <type_traits>

using namespace eclipse::core;

TEST_CASE("A seed gives the same numbers on every system")
{
    // From the example program of PCG32, so this also checks that ours is right
    Random random(42);
    for (const std::uint32_t expected : {0xa15c02b7u, 0x7b47f409u, 0xba1d3330u,
                                         0x83d2f293u, 0xbfa4784bu, 0xcbed606eu}) {
        CHECK(random.next() == expected);
    }

    Random dice(42);
    for (const int expected : {4, 4, 3, 2, 2, 5, 6, 4}) {
        CHECK(dice.between(1, 6) == expected);
    }
}

TEST_CASE("Another seed gives other numbers")
{
    Random a(1);
    Random b(2);

    int same = 0;
    for (int i = 0; i < 100; ++i) {
        same += a.next() == b.next() ? 1 : 0;
    }
    CHECK(same == 0);
}

TEST_CASE("Every number in a range comes up about equally often")
{
    Random random(1);
    std::array<int, 6> counts = {};
    for (int i = 0; i < 60'000; ++i) {
        const int roll = random.between(1, 6);
        REQUIRE(roll >= 1);
        REQUIRE(roll <= 6);
        ++counts[static_cast<std::size_t>(roll - 1)];
    }

    for (const int count : counts) {
        CHECK(count > 9'600);
        CHECK(count < 10'400);
    }
}

TEST_CASE("Large ranges are not uneven either")
{
    // This is three quarters of all numbers. Just using % would give the lowest third of it
    // half of the time
    constexpr int kLowest = std::numeric_limits<int>::min();
    constexpr int kQuarter = 1 << 30;

    Random random(1);
    int inLowestThird = 0;
    for (int i = 0; i < 30'000; ++i) {
        const int number = random.between(kLowest, kQuarter - 1);
        REQUIRE(number < kQuarter);
        inLowestThird += number < -kQuarter ? 1 : 0;
    }
    CHECK(inLowestThird > 9'600);
    CHECK(inLowestThird < 10'400);
}

TEST_CASE("The smallest and largest ranges work")
{
    Random random(1);
    CHECK(random.between(7, 7) == 7);
    CHECK(random.between(-7, -7) == -7);

    // Every int is allowed, so there is nothing to check but the sign
    int negative = 0;
    for (int i = 0; i < 1'000; ++i) {
        const int number = random.between(std::numeric_limits<int>::min(),
                                          std::numeric_limits<int>::max());
        negative += number < 0 ? 1 : 0;
    }
    CHECK(negative > 400);
    CHECK(negative < 600);
}

TEST_CASE("A backward range gives the first number in a release build")
{
    Random random(1);

    const bool before = setAssertionsStop(false);
    const int oneApart = random.between(5, 4); // the same size as the range with every int
    const int further = random.between(10, 0);
    setAssertionsStop(before);

    CHECK(oneApart == 5);
    CHECK(further == 10);
}

TEST_CASE("Fractions are spread evenly from 0 to 1, and never reach 1")
{
    Random random(1);
    std::array<int, 10> counts = {};
    for (int i = 0; i < 100'000; ++i) {
        const float fraction = random.fraction();
        REQUIRE(fraction >= 0.0f);
        REQUIRE(fraction < 1.0f);
        ++counts[static_cast<std::size_t>(fraction * 10.0f)];
    }

    for (const int count : counts) {
        CHECK(count > 9'600);
        CHECK(count < 10'400);
    }
}

TEST_CASE("A chance of 25% is true a quarter of the time")
{
    Random random(1);
    int never = 0;
    int quarter = 0;
    int always = 0;
    for (int i = 0; i < 10'000; ++i) {
        never += random.chance(0.0f) ? 1 : 0;
        quarter += random.chance(0.25f) ? 1 : 0;
        always += random.chance(1.0f) ? 1 : 0;
    }

    CHECK(never == 0);
    CHECK(quarter > 2'300);
    CHECK(quarter < 2'700);
    CHECK(always == 10'000);
}

TEST_CASE("Restoring the state continues with the same numbers")
{
    Random random(1);
    random.next();
    const std::uint64_t saved = random.state();

    std::array<std::uint32_t, 10> numbers = {};
    for (std::uint32_t& number : numbers) {
        number = random.next();
    }

    Random loaded(2);
    loaded.setState(saved);
    for (const std::uint32_t number : numbers) {
        CHECK(loaded.next() == number);
    }
}

TEST_CASE("A Random can be moved, but not copied")
{
    CHECK_FALSE(std::is_copy_constructible_v<Random>);
    CHECK_FALSE(std::is_copy_assignable_v<Random>);
    CHECK(std::is_move_constructible_v<Random>);
    CHECK(std::is_move_assignable_v<Random>);
}
