#include <eclipse/platform/window.h>

#include <doctest/doctest.h>
#include <glad/gl.h>

#include <SDL3/SDL.h>

#include <memory>
#include <utility>

using namespace eclipse::platform;

namespace {

    // Draws frames until the window has the expected size, for up to a second. Some Linux
    // systems need a few frames to finish a change, and must finish it before the next one.
    bool reachesSize(Window& window, Size expected)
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

    std::unique_ptr<Window> openWindow(WindowMode mode, Size resolution)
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
    SDL_Window* sdlWindow()
    {
        int count = 0;
        SDL_Window** windows = SDL_GetWindows(&count);
        REQUIRE(count == 1);
        SDL_Window* window = windows[0];
        SDL_free(windows);
        return window;
    }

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
    SDL_SetWindowSize(sdlWindow(), 700, 400);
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