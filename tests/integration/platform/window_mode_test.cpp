// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "window_helpers.h"

#include <doctest/doctest.h>
#include <glad/gl.h>

#include <SDL3/SDL.h>

#include <memory>

using namespace eclipse::platform;

namespace {

    Size displaySize()
    {
        const SDL_DisplayMode* mode = SDL_GetDesktopDisplayMode(SDL_GetDisplayForWindow(sdlWindow()));
        REQUIRE(mode);
        return {static_cast<int>(mode->w * mode->pixel_density),
                static_cast<int>(mode->h * mode->pixel_density)};
    }

    // Acts like a system that does not allow fullscreen, by leaving it right away.
    bool SDLCALL refuseFullscreen(void*, SDL_Event* event)
    {
        if (event->type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN) {
            SDL_SetWindowFullscreen(SDL_GetWindowFromID(event->window.windowID), false);
        }
        return true;
    }

    constexpr WindowMode kAllModes[] = {
        WindowMode::Windowed, WindowMode::Borderless, WindowMode::Fullscreen};

} // namespace

TEST_CASE("Window switches between all modes and keeps its OpenGL context")
{
    for (const WindowMode from : kAllModes) {
        for (const WindowMode to : kAllModes) {
            CAPTURE(static_cast<int>(from));
            CAPTURE(static_cast<int>(to));

            const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
            const auto sizeIn = [](WindowMode mode) {
                return mode == WindowMode::Windowed ? Size{640, 360} : displaySize();
            };
            REQUIRE(reachesSize(*window, {640, 360}));
            REQUIRE(window->setMode(from).hasValue());
            REQUIRE(reachesSize(*window, sizeIn(from)));

            // The buffer only still exists afterwards if the context survived.
            REQUIRE(gladLoadGL(window->glLoader()) != 0);
            GLuint buffer = 0;
            glCreateBuffers(1, &buffer);

            REQUIRE(window->setMode(to).hasValue());

            CHECK(window->mode() == to);
            CHECK(reachesSize(*window, sizeIn(to)));
            CHECK(glIsBuffer(buffer) == GL_TRUE);
            CHECK(glGetError() == GL_NO_ERROR);
        }
    }
}

TEST_CASE("Window restores its windowed size and position")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});

    // As if the player had moved and resized the window.
    REQUIRE(window->setResolution({700, 400}).hasValue());
    SDL_SetWindowPosition(sdlWindow(), 120, 90);
    REQUIRE(reachesSize(*window, {700, 400}));

    int xBefore = 0;
    int yBefore = 0;
    SDL_GetWindowPosition(sdlWindow(), &xBefore, &yBefore);

    REQUIRE(window->setMode(WindowMode::Borderless).hasValue());
    REQUIRE(reachesSize(*window, displaySize()));
    REQUIRE(window->setMode(WindowMode::Fullscreen).hasValue());
    REQUIRE(reachesSize(*window, displaySize()));
    REQUIRE(window->setMode(WindowMode::Windowed).hasValue());
    CHECK(reachesSize(*window, {700, 400}));

    int x = 0;
    int y = 0;
    SDL_GetWindowPosition(sdlWindow(), &x, &y);
    CHECK(x == xBefore);
    CHECK(y == yBefore);
}

TEST_CASE("Window can start in borderless and fullscreen")
{
    Size display;
    {
        const std::unique_ptr<Window> window = openWindow(WindowMode::Borderless, {640, 360});
        display = displaySize();

        CHECK(window->mode() == WindowMode::Borderless);
        CHECK(reachesSize(*window, display));

        REQUIRE(window->setMode(WindowMode::Windowed).hasValue());
        CHECK(reachesSize(*window, {640, 360}));
    }

    const std::unique_ptr<Window> window = openWindow(WindowMode::Fullscreen, display);
    CHECK(window->mode() == WindowMode::Fullscreen);
    CHECK(reachesSize(*window, display));
}

TEST_CASE("Window cannot start in fullscreen with an unsupported resolution")
{
    WindowSettings settings;
    settings.mode = WindowMode::Fullscreen;
    settings.resolution = {123, 45};

    CHECK_FALSE(createWindow(settings).hasValue());
    CHECK(SDL_WasInit(SDL_INIT_VIDEO) == 0);
}

TEST_CASE("Window keeps its mode when a switch fails")
{
    for (const WindowMode mode : {WindowMode::Borderless, WindowMode::Fullscreen}) {
        const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});

        SDL_AddEventWatch(refuseFullscreen, nullptr);
        const Result<void> result = window->setMode(mode);
        SDL_RemoveEventWatch(refuseFullscreen, nullptr);

        REQUIRE_FALSE(result.hasValue());
        CHECK_FALSE(result.error().message.empty());
        CHECK(window->mode() == WindowMode::Windowed);

        // Works again once the system allows it.
        CHECK(window->setMode(mode).hasValue());
        CHECK(window->mode() == mode);
    }
}