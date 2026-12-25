#include <eclipse/platform/window.h>

#define SDL_MAIN_HANDLED // the game has its own main() see SDL_SetMainReady() below

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <utility>

namespace eclipse::platform {

    namespace {

        // Adds SDL's own explanation to an error message.
        Error sdlError(const std::string& message)
        {
            return Error{message + ": " + SDL_GetError()};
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
                    SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY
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

                // Some drivers refuse to change vsync. The game can still run without it
                const bool vsyncSet = SDL_GL_SetSwapInterval(settings.vsync ? 1 : 0);
                m_vsync = settings.vsync && vsyncSet;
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

            // TODO(#9): borderless and fullscreen modes.
            WindowMode mode() const override { return WindowMode::Windowed; }
            Result<void> setMode(WindowMode) override
            {
                return Error{"Changing the window mode is not supported yet"};
            }

            // TODO(#10): resolution list and changes.
            std::vector<Size> availableResolutions() const override { return {}; }
            Result<void> setResolution(Size) override
            {
                return Error{"Changing the resolution is not supported yet"};
            }

            // TODO(#11): changing vsync while running.
            bool vsync() const override { return m_vsync; }
            Result<void> setVsync(bool) override
            {
                return Error{"Changing vsync is not supported yet"};
            }

            GlLoader glLoader() const override { return SDL_GL_GetProcAddress; }

        private:
            bool m_videoStarted = false;
            SDL_Window* m_window = nullptr;
            SDL_GLContext m_context = nullptr;
            bool m_closeRequested = false;
            bool m_vsync = false;
        };
    } // namespace

    Result<std::unique_ptr<Window>> createWindow(const WindowSettings& settings)
    {
        if (settings.resolution.width <= 0 || settings.resolution.height <= 0) {
            return Error{"The window resolution must be positive"};
        }
        if (settings.mode != WindowMode::Windowed) {
            return Error{"Only windowed mode is supported so far"}; // TODO(#9)
        }

        auto window = std::make_unique<SdlWindow>();
        const Result<void> opened = window->open(settings);
        if (!opened.hasValue()) {
            return opened.error();
        }
        return std::unique_ptr<Window>(std::move(window));
    }
} // namespace eclipse::platform