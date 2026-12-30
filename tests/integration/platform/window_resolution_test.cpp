// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "window_helpers.h"

#include <doctest/doctest.h>
#include <glad/gl.h>

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <vector>

using namespace eclipse::platform;

namespace {

    // Fills the image with red and checks the pixel in the corner farthest from (0, 0).
    bool imageFillsWindow(Window& window)
    {
        REQUIRE(gladLoadGL(window.glLoader()) != 0);
        const Size size = window.sizeInPixels();
        glViewport(0, 0, size.width, size.height);
        glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        unsigned char pixel[4] = {};
        glReadPixels(size.width - 1, size.height - 1, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
        return glGetError() == GL_NO_ERROR && pixel[0] == 255 && pixel[1] == 0;
    }

} // namespace

TEST_CASE("Window lists the display's resolutions, smallest first")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Borderless, {640, 360});
    REQUIRE(window->mode() == WindowMode::Borderless);

    const std::vector<Size> sizes = window->availableResolutions();
    REQUIRE_FALSE(sizes.empty());
    for (std::size_t i = 1; i < sizes.size(); ++i) {
        CHECK(sizes[i - 1] != sizes[i]);
        CHECK(sizes[i - 1].width <= sizes[i].width);
    }

    // Borderless has the display's own resolution, which must be in the list.
    window->processEvents();
    CHECK(std::find(sizes.begin(), sizes.end(), window->sizeInPixels()) != sizes.end());
}

TEST_CASE("Window opens with the requested size in real pixels")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
    CHECK(reachesSize(*window, {640, 360}));
}

TEST_CASE("Window changes its resolution in windowed mode")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
    REQUIRE(reachesSize(*window, {640, 360}));

    REQUIRE(window->setResolution({800, 450}).hasValue());
    CHECK(reachesSize(*window, {800, 450}));
    CHECK(imageFillsWindow(*window));

    CHECK_FALSE(window->setResolution({800, 0}).hasValue());
    CHECK(reachesSize(*window, {800, 450}));
}

TEST_CASE("Window changes its resolution while maximized")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
    REQUIRE(reachesSize(*window, {640, 360}));

    SDL_MaximizeWindow(sdlWindow());
    SDL_SyncWindow(sdlWindow());
    CHECK_FALSE(reachesSize(*window, {640, 360}));

    REQUIRE(window->setResolution({800, 450}).hasValue());
    CHECK(reachesSize(*window, {800, 450}));
}

TEST_CASE("Window changes its resolution in fullscreen, but not to an unsupported one")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
    REQUIRE(reachesSize(*window, {640, 360}));
    REQUIRE(window->setMode(WindowMode::Fullscreen).hasValue());

    // Some displays have only one resolution, so this may be the current one.
    const std::vector<Size> sizes = window->availableResolutions();
    REQUIRE_FALSE(sizes.empty());
    const Size target = sizes[sizes.size() > 1 ? sizes.size() - 2 : 0];

    REQUIRE(window->setResolution(target).hasValue());
    CHECK(window->mode() == WindowMode::Fullscreen);
    CHECK(reachesSize(*window, target));
    CHECK(imageFillsWindow(*window));

    CHECK_FALSE(window->setResolution({123, 45}).hasValue());
    CHECK(window->mode() == WindowMode::Fullscreen);
    CHECK(reachesSize(*window, target));

    // The windowed size is not affected.
    REQUIRE(window->setMode(WindowMode::Windowed).hasValue());
    CHECK(reachesSize(*window, {640, 360}));
}

TEST_CASE("Window does not change its resolution in borderless mode")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Borderless, {640, 360});

    CHECK_FALSE(window->setResolution({800, 450}).hasValue());
    CHECK(window->mode() == WindowMode::Borderless);
}

TEST_CASE("Window reports a resize by the player, and the image fills it")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
    REQUIRE(reachesSize(*window, {640, 360}));

    const float density = SDL_GetWindowPixelDensity(sdlWindow());
    SDL_SetWindowSize(sdlWindow(), 700, 400);

    CHECK(reachesSize(*window, {static_cast<int>(700 * density), static_cast<int>(400 * density)}));
    CHECK(imageFillsWindow(*window));
}

TEST_CASE("Window causes no errors while minimized")
{
    const std::unique_ptr<Window> window = openWindow(WindowMode::Windowed, {640, 360});
    REQUIRE(reachesSize(*window, {640, 360}));
    REQUIRE(gladLoadGL(window->glLoader()) != 0);

    SDL_MinimizeWindow(sdlWindow());
    SDL_SyncWindow(sdlWindow());
    for (int i = 0; i < 10; ++i) {
        window->processEvents();
        const Size size = window->sizeInPixels();
        glViewport(0, 0, size.width, size.height);
        glClear(GL_COLOR_BUFFER_BIT);
        window->swapBuffers();
    }
    CHECK(glGetError() == GL_NO_ERROR);
    CHECK_FALSE(window->closeRequested());
}
