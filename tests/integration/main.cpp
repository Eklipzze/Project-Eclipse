#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>

namespace {

    // CTest reports this exit code as "Skipped" see CMakeLists.txt
    constexpr int kSkipped = 77;

    // Asks SDL directly instead of using createWindow().
    // Otherwise a bug in createWindow() would skip the tests instead of failing them
    bool hasOpenGl46()
    {
        SDL_SetMainReady();
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            return false;
        }
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

        SDL_Window* window = SDL_CreateWindow("", 64, 64, 
            SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
        SDL_GLContext context = window ? SDL_GL_CreateContext(window) : nullptr;

        const bool found = context != nullptr;

        if (context) {
            SDL_GL_DestroyContext(context);
        }
        if (window) {
            SDL_DestroyWindow(window);
        }
        SDL_Quit();
        return found;
    }
} // namespace

int main(int argc, char** argv)
{
    if (!hasOpenGl46()) {
        std::printf("Skipped: this computer has no OpenGL 4.6\n");
        return kSkipped;
    }
    return doctest::Context(argc, argv).run();
}
