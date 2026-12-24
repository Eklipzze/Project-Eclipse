#include <eclipse/platform/os_info.h>

#include <glad/gl.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdlib>

namespace {

#ifndef NDEBUG
void GLAD_API_PTR onGlDebugMessage(GLenum, GLenum, GLuint id, GLenum severity, GLsizei,
                                   const GLchar* message, const void*)
{
    if (severity != GL_DEBUG_SEVERITY_NOTIFICATION) {
        std::fprintf(stderr, "[OpenGL] %u: %s\n", id, message);
    }
}
#endif

int fail(const char* what)
{
    std::fprintf(stderr, "%s: %s\n", what, SDL_GetError());
    SDL_Quit(); // also destroys any open window
    return EXIT_FAILURE;
}

} // namespace

int main(int, char**)
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return fail("Failed to start SDL");
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
#ifndef NDEBUG
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
#endif

    SDL_Window* window = SDL_CreateWindow(
        "Project Eclipse", 1280, 720,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window) {
        return fail("Failed to create the window");
    }

    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context) {
        return fail("Failed to create an OpenGL 4.6 context");
    }
    if (!gladLoadGL(SDL_GL_GetProcAddress)) {
        return fail("Failed to load OpenGL functions");
    }
    SDL_GL_SetSwapInterval(1); // vsync

    std::printf("Running on %s\n", eclipse::platform::osName());
    std::printf("OpenGL %s | %s\n",
                reinterpret_cast<const char*>(glGetString(GL_VERSION)),
                reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
    std::fflush(stdout);

#ifndef NDEBUG
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS); // report errors on the offending call
    glDebugMessageCallback(onGlDebugMessage, nullptr);
#endif

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.05f, 0.04f, 0.08f, 1.0f);

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
            case SDL_EVENT_QUIT:
                running = false;
                break;
            case SDL_EVENT_KEY_DOWN:
                if (event.key.key == SDLK_ESCAPE) {
                    running = false;
                }
                break;
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                glViewport(0, 0, event.window.data1, event.window.data2);
                break;
            default:
                break;
            }
        }

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // Rendering goes here.

        SDL_GL_SwapWindow(window);
    }

    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return EXIT_SUCCESS;
}
