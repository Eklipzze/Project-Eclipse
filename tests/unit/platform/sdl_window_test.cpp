// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/window.h>

#include <doctest/doctest.h>

#include <SDL3/SDL.h>

#include <string>

using namespace eclipse::platform;

namespace {

    // Makes SDL use the given video driver until the end of the test
    class ForcedVideoDriver {
    public:
        explicit ForcedVideoDriver(const char* name)
        {
            SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, name, SDL_HINT_OVERRIDE);
        }
        ~ForcedVideoDriver()
        {
            SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
        }
        ForcedVideoDriver(const ForcedVideoDriver&) = delete;
        ForcedVideoDriver& operator=(const ForcedVideoDriver&) = delete;
    };

    bool startsWith(const std::string& text, const char* beginning)
    {
        return text.rfind(beginning, 0) == 0;
    }
} // namespace

TEST_CASE("Creating a window fails clearly when SDL cannot start")
{
    const ForcedVideoDriver driver("does-not-exist");

    const auto result = createWindow({});

    REQUIRE_FALSE(result.hasValue());
    CAPTURE(result.error().message);
    CHECK(startsWith(result.error().message, "Failed to start SDL video: "));
    CHECK(SDL_WasInit(SDL_INIT_VIDEO) == 0);
}

TEST_CASE("Creating a window fails clearly without OpenGL, and cleans up")
{
    const ForcedVideoDriver driver("dummy"); // SDL's driver without a screen or OpenGL

    const auto result = createWindow({});

    REQUIRE_FALSE(result.hasValue());
    CAPTURE(result.error().message);
    CHECK(startsWith(result.error().message, "Failed to create window: "));
    CHECK(SDL_WasInit(SDL_INIT_VIDEO) == 0);
}

TEST_CASE("Creating a window rejects a resolution that is not positive")
{
    WindowSettings settings;
    settings.resolution = {0, 720};

    CHECK_FALSE(createWindow(settings).hasValue());
}
