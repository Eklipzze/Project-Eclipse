// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/input.h>
#include <eclipse/platform/os_info.h>
#include <eclipse/platform/window.h>
#include <eclipse/platform/file_system.h>
#include <eclipse/platform/settings_file.h>

#include <glad/gl.h>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <utility>
#include <string>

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

} // namespace

int main()
{
    namespace platform = eclipse::platform;

    auto created = platform::createWindow({});
    if (!created.hasValue()) {
        std::fprintf(stderr, "%s\n", created.error().message.c_str());
        return EXIT_FAILURE;
    }
    const std::unique_ptr<platform::Window> window = std::move(created.value());

    auto createdInput = platform::createInput(*window);
    if (!createdInput.hasValue()) {
        std::fprintf(stderr, "%s\n", createdInput.error().message.c_str());
        return EXIT_FAILURE;
    }
    const std::unique_ptr<platform::Input> input = std::move(createdInput.value());

    // The game also works without its settings, so nothing here stops it
    auto createdFiles = platform::createFileSystem();
    if (createdFiles.hasValue()) {
        for (const std::string& problem :
             platform::loadBindings(*createdFiles.value(), input->bindings())) {
            std::fprintf(stderr, "%s\n", problem.c_str());
        }
    } else {
        std::fprintf(stderr, "%s\n", createdFiles.error().message.c_str());
    }

    // The OpenGL calls below move into the Render Device once it exists.
    const int glVersion = gladLoadGL(window->glLoader());
    if (glVersion < GLAD_MAKE_VERSION(4, 6)) {
        std::fprintf(stderr, "OpenGL 4.6 is required, but this computer has %d.%d\n",
                     GLAD_VERSION_MAJOR(glVersion), GLAD_VERSION_MINOR(glVersion));
        return EXIT_FAILURE;
    }

    std::printf("Running on %s\n", platform::osName());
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

    while (!window->closeRequested()) {
        window->processEvents();
        input->update();

        const platform::Size size = window->sizeInPixels();
        glViewport(0, 0, size.width, size.height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // Rendering goes here.

        window->swapBuffers();
    }

    return EXIT_SUCCESS;
}
