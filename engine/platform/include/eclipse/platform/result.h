// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace eclipse::platform {

    // Describe why something failed
    struct Error {
        std::string message;
    };

    namespace detail {
        // Reports a Result that was used wrongly, then stops the program.
        // Runs in every build, because there is no value to continue with.
        // Not ECLIPSE_ASSERT, because that is in Core, and Platform is below Core.
        [[noreturn]] inline void stopOnResultMisuse(const std::string& message)
        {
            std::fprintf(stderr, "Result misuse: %s\n", message.c_str());
            std::abort();
        }
    } // namespace detail

    /*
    *   Holds either a value or an Error. Functions that can fail in normal use
    *   return this instead of throwing. Check hasValue() before using
    *   value().
    * 
    *   Implements: NF-09
    */
    template <typename T>
    class [[nodiscard]] Result {
    public:
        Result(T value) : m_data(std::in_place_index<0>, std::move(value)) {}
        Result(Error error) : m_data(std::in_place_index<1>, std::move(error)) {}

        bool hasValue() const { return m_data.index() == 0; }

        T& value()
        {
            if (!hasValue()) {
                detail::stopOnResultMisuse("value() called on an error: " + error().message);
            }
            return *std::get_if<0>(&m_data);
        }

        const T& value() const
        {
            if (!hasValue()) {
                detail::stopOnResultMisuse("value() called on an error: " + error().message);
            }
            return *std::get_if<0>(&m_data);
        }

        const Error& error() const
        {
            if (hasValue()) {
                detail::stopOnResultMisuse("error() called on a success");
            }
            return *std::get_if<1>(&m_data);
        }

    private:
        std::variant<T, Error> m_data;
    };

    // For functions that can fail but have nothing to return.
    template<>
    class [[nodiscard]] Result<void> {
    public:
        Result() = default; // success
        Result(Error error) : m_error(std::move(error)) {}

        bool hasValue() const { return !m_error.has_value(); }

        const Error& error() const
        {
            if (hasValue()) {
                detail::stopOnResultMisuse("error() called on a success");
            }
            return *m_error;
        }

    private:
        std::optional<Error> m_error;
    };
} // namespace eclipse::platform
