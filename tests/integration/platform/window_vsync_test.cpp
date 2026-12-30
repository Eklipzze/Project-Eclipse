// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/window.h>

#include <doctest/doctest.h>

#include <SDL3/SDL.h>

#include <memory>
#include <utility>

using namespace eclipse::platform;

namespace {

    std::unique_ptr<Window> openWindow(bool vsync)
    {
        WindowSettings settings;
        settings.resolution = {640, 360};
        settings.vsync = vsync;

        auto result = createWindow(settings);
        if (!result.hasValue()) {
            FAIL(result.error().message);
        }
        return std::move(result.value());
    }

    // Asks SDL directly. Some drivers, such as software graphics on X11, have no vsync.
    bool driverHasVsync()
    {
        const std::unique_ptr<Window> window = openWindow(false);
        return SDL_GL_SetSwapInterval(1);
    }

} // namespace

TEST_CASE("Window starts with vsync on or off")
{
    const bool supported = driverHasVsync();
    CHECK(openWindow(true)->vsync() ==  supported);
    CHECK_FALSE(openWindow(false)->vsync());
}

TEST_CASE("Window turns vsync on and off while running")
{
    const bool supported = driverHasVsync();
    const std::unique_ptr<Window> window = openWindow(true);

    for (const bool enabled : {false, true, false}) {
        const Result<void> changed = window->setVsync(enabled);
        if (enabled) { // drivers without vsync may still accept turning it off
            CHECK(changed.hasValue() == supported);
        }
        CHECK(window->vsync() == (enabled && supported));

        window->swapBuffers();
        window->processEvents();
        CHECK(window->vsync() == (enabled && supported));
    }
}

TEST_CASE("Window keeps its vsync setting when the mode changes")
{
    for (const bool enabled : {true, false}) {
        const std::unique_ptr<Window> window = openWindow(enabled);
        const bool before = window->vsync();

        REQUIRE(window->setMode(WindowMode::Borderless).hasValue());
        window->swapBuffers();
        window->processEvents();

        CHECK(window->vsync() == before);
    }
}

TEST_CASE("Window keeps its vsync setting when a change is refused")
{
    for (const bool enabled : {true, false}) {
        const std::unique_ptr<Window> window = openWindow(enabled);
        const bool before = window->vsync();

        // Without an active OpenGL context, the change is always refused.
        SDL_Window* sdlWindow = SDL_GL_GetCurrentWindow();
        SDL_GLContext context = SDL_GL_GetCurrentContext();
        REQUIRE(SDL_GL_MakeCurrent(sdlWindow, nullptr));

        const Result<void> result = window->setVsync(!enabled);
        REQUIRE_FALSE(result.hasValue());
        CHECK_FALSE(result.error().message.empty());

        // The window still works, with the old setting.
        REQUIRE(SDL_GL_MakeCurrent(sdlWindow, context));
        CHECK(window->vsync() == before);
        window->swapBuffers();
        window->processEvents();
        CHECK_FALSE(window->closeRequested());
    }
}
