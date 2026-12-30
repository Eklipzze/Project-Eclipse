// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/window.h>

#include <doctest/doctest.h>
#include<glad/gl.h>

#include <SDL3/SDL.h>

#include <memory>
#include <utility>

using namespace eclipse::platform;

namespace {

    std::unique_ptr<Window> openWindow()
    {
        WindowSettings settings;
        settings.resolution = {640, 360};

        auto result = createWindow(settings);
        if(!result.hasValue()) {
            FAIL(result.error().message);
        }
        return std::move(result.value());
    }

} // namespace

TEST_CASE("Window opens with an OpenGL 4.6 core context")
{
    const std::unique_ptr<Window> window = openWindow();

    CHECK(window->mode() == WindowMode::Windowed);
    CHECK(window->sizeInPixels().width > 0);
    CHECK(window->sizeInPixels().height > 0);

    REQUIRE(gladLoadGL(window->glLoader()) >= GLAD_MAKE_VERSION(4, 6));

    GLint profile = 0;
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    CHECK((profile & GL_CONTEXT_CORE_PROFILE_BIT) != 0);

    GLint flags = 0;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
#ifndef NDEBUG
    CHECK((flags & GL_CONTEXT_FLAG_DEBUG_BIT) != 0);
#else
    CHECK((flags & GL_CONTEXT_FLAG_DEBUG_BIT) == 0);
#endif

    window->swapBuffers();
}

TEST_CASE("Window reports when the player asks to close it")
{
    const std::unique_ptr<Window> window = openWindow();

    window->processEvents();
    CHECK_FALSE(window->closeRequested());

    SDL_Event event{};
    event.type = SDL_EVENT_QUIT;
    REQUIRE(SDL_PushEvent(&event));

    window->processEvents();
    CHECK(window->closeRequested());
}

TEST_CASE("Window cleans up, so another one can be opened")
{
    openWindow().reset();
    CHECK(SDL_WasInit(SDL_INIT_VIDEO) == 0);

    openWindow().reset();
    CHECK(SDL_WasInit(SDL_INIT_VIDEO) == 0);
}
