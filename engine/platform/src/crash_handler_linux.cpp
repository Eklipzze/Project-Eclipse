// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/crash_handler.h>

#include "crash_file.h"

#include <execinfo.h>
#include <fcntl.h>
#include <pthread.h>
#include <ucontext.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <csignal>
#include <cstddef>
#include <memory>
#include <string_view>
#include <system_error>

namespace eclipse::platform {

    namespace {

        // Everything the handler needs is made when the game starts, because it may only use
        // very few functions. Never destroyed, so crashes during shutdown work too
        const std::string* g_path = nullptr;

        std::atomic_flag g_hasCrashed;

        constexpr unsigned int kTimeLimit = 10; // in seconds

        struct CrashSignal {
            int number;
            std::string_view description;
        };

        constexpr std::array kCrashSignals = {
            CrashSignal{SIGSEGV, "SIGSEGV, it used memory that does not belong to it"},
            CrashSignal{SIGBUS, "SIGBUS, it used memory that does not exist"},
            CrashSignal{SIGFPE, "SIGFPE, a wrong calculation, such as a division by zero"},
            CrashSignal{SIGILL, "SIGILL, it ran something that is not code for this processor"},
            CrashSignal{SIGABRT, "SIGABRT, it stopped itself, such as after a failed assertion"},
        };

        // A second stack, because a stack overflow leaves no room to handle it on the first
        class CrashStack {
        public:
            CrashStack() : m_memory(std::make_unique<std::byte[]>(kSize))
            {
                stack_t stack = {};
                stack.ss_sp = m_memory.get();
                stack.ss_size = kSize;
                sigaltstack(&stack, nullptr);
            }

            ~CrashStack()
            {
                stack_t stack = {};
                stack.ss_flags = SS_DISABLE;
                sigaltstack(&stack, nullptr);
            }

            CrashStack(const CrashStack&) = delete;
            CrashStack& operator=(const CrashStack&) = delete;

        private:
            static constexpr std::size_t kSize = 128 * 1024; // in bytes

            std::unique_ptr<std::byte[]> m_memory;
        };

        void writeText(int file, std::string_view text)
        {
            while (!text.empty()) {
                const ssize_t size = write(file, text.data(), text.size());
                if (size <= 0) {
                    return;
                }
                text.remove_prefix(static_cast<std::size_t>(size));
            }
        }

        // The list holds where each function goes on after its call. One less is the call itself
        void* findCall(void* returnAddress)
        {
            return static_cast<std::byte*>(returnAddress) - 1;
        }

        void writeReport(int signal, const ucontext_t& context)
        {
            // Only this user may read it
            const int file = open(g_path->c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
            if (file < 0) {
                return;
            }

            writeText(file, "The game crashed with ");
            for (const CrashSignal& crash : kCrashSignals) {
                if (crash.number == signal) {
                    writeText(file, crash.description);
                }
            }

            char thread[16] = {}; // 15 characters and the end
            pthread_getname_np(pthread_self(), thread, sizeof(thread));
            writeText(file, "\nThread: ");
            writeText(file, thread);
            writeText(file, "\n\nWhere it was, with the newest function first:\n");

            std::array<void*, 64> functions = {};
            int count = backtrace(functions.data(), static_cast<int>(functions.size()));
            int first = 0;
            const auto crashedAt = reinterpret_cast<void*>(context.uc_mcontext.gregs[REG_RIP]);
            if (crashedAt == nullptr) {
                // It called a function that is null, such as a missing one of OpenGL. The list
                // can't continue from there, but the caller is still on top of the stack
                functions[0] = findCall(*reinterpret_cast<void**>(context.uc_mcontext.gregs[REG_RSP]));
                count = 1;
            } else {
                // The first functions belong to this handler, so start where the crash was
                const auto found = std::find(functions.begin(), functions.begin() + count, crashedAt);
                if (found != functions.begin() + count) {
                    first = static_cast<int>(found - functions.begin());
                }

                // The first one is exactly where the crash was, so it stays as it is
                for (int i = first + 1; i < count; ++i) {
                    void*& function = functions[static_cast<std::size_t>(i)];
                    function = findCall(function);
                }
            }
            backtrace_symbols_fd(functions.data() + first, count - first, file);
            close(file);
        }

        // Linux calls this in the thread that crashed
        void onCrash(int signal, siginfo_t*, void* context)
        {
            if (g_hasCrashed.test_and_set()) {
                // Another crash is already being handled, and the game ends after it
                while (true) {
                    pause();
                }
            }

            // Ends the game if writing gets stuck, for example because another thread holds a
            // lock that it needs
            std::signal(SIGALRM, SIG_DFL);
            alarm(kTimeLimit);

            writeReport(signal, *static_cast<const ucontext_t*>(context));

            // The game ends with the same signal once this returns, as if there was no handler.
            // The system can then also save a core dump
            std::signal(signal, SIG_DFL);
            raise(signal);
        }
    } // namespace

    void prepareThreadForCrashes()
    {
        // Lives as long as the thread
        thread_local const CrashStack stack;
    }

    Result<void> startCrashHandler(const std::string& path)
    {
        prepareThreadForCrashes();
        g_path = new std::string(path);

        // The first call reserves memory, which must not happen during a crash
        void* function = nullptr;
        backtrace(&function, 1);

        // A second crash inside the handler then ends the game at once
        struct sigaction action = {};
        action.sa_sigaction = onCrash;
        action.sa_flags = SA_SIGINFO | SA_ONSTACK;
        for (const CrashSignal& crash : kCrashSignals) {
            sigaddset(&action.sa_mask, crash.number);
        }

        for (const CrashSignal& crash : kCrashSignals) {
            if (sigaction(crash.number, &action, nullptr) != 0) {
                return Error{"Failed to install the crash handler: "
                    + std::generic_category().message(errno)};
            }
        }
        return {};
    }
} // namespace eclipse::platform
