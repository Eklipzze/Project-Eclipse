// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/window.h>

#include <doctest/doctest.h>

#include <memory>
#include <utility>

using namespace eclipse::platform;

namespace {

    std::unique_ptr<Window> makeWindow(const WindowSettings& settings = {})
    {
        Result<std::unique_ptr<Window>> result = createPlaceholderWindow(settings);
        REQUIRE(result.hasValue());
        return std::move(result.value());
    }

} // namespace

TEST_CASE("Placeholder window starts with the settings it was given")
{
    WindowSettings settings;
    settings.resolution = {1920, 1080};
    settings.mode = WindowMode::Fullscreen;
    settings.vsync = false;

    const std::unique_ptr<Window> window = makeWindow(settings);

    CHECK(window->sizeInPixels() == Size{1920, 1080});
    CHECK(window->mode() == WindowMode::Fullscreen);
    CHECK_FALSE(window->vsync());
    CHECK_FALSE(window->closeRequested());
    CHECK(window->glLoader() == nullptr);
}

TEST_CASE("Placeholder window rejects a resolution that is not positive")
{
    WindowSettings settings;
    settings.resolution = {0, 720};

    CHECK_FALSE(createPlaceholderWindow(settings).hasValue());
}

TEST_CASE("Placeholder window changes mode and vsync")
{
    const std::unique_ptr<Window> window = makeWindow();

    CHECK(window->setMode(WindowMode::Fullscreen).hasValue());
    CHECK(window->mode() == WindowMode::Fullscreen);

    CHECK(window->setVsync(false).hasValue());
    CHECK_FALSE(window->vsync());
}

TEST_CASE("Placeholder window accepts every resolution it lists")
{
    const std::unique_ptr<Window> window = makeWindow();

    for (const WindowMode mode : {WindowMode::Windowed, WindowMode::Fullscreen}) {
        REQUIRE(window->setMode(mode).hasValue());

        for (const Size resolution : window->availableResolutions()) {
            CHECK(window->setResolution(resolution).hasValue());
            CHECK(window->sizeInPixels() == resolution);
        }
    }
}

TEST_CASE("Placeholder window accepts any positive size in windowed mode")
{
    WindowSettings settings;
    settings.resolution = {800, 600};
    const std::unique_ptr<Window> window = makeWindow(settings);

    CHECK(window->setResolution({800, 600}).hasValue());
    CHECK(window->setResolution({1600, 900}).hasValue());
    CHECK(window->sizeInPixels() == Size{1600, 900});
    CHECK_FALSE(window->setResolution({1600, 0}).hasValue());
    CHECK(window->sizeInPixels() == Size{1600, 900});
}

TEST_CASE("Placeholder window rejects an unlisted resolution in fullscreen")
{
    WindowSettings settings;
    settings.mode = WindowMode::Fullscreen;
    const std::unique_ptr<Window> window = makeWindow(settings);
    const Size before = window->sizeInPixels();

    CHECK_FALSE(window->setResolution({800, 600}).hasValue());
    CHECK(window->sizeInPixels() == before);

    settings.resolution = {800, 600};
    CHECK_FALSE(createPlaceholderWindow(settings).hasValue());
}

TEST_CASE("Placeholder window uses the display's resolution if fullscreen does not support its size")
{
    WindowSettings settings;
    settings.resolution = {800, 600};
    const std::unique_ptr<Window> window = makeWindow(settings);

    CHECK(window->setMode(WindowMode::Fullscreen).hasValue());
    CHECK(window->sizeInPixels() == Size{2560, 1440});
}

TEST_CASE("Placeholder window restores its windowed size")
{
    for (const WindowMode mode : {WindowMode::Borderless, WindowMode::Fullscreen}) {
        WindowSettings settings;
        settings.resolution = {800, 600};
        const std::unique_ptr<Window> window = makeWindow(settings);

        CHECK(window->setMode(mode).hasValue());
        CHECK(window->sizeInPixels() == Size{2560, 1440});

        CHECK(window->setMode(WindowMode::Windowed).hasValue());
        CHECK(window->sizeInPixels() == Size{800, 600});
    }
}

TEST_CASE("Placeholder window always fills the display in borderless mode")
{
    WindowSettings settings;
    settings.resolution = {800, 600};
    settings.mode = WindowMode::Borderless;
    const std::unique_ptr<Window> window = makeWindow(settings);

    CHECK(window->sizeInPixels() == Size{2560, 1440});
    CHECK_FALSE(window->setResolution({1920, 1080}).hasValue());
    CHECK(window->sizeInPixels() == Size{2560, 1440});

    CHECK(window->setMode(WindowMode::Windowed).hasValue());
    CHECK(window->sizeInPixels() == Size{800, 600});
}
