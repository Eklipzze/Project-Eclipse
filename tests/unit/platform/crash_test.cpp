// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

// Crashes on purpose, in the way the first argument says. The second argument is a folder for
// the crash file. crash_test.cmake starts this program and checks the file

#include <eclipse/core/assert.h>
#include <eclipse/platform/crash_handler.h>

#include "sdl_file_system.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <thread>

using namespace eclipse::platform;

namespace {

    // The compiler must not notice what goes wrong, or it could leave it out
    int* volatile g_nothing = nullptr;
    volatile bool g_goOn = true;

    int overflowStack(int depth)
    {
        volatile char space[1024] = {};
        if (g_goOn) {
            space[0] = static_cast<char>(overflowStack(depth + 1));
        }
        return space[0] + depth;
    }

    void crash(const std::string& kind)
    {
        if (kind == "null_pointer") {
            *g_nothing = 1;
        } else if (kind == "assertion") {
            ECLIPSE_ASSERT(g_nothing != nullptr, "This test fails an assertion on purpose");
        } else if (kind == "exception") {
            throw std::runtime_error("Nobody catches this on purpose");
        } else if (kind == "stack_overflow") {
            overflowStack(0);
        } else if (kind == "two_threads") {
            // The second one fails while the first is still writing the file
            std::thread first([] { std::abort(); });
            std::thread second([] {
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
                std::abort();
            });
            first.join();
            second.join();
        }
    }
} // namespace

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 0; // the test sees this as "did not crash"
    }

#ifdef _MSC_VER
    // Otherwise a debug build shows an error window, and waits until someone closes it
    _set_abort_behavior(0, _WRITE_ABORT_MSG);
#endif

    // Windows user names can have letters like this one
    const std::string folder = std::string(argv[2]) + "/t\xC3\xABst ";
    const auto files = createSdlFileSystem({folder + "install/", folder + "settings/",
        folder + "saves/", folder + "logs/", folder + "mods/"});
    if (!files.hasValue()) {
        std::fprintf(stderr, "%s\n", files.error().message.c_str());
        return 0;
    }

    const Result<void> installed = installCrashHandler(*files.value());
    if (!installed.hasValue()) {
        std::fprintf(stderr, "%s\n", installed.error().message.c_str());
        return 0;
    }

    crash(argv[1]);
    return 0;
}
