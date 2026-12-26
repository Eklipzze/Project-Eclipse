#include <eclipse/platform/window.h>

#define SDL_MAIN_HANDLED // the game has its own main() see SDL_SetMainReady() below

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cmath>
#include <utility>

namespace eclipse::platform {

    namespace {

        // Adds SDL's own explanation to an error message.
        Error sdlError(const std::string& message)
        {
            return Error{message + ": " + SDL_GetError()};
        }

        Size pixelSize(const SDL_DisplayMode& mode)
        {
            return {static_cast<int>(std::lround(mode.w
                * mode.pixel_density)), static_cast<int>(std::lround(mode.h
                * mode.pixel_density))
            };
        }

        class SdlWindow final : public Window {
        public:
            SdlWindow() = default;
            SdlWindow(const SdlWindow&) = delete;
            SdlWindow& operator=(const SdlWindow&) = delete;

            // Cleans up whatever open() managed to create in reverse order
            ~SdlWindow() override
            {
                if(m_context) {
                    SDL_GL_DestroyContext(m_context);
                }
                if(m_window) {
                    SDL_DestroyWindow(m_window);
                }
                if(m_videoStarted) {
                    SDL_QuitSubSystem(SDL_INIT_VIDEO);
                }
            }

            Result<void> open(const WindowSettings& settings)
            {
                SDL_SetMainReady();
                if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
                    return sdlError("Failed to start SDL video");
                }
                m_videoStarted = true;

                // These must be set before the window is created
                SDL_GL_ResetAttributes();
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
                SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
#ifndef NDEBUG
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
#endif
                m_window = SDL_CreateWindow(
                    settings.title.c_str(),
                    settings.resolution.width,
                    settings.resolution.height,
                    SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN
                );
                if (!m_window) {
                    return sdlError("Failed to create window");
                }

                m_context = SDL_GL_CreateContext(m_window);
                if (!m_context) {
                    return sdlError("Failed to create an OpenGL 4.6 context");
                }
                
                // Without a proper graphics driver, Windows gives an OpenGL 1.1 context
                // instead of failing. Only 4.6 has this function, so look for it.
                // This is not a full version check: on Linux the lookup always succeeds,
                // but there SDL already fails above if 4.6 is missing.
                if (!SDL_GL_GetProcAddress("glSpecializeShader")) {
                    return Error{"This computer does not support OpenGL 4.6. "
                                 "Updating the graphics driver may help"};
                }

                // Some drivers refuse to change vsync. The game can still run, and
                // vsync() tells which setting is really in use.
                SDL_GL_SetSwapInterval(settings.vsync ? 1 : 0);

                
                SDL_DisplayMode displayMode;
                if (settings.mode == WindowMode::Fullscreen
                    && !findDisplayMode(settings.resolution, displayMode)) {
                    return Error{"The display does not support this fullscreen resolution"};
                }

                SDL_ShowWindow(m_window);
                if (settings.mode != WindowMode::Windowed) {
                    return changeMode(settings.mode, settings.resolution);
                }

                return {};
            }

            void processEvents() override
            {
                SDL_Event event;
                while(SDL_PollEvent(&event)) {
                    if(event.type == SDL_EVENT_QUIT
                    || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                        m_closeRequested = true;
                    }
                }
            }

            bool closeRequested() const override {
                return m_closeRequested;
            }

            void swapBuffers() override {
                SDL_GL_SwapWindow(m_window);
            }

            Size sizeInPixels() const override
            {
                Size size;
                SDL_GetWindowSizeInPixels(m_window, &size.width, &size.height);
                return size;
            }

            // Asks SDL instead of remembering the mode, because the system can change it too.
            WindowMode mode() const override
            {
                if ((SDL_GetWindowFlags(m_window) & SDL_WINDOW_FULLSCREEN) == 0) {
                    return WindowMode::Windowed;
                }
                // SDL uses "fullscreen without a display mode" for borderless.
                return SDL_GetWindowFullscreenMode(m_window) ? WindowMode::Fullscreen
                                                             : WindowMode::Borderless;
            }

