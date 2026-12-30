// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/result.h>

#include <doctest/doctest.h>

#include <memory>
#include <utility>

using eclipse::platform::Error;
using eclipse::platform::Result;

namespace {

    Result<int> half(int number)
    {
        if (number % 2 != 0) {
            return Error{"number is odd"};
        }
        return number / 2;
    }

    Result<void> requiredPositive(int number) 
    {
        if (number <= 0) {
            return Error{"number is not positive"};
        }
        return {};
    }
} // namespace

TEST_CASE("Result holds the value on success")
{
    const Result<int> result = half(84);

    REQUIRE(result.hasValue());
    CHECK(result.value() == 42);
}

TEST_CASE("Result holds the error on failure")
{
    const Result<int> result = half(7);

    REQUIRE_FALSE(result.hasValue());
    CHECK(result.error().message == "number is odd");
}

TEST_CASE("Result<void> reports success and failure")
{
    CHECK(requiredPositive(1).hasValue());

    const Result<void> failed = requiredPositive(-1);
    REQUIRE_FALSE(failed.hasValue());
    CHECK(failed.error().message == "number is not positive");
}

TEST_CASE("Result can hold a value that cannot be copied")
{
    Result<std::unique_ptr<int>> result = std::make_unique<int>(5);

    REQUIRE(result.hasValue());
    const std::unique_ptr<int> number = std::move(result.value());
    CHECK(*number == 5);
}
