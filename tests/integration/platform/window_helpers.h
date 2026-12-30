// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/window.h>

#include <doctest/doctest.h>

#include <SDL3/SDL.h>

#include <memory>
#include <utility>

// Shared by the window tests.
namespace eclipse::platform {

    // Draws frames until the window has the expected size, for up to a second. Some Linux
    // systems need a few frames to finish a change, and must finish it before the next one.
    inline bool reachesSize(Window& window, Size expected)
    {
        for (int i = 0; i < 100; ++i) {
            window.swapBuffers();
            window.processEvents();
            SDL_Delay(10);
            if (i >= 5 && window.sizeInPixels() == expected) {
                return true;
            }
        }
        return false;
    }

    inline std::unique_ptr<Window> openWindow(WindowMode mode, Size resolution)
    {
        WindowSettings settings;
        settings.mode = mode;
        settings.resolution = resolution;

        auto result = createWindow(settings);
        if (!result.hasValue()) {
            FAIL(result.error().message);
        }
        return std::move(result.value());
    }

    // SDL's handle for the window under test, which must be the only one open.
    inline SDL_Window* sdlWindow()
    {
        int count = 0;
        SDL_Window** windows = SDL_GetWindows(&count);
        REQUIRE(count == 1);
        SDL_Window* window = windows[0];
        SDL_free(windows);
        return window;
    }

} // namespace eclipse::platform
