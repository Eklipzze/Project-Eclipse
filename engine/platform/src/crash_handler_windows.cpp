// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "crash_file.h"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h> // needs windows.h first

#include <atomic>
#include <csignal>
#include <filesystem>
#include <system_error>

namespace eclipse::platform {

    namespace {

        // Everything the handler needs is made when the game starts, because reserving memory
        // during a crash can crash again. Never destroyed, so crashes during shutdown work too
        const std::wstring* g_path = nullptr;

        std::atomic<DWORD> g_crashedThread = 0;

        // Our own number, for abort()
        constexpr DWORD kAbortCode = 0xE0000001;

        void writeDump(EXCEPTION_POINTERS* crash)
        {
            const HANDLE file = CreateFileW(g_path->c_str(), GENERIC_WRITE, 0, nullptr,
                                            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file == INVALID_HANDLE_VALUE) {
                return;
            }

            MINIDUMP_EXCEPTION_INFORMATION info = {};
            info.ThreadId = GetCurrentThreadId();
            info.ExceptionPointers = crash;
            const BOOL written = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(),
                                                   file, MiniDumpNormal, &info, nullptr, nullptr);
            CloseHandle(file);
            if (!written) {
                DeleteFileW(g_path->c_str());
            }
        }

        // Windows calls this in the thread that crashed, and then ends the game
        LONG WINAPI onCrash(EXCEPTION_POINTERS* crash)
        {
            DWORD crashedThread = 0;
            if (g_crashedThread.compare_exchange_strong(crashedThread, GetCurrentThreadId())) {
                writeDump(crash);
            } else if (crashedThread != GetCurrentThreadId()) {
                // Another thread is already writing the dump, and then ends the game
                Sleep(INFINITE);
            }
            return EXCEPTION_EXECUTE_HANDLER;
        }

        // abort() is not a crash for Windows, so turn it into one. Failed assertions and
        // std::terminate() use it
        void onAbort(int)
        {
            // Windows forgets the handler each time. Another thread that calls abort() before
            // the dump is complete would then end the game
            std::signal(SIGABRT, onAbort);
            RaiseException(kAbortCode, EXCEPTION_NONCONTINUABLE, 0, nullptr);
        }
    } // namespace

    Result<void> startCrashHandler(const std::string& path)
    {
        // From UTF-8, because a user name can have any letters
        g_path = new std::wstring(
            std::filesystem::path(std::u8string(path.begin(), path.end())).wstring());

        SetUnhandledExceptionFilter(onCrash);
        std::signal(SIGABRT, onAbort);

        // Leaves room for the handler after a stack overflow, in bytes
        ULONG stackSize = 64 * 1024;
        if (!SetThreadStackGuarantee(&stackSize)) {
            return Error{"A stack overflow will not write a crash file: "
                + std::system_category().message(static_cast<int>(GetLastError()))};
        }
        return {};
    }
} // namespace eclipse::platform