            Result<void> setMode(WindowMode newMode) override
            {
                if (newMode == mode()) {
                    return {};
                }
                return changeMode(newMode, sizeInPixels());
            }

            // TODO(#10): resolution list and changes.
            std::vector<Size> availableResolutions() const override { return {}; }
            Result<void> setResolution(Size) override
            {
                return Error{"Changing the resolution is not supported yet"};
            }

            // Asks the driver instead of remembering the setting, so the answer is always true.
            bool vsync() const override
            {
                int interval = 0;   // stays 0 if the driver cannot tell
                SDL_GL_GetSwapInterval(&interval);
                return interval != 0;
            }
            Result<void> setVsync(bool enabled) override
            {
                if (!SDL_GL_SetSwapInterval(enabled ? 1 : 0)) {
                    return sdlError("Failed to change vsync");
                }
                return {};
            }

            GlLoader glLoader() const override { return SDL_GL_GetProcAddress; }

        private:
            // Finds the display mode with exactly this size in real pixels.
            bool findDisplayMode(Size size, SDL_DisplayMode& found) const
            {
                const SDL_DisplayID display = SDL_GetDisplayForWindow(m_window);
                return SDL_GetClosestFullscreenDisplayMode(
                           display, size.width, size.height, 0.0f, true, &found)
                    && pixelSize(found) == size;
            }

            // The resolution is only used for Fullscreen.
            Result<void> changeMode(WindowMode newMode, Size resolution)
            {
                SDL_DisplayMode displayMode{};
                if (newMode == WindowMode::Fullscreen && !findDisplayMode(resolution, displayMode)) {
                    const SDL_DisplayMode* desktop =
                        SDL_GetDesktopDisplayMode(SDL_GetDisplayForWindow(m_window));
                    if (!desktop || !findDisplayMode(pixelSize(*desktop), displayMode)) {
                        return Error{"The display has no usable fullscreen resolution"};
                    }
                }

                const WindowMode oldMode = mode();
                const SDL_DisplayMode* current = SDL_GetWindowFullscreenMode(m_window);
                const SDL_DisplayMode oldDisplayMode = current ? *current : SDL_DisplayMode{};

                if (!applyMode(newMode, displayMode)) {
                    const Error error = sdlError("Failed to change the window mode");
                    applyMode(oldMode, oldDisplayMode);
                    return error;
                }
                return {};
            }

            // Returns false, with a message in SDL_GetError(), if the mode did not change.
            bool applyMode(WindowMode newMode, const SDL_DisplayMode& displayMode)
            {
                if (newMode != WindowMode::Windowed
                && !SDL_SetWindowFullscreenMode(
                    m_window, newMode == WindowMode::Fullscreen ? &displayMode : nullptr)) {
                    return false;
                }
                // SDL restores the windowed size and position by itself.
                if (!SDL_SetWindowFullscreen(m_window, newMode != WindowMode::Windowed)) {
                    return false;
                }
                SDL_SyncWindow(m_window); // some systems change the mode a moment later
                return mode() == newMode || SDL_SetError("the system did not allow it");
            }

            bool m_videoStarted = false;
            SDL_Window* m_window = nullptr;
            SDL_GLContext m_context = nullptr;
            bool m_closeRequested = false;
        };
    } // namespace

    Result<std::unique_ptr<Window>> createWindow(const WindowSettings& settings)
    {
        if (settings.resolution.width <= 0 || settings.resolution.height <= 0) {
            return Error{"The window resolution must be positive"};
        }

        auto window = std::make_unique<SdlWindow>();
        const Result<void> opened = window->open(settings);
        if (!opened.hasValue()) {
            return opened.error();
        }
        return std::unique_ptr<Window>(std::move(window));
    }
} // namespace eclipse::platform