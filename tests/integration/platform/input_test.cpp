// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "window_helpers.h"

#include <eclipse/platform/input.h>

#include <doctest/doctest.h>

#include <SDL3/SDL.h>

#include <memory>
#include <utility>

using namespace eclipse::platform;

namespace {

    std::unique_ptr<Input> openInput(Window& window)
    {
        auto result = createInput(window);
        if (!result.hasValue()) {
            FAIL(result.error().message);
        }
        return std::move(result.value());
    }

    // Puts a key press in SDL's queue, as if the player pressed it
    void pushKey(SDL_Scancode code)
    {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.scancode = code;
        event.key.down = true;
        REQUIRE(SDL_PushEvent(&event));
    }
} // namespace

TEST_CASE("The window passes its events to the input")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
    const std::unique_ptr<Input> input = openInput(*window);
    window->processEvents(); // whatever happened while the window opened

    pushKey(SDL_SCANCODE_SPACE);
    window->processEvents();
    input->update();

    CHECK(input->pressed(Action::Jump));
}

TEST_CASE("The window still closes and resizes while the input is in use")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
    const std::unique_ptr<Input> input = openInput(*window);

    REQUIRE(window->setResolution({800, 450}).hasValue());
    CHECK(reachesSize(*window, {800, 450}));

    SDL_Event event{};
    event.type = SDL_EVENT_QUIT;
    REQUIRE(SDL_PushEvent(&event));
    window->processEvents();
    CHECK(window->closeRequested());
}

TEST_CASE("The mouse can be captured and released")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
    const std::unique_ptr<Input> input = openInput(*window);
    CHECK_FALSE(SDL_GetWindowRelativeMouseMode(sdlWindow()));

    REQUIRE(input->setMouseCaptured(true).hasValue());
    CHECK(SDL_GetWindowRelativeMouseMode(sdlWindow()));

    REQUIRE(input->setMouseCaptured(false).hasValue());
    CHECK_FALSE(SDL_GetWindowRelativeMouseMode(sdlWindow()));
}

TEST_CASE("The input starts SDL's controllers and stops them again")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});

    std::unique_ptr<Input> input = openInput(*window);
    CHECK(SDL_WasInit(SDL_INIT_GAMEPAD) != 0);

    input.reset();
    CHECK(SDL_WasInit(SDL_INIT_GAMEPAD) == 0);
}

TEST_CASE("The window keeps working after its input is gone")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
    openInput(*window).reset();

    pushKey(SDL_SCANCODE_SPACE);
    window->processEvents();
    CHECK_FALSE(window->closeRequested());
}
