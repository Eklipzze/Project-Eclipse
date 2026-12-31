// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <format>
#include <source_location>
#include <string>
#include <string_view>
#include <utility>

/*
* The message is required, because it explains the check to whoever sees it fail.
*
* The condition is checked in every build, so keep it cheap. The other values are only used
* For things that can only go wrong through a mistake in our own code. For anything that a
* player, mod, file or computer can cause, use Result<T>, or log it and go on.
*
*   ECLIPSE_ASSERT(health >= 0, "Health is {}", health);
*
* If the condition is false, this logs an error. A development build then stops. A release
* build goes on, and logs each place in the code only once.
*
* The condition is checked in every build, so keep it cheap. The other values are only used
* when it is false. A condition with a comma outside round brackets needs its own brackets.
*
* Implements: NF-09
*/
#define ECLIPSE_ASSERT(condition, ...)                                                    \
    ((condition) ? static_cast<void>(0)                                                   \
                 : ::eclipse::core::detail::assertionFailed(                              \
                       #condition, std::source_location::current(), __VA_ARGS__))

namespace eclipse::core::detail {

    // True the first time it is called for this place
    bool isFirstFailure(const std::source_location& place);

    // Logs the failure, and stops the program in a development build
    void reportFailure(std::string_view condition, const std::source_location& place,
                       std::string_view text);

    template <typename... Args>
    void assertionFailed(std::string_view condition, const std::source_location& place,
                         std::format_string<Args...> text, Args&&... args)
    {
        if (isFirstFailure(place)) {
            reportFailure(condition, place, std::format(text, std::forward<Args>(args)...));
        }
    }
} // namespace eclipse::core::detail
