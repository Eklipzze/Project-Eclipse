// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/assert.h>

#include "assert_settings.h"

#include <eclipse/core/log.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <set>
#include <tuple>

namespace eclipse::core {

    namespace {

#ifdef NDEBUG
        std::atomic<bool> g_assertionsStop = false;
#else
        std::atomic<bool> g_assertionsStop = true;
#endif

        // File, line and column
        using Place = std::tuple<std::string, std::uint_least32_t, std::uint_least32_t>;

        struct FailedPlaces {
            std::mutex mutex;
            std::set<Place> places;
        };

        FailedPlaces& failedPlaces()
        {
            // Never destroyed, so assertions also work during shutdown.
            // This is why it uses new without delete
            static FailedPlaces* failed = new FailedPlaces();
            return *failed;
        }

    } // namespace

    bool setAssertionsStop(bool stop)
    {
        return g_assertionsStop.exchange(stop);
    }

    void forgetFailedAssertions()
    {
        FailedPlaces& failed = failedPlaces();
        const std::lock_guard lock(failed.mutex);
        failed.places.clear();
    }

    namespace detail {
        bool isFirstFailure(const std::source_location& place)
        {
            FailedPlaces& failed = failedPlaces();
            const std::lock_guard lock(failed.mutex);
            return failed.places.emplace(place.file_name(), place.line(), place.column()).second;
        }

        void reportFailure(std::string_view condition, const std::source_location& place,
                           std::string_view text)
        {
            const std::string message = std::format("Assertion failed: {}\n{}\n{}:{}",
                condition, text, place.file_name(), place.line());
            logError(LogChannel::Core, "{}", message);

            if (g_assertionsStop) {
                // The log may have no outputs, such as in a test
                std::fprintf(stderr, "%s\n", message.c_str());
                std::abort();
            }
        }
    } // namespace detail
} // namespace eclipse::core