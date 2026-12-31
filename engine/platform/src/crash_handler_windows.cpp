// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "crash_file.h"

#include <eclipse/platform/thread_name.h>
#include <eclipse/platform/crash_handler.h>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h> // these two need windows.h first
#include <processsnapshot.h>

#include <atomic>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <system_error>

namespace eclipse::platform {

    namespace {

        // Everything the handler needs is made when the game starts, because reserving memory
        // during a crash can crash again. Never destroyed, so crashes during shutdown work too
        const std::wstring* g_path = nullptr;
        HANDLE g_helperReady = nullptr;
        HANDLE g_crashed = nullptr;

        // Zero until a thread crashes
        std::atomic<DWORD> g_crashedThread = 0;
        EXCEPTION_POINTERS* g_crash = nullptr;

        // Our own numbers, for problems that are not a crash for Windows
        constexpr DWORD kAbortCode = 0xE0000001;
        constexpr DWORD kInvalidParameterCode = 0xE0000002;

        constexpr DWORD kTimeLimit = 10'000; // in milliseconds

        // Tells Windows that it gets a snapshot, and not a running program
        BOOL CALLBACK onDumpQuestion(void*, MINIDUMP_CALLBACK_INPUT* question,
                                     MINIDUMP_CALLBACK_OUTPUT* answer)
        {
            if (question->CallbackType == IsProcessSnapshotCallback) {
                answer->Status = S_FALSE;
            }
            return TRUE;
        }

        void writeDump()
        {
            // Other threads may be busy, and nothing they do matters now
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);

            const HANDLE file = CreateFileW(g_path->c_str(), GENERIC_WRITE, 0, nullptr,
                                            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file == INVALID_HANDLE_VALUE) {
                return;
            }

            // A dump of the running game would pause all other threads. If one of them is just
            // reserving memory, the game would wait for it forever. A snapshot pauses nothing
            constexpr auto kContents = static_cast<PSS_CAPTURE_FLAGS>(
                PSS_CAPTURE_VA_CLONE | PSS_CAPTURE_THREADS | PSS_CAPTURE_THREAD_CONTEXT
                | PSS_CREATE_USE_VM_ALLOCATIONS);
            HPSS snapshot = nullptr;
            BOOL written = FALSE;
            if (PssCaptureSnapshot(GetCurrentProcess(), kContents, CONTEXT_ALL, &snapshot)
                == ERROR_SUCCESS) {
                MINIDUMP_EXCEPTION_INFORMATION info = {};
                info.ThreadId = g_crashedThread;
                info.ExceptionPointers = g_crash;
                MINIDUMP_CALLBACK_INFORMATION callback = {onDumpQuestion, nullptr};
                written = MiniDumpWriteDump(snapshot, GetCurrentProcessId(), file,
                                            MiniDumpNormal, &info, nullptr, &callback);
                PssFreeSnapshot(GetCurrentProcess(), snapshot);
            }

            CloseHandle(file);
            if (!written) {
                DeleteFileW(g_path->c_str());
            }
        }

        // Two threads call this after a crash, and one of them writes. The other one makes sure
        // that the game ends, even if writing gets stuck
        void writeOrWait(bool write)
        {
            if (write) {
                writeDump();
            } else {
                Sleep(kTimeLimit);
            }
            TerminateProcess(GetCurrentProcess(), g_crash->ExceptionRecord->ExceptionCode);
        }

        // After a stack overflow, the crashed thread has only enough room to wake the helper.
        // After any other crash it writes the dump itself, because it may hold a lock that
        // another thread would wait for
        bool isStackOverflow()
        {
            return g_crash->ExceptionRecord->ExceptionCode == EXCEPTION_STACK_OVERFLOW;
        }

        DWORD WINAPI runHelper(void*)
        {
            setThreadName("Crash helper");
            SetEvent(g_helperReady);
            WaitForSingleObject(g_crashed, INFINITE);
            writeOrWait(isStackOverflow());
            return 0;
        }

        // Windows calls this in the thread that crashed
        LONG WINAPI onCrash(EXCEPTION_POINTERS* crash)
        {
            DWORD crashedThread = 0;
            if (!g_crashedThread.compare_exchange_strong(crashedThread, GetCurrentThreadId())) {
                // Another crash is already being handled, and the game ends after it
                Sleep(INFINITE);
            }

            g_crash = crash;
            SetEvent(g_crashed);
            writeOrWait(!isStackOverflow());
            return EXCEPTION_EXECUTE_HANDLER;
        }

        // Failed assertions, std::terminate() and calls of a pure virtual function use abort()
        void onAbort(int)
        {
            // Windows forgets the handler each time. Another thread that calls abort() before
            // the dump is complete would then end the game
            std::signal(SIGABRT, onAbort);
            RaiseException(kAbortCode, EXCEPTION_NONCONTINUABLE, 0, nullptr);
        }

        // For example closing a file that is not open. The text is only there in debug builds
        void onInvalidParameter(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int,
                                std::uintptr_t)
        {
            RaiseException(kInvalidParameterCode, EXCEPTION_NONCONTINUABLE, 0, nullptr);
        }

        Error windowsError(const std::string& message)
        {
            return Error{message + ": "
                + std::system_category().message(static_cast<int>(GetLastError()))};
        }
    } // namespace

    void prepareThreadForCrashes()
    {
        // In bytes. The newest Windows works without this, but older versions don't.
        // An error is ignored, because it only matters after a stack overflow
        ULONG reserve = 64 * 1024;
        (void)SetThreadStackGuarantee(&reserve);
    }

    Result<void> startCrashHandler(const std::string& path)
    {
        prepareThreadForCrashes();

        // From UTF-8, because a user name can have any letters
        g_path = new std::wstring(
            std::filesystem::path(std::u8string(path.begin(), path.end())).wstring());

        // Both stay on once they are set
        g_helperReady = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        g_crashed = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!g_helperReady || !g_crashed) {
            return windowsError("Failed to create an event for the crash handler");
        }

        const HANDLE helper = CreateThread(nullptr, 0, runHelper, nullptr, 0, nullptr);
        if (!helper) {
            return windowsError("Failed to start the thread for the crash handler");
        }
        CloseHandle(helper); // the thread goes on without it
        WaitForSingleObject(g_helperReady, INFINITE);

        SetUnhandledExceptionFilter(onCrash);
        std::signal(SIGABRT, onAbort);
        _set_invalid_parameter_handler(onInvalidParameter);
        return {};
    }
} // namespace eclipse::platform
