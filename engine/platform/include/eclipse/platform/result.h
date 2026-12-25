#pragma once

#include <cassert>
#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace eclipse::platform {

    // Describe why something failed
    struct Error {
        std::string message;
    };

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
            assert(hasValue());
            return *std::get_if<0>(&m_data);
        }

        const T& value() const
        {
            assert(hasValue());
            return *std::get_if<0>(&m_data);
        }

        const Error& error() const
        {
            assert(!hasValue());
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
            assert(!hasValue());
            return *m_error;
        }

    private:
        std::optional<Error> m_error;
    };
} // namespace eclipse::platform
