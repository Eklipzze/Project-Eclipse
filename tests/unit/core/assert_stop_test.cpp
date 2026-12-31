// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

// Checks that a failed assertion really stops a development build, after logging it, and
// that a release build goes on. Exits with 0 if that is what happens.
//
// This doesn't use WILL_FAIL from CTest, which still counts a stopped program as a failure
// on Linux

#include <eclipse/core/assert.h>
#include <eclipse/core/log.h>

#include <csignal>
#include <cstdlib>
#include <memory>

using namespace eclipse::core;

namespace {

    volatile std::sig_atomic_t g_logged = 0;

    class LoggedCheck : public LogOutput {
    public:
        void write(const LogMessage& message) override
        {
            if (message.level == LogLevel::Error) {
                g_logged = 1;
            }
        }
    };

    // Runs when the assertion stops the program
    void onStop(int)
    {
#ifdef NDEBUG
        std::_Exit(1);
#else
        std::_Exit(g_logged == 1 ? 0 : 1);
#endif
    }
} // namespace

int main()
{
#ifdef _MSC_VER
    // Otherwise Windows shows an error window, and the test waits until someone closes it
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    std::signal(SIGABRT, onStop);
    logger().addOutput(std::make_shared<LoggedCheck>());

    ECLIPSE_ASSERT(g_logged == 1, "This test fails an assertion on purpose");

    // Only a release build gets here
#ifdef NDEBUG
    return g_logged == 1 ? 0 : 1;
#else
    return 1;
#endif
}
