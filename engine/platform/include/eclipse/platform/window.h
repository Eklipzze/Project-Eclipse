// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/result.h>

#include <memory>
#include <string>
#include <vector>

namespace eclipse::platform {
    
    struct Size {
        int width = 0;
        int height = 0;

        bool operator==(const Size&) const = default;
    };

    enum class WindowMode { Windowed, Borderless, Fullscreen };

    // How a window should look when it is created.
    // Fullscreen needs a resolution from Window::availableResolutions(). In Borderless
    // mode, the resolution is the size the window gets when it changes to Windowed.
    struct WindowSettings {
        std::string title = "Project Eclipse";
        Size resolution{1280, 720};
        WindowMode mode = WindowMode::Windowed;
        bool vsync = true;
    };

    // Finds an OpenGL function by name. The Render Device passes this to GLAD
    using GlFunction = void (*)();
    using GlLoader = GlFunction (*)(const char* name);

    /*
    * The game window and its OpenGL context.
    * If a set function fails, the old setting stays in use.
    * Use it only on the thread that created it, while its OpenGL context is the current one.
    * 
    * Implements: NF-01, PF-45
    */
    class Window {
    public:
        virtual ~Window() = default;

        // Handles everything that happened to the window since the last call
        // Call once per frame
        virtual void processEvents() = 0;

        // True once the player has asked to close the window
        virtual bool closeRequested() const = 0;

        // Shows the finished frame on screen
        virtual void swapBuffers() = 0;

        // Size of the drawing area in real pixels. Can change after processEvents()
        virtual Size sizeInPixels() const = 0;

        virtual WindowMode mode() const = 0;

        // Windowed restores the size and position the window had before, but some
        // systems do not allow restoring the position.
        // Borderless fills the display at the display's own resolution.
        // Fullscreen keeps the current size if the display supports it, and
        // otherwise uses the display's own resolution.
        virtual Result<void> setMode(WindowMode mode) = 0;

        // Resolutions the current display supports in real pixels, smallest first and
        // without duplicates
        virtual std::vector<Size> availableResolutions() const = 0;

        // Takes real pixels, like sizeInPixels(). Windowed accepts any positive size.
        // Fullscreen accepts only sizes from availableResolutions(). Borderless
        // always fails, because it uses the display's own resolution. The system may
        // choose a slightly different windowed size, and sizeInPixels() tells the real one.
        virtual Result<void> setResolution(Size resolution) = 0;

        // Vsync matches the frame rate to the display to prevent tearing. vsync() returns
        // the setting in use, which can differ from WindowSettings if the driver refused it
        virtual bool vsync() const = 0;
        virtual Result<void> setVsync(bool enabled) = 0;

        // Null if the window has no OpenGL context, as with the placeholder
        virtual GlLoader glLoader() const = 0;
    };

    // Open the real game window with an OpenGL 4.6 core context
    // which is a debug context in Debug builds. Keep only one open at a time
    Result<std::unique_ptr<Window>> createWindow(const WindowSettings& settings);

    // Creates a pretend window that never appears on screen for tests
    // and for work that does not need to draw. Fails if the mode does not support the resolution
    Result<std::unique_ptr<Window>> createPlaceholderWindow(const WindowSettings& settings);
} // namespace eclipse::platform
