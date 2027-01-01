// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/log.h>
#include <eclipse/core/log_outputs.h>
#include <eclipse/platform/crash_handler.h>
#include <eclipse/platform/input.h>
#include <eclipse/platform/fixed_step.h>
#include <eclipse/platform/message_box.h>
#include <eclipse/platform/os_info.h>
#include <eclipse/platform/window.h>
#include <eclipse/platform/file_system.h>
#include <eclipse/platform/settings_file.h>
#include <eclipse/platform/terminal.h>

#include <glad/gl.h>

#include <chrono>
#include <cstdlib>
#include <format>
#include <memory>
#include <utility>
#include <string>

namespace {

#ifndef NDEBUG
void GLAD_API_PTR onGlDebugMessage(GLenum, GLenum, GLuint id, GLenum severity, GLsizei,
                                   const GLchar* message, const void*)
{
    if (severity != GL_DEBUG_SEVERITY_NOTIFICATION) {
        // High is for real errors, and the rest for things like slow or outdated calls
        const auto level = severity == GL_DEBUG_SEVERITY_HIGH ? eclipse::core::LogLevel::Error
                                                              : eclipse::core::LogLevel::Warning;
        eclipse::core::logger().log(level, eclipse::core::LogChannel::Presentation,
                                    "OpenGL message {}: {}", id, message);
    }
}
#endif

} // namespace

int main()
{
    namespace core = eclipse::core;
    namespace platform = eclipse::platform;
    using core::LogChannel;

    // Before the log, which writes to the terminal
    const platform::Utf8Terminal utf8Terminal;

    // The log comes first, so it also has the problems of everything after it
    core::logger().addOutput(core::createTerminalOutput());

    // The log and the crash file both have this time in their name
    const auto startTime = std::chrono::system_clock::now();

    // The game also works without its files, so nothing here stops it
    auto createdFiles = platform::createFileSystem();
    if (createdFiles.hasValue()) {
        const auto logFile = core::createLogFile(*createdFiles.value(), startTime);
        if (logFile.hasValue()) {
            core::logger().addOutput(logFile.value());
        } else {
            core::logWarning(LogChannel::Core, "There is no log file. {}", logFile.error().message);
        }

        const auto crashHandler = platform::installCrashHandler(*createdFiles.value(), startTime);
        if (!crashHandler.hasValue()) {
            core::logWarning(LogChannel::Platform, "A crash will not leave a file. {}",
                             crashHandler.error().message);
        }
    } else {
        core::logWarning(LogChannel::Platform, "There are no settings and no log file. {}",
                         createdFiles.error().message);
    }

    const platform::ComputerInfo computer = platform::computerInfo();
    core::logInfo(LogChannel::Platform, "{} | {} threads | {:.1f} GB memory", computer.processor,
                  computer.threads, computer.memory / 1024.0);

    // Input uses the window, so it comes second and is destroyed first
    std::unique_ptr<platform::Window> window;
    std::unique_ptr<platform::Input> input;

    // For errors that stop the game. Most players never see the terminal, so this also opens a
    // window. The advice is what the player can try
    const auto stopGame = [&](LogChannel channel, const std::string& problem,
                              const std::string& advice) {
        core::logError(channel, "{}", problem);

        // Otherwise the error could open behind the game window
        input.reset();
        window.reset();

        std::string message = std::format("The game can't start.\n\n{}.\n\n{}", problem, advice);
        if (createdFiles.hasValue()) {
            const auto logs = createdFiles.value()->fullPath({platform::Folder::Logs, ""});
            if (logs.hasValue()) {
                message += std::format("\n\nIf you ask for help, send the newest log from:\n{}",
                                       logs.value());
            }
        }

        const auto shown = platform::showError("Project Eclipse", message);
        if (!shown.hasValue()) {
            core::logWarning(LogChannel::Platform, "{}", shown.error().message);
        }
        return EXIT_FAILURE;
    };
    const std::string driverAdvice = "Updating the graphics driver may help.";

    auto created = platform::createWindow({});
    if (!created.hasValue()) {
        return stopGame(LogChannel::Platform, created.error().message, driverAdvice);
    }
    window = std::move(created.value());

    auto createdInput = platform::createInput(*window);
    if (!createdInput.hasValue()) {
        return stopGame(LogChannel::Platform, createdInput.error().message,
                "Restarting the computer may help.");
    }
    input = std::move(createdInput.value());

    if (createdFiles.hasValue()) {
        for (const std::string& problem :
             platform::loadBindings(*createdFiles.value(), input->bindings())) {
            core::logWarning(LogChannel::Platform, "{}", problem);
        }
    }

    // The OpenGL calls below move into the Render Device once it exists.
    const int glVersion = gladLoadGL(window->glLoader());
    if (glVersion < GLAD_MAKE_VERSION(4, 6)) {
        return stopGame(LogChannel::Presentation,
                std::format("OpenGL 4.6 is required, but this computer has {}.{}",
                GLAD_VERSION_MAJOR(glVersion), GLAD_VERSION_MINOR(glVersion)),
                driverAdvice);
    }

    core::logInfo(LogChannel::Presentation, "OpenGL {} | {}",
                  reinterpret_cast<const char*>(glGetString(GL_VERSION)),
                  reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

#ifndef NDEBUG
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS); // report errors on the offending call
    glDebugMessageCallback(onGlDebugMessage, nullptr);
#endif

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.05f, 0.04f, 0.08f, 1.0f);

    // Starts here, so the time it took to load does not count
    platform::FixedStep fixedStep;
    auto lastFrame = std::chrono::steady_clock::now();

    while (!window->closeRequested()) {
        window->processEvents();
        input->update();

        const auto now = std::chrono::steady_clock::now();
        const int steps = fixedStep.advance(now - lastFrame);
        lastFrame = now;

        for (int step = 0; step < steps; ++step) {
            // Gameplay goes here. Input::pressed() is true for one frame, which can have no
            // step or several, so gameplay has to remember a press until its next step
        }

        const platform::Size size = window->sizeInPixels();
        glViewport(0, 0, size.width, size.height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // Rendering goes here.

        window->swapBuffers();
    }

    // A log without this line belongs to a game that crashed or was stopped
    core::logInfo(LogChannel::Core, "The game was closed normally");
    return EXIT_SUCCESS;
}
