// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/file_system.h>

#include <chrono>

namespace eclipse::platform {

    /*
    * From now on, a crash writes a file into the logs folder that shows where it happened.
    * On Windows it is a crash dump (.dmp), which Visual Studio can open. On Linux it is a
    * short text (.txt), and the README explains how to find the line with it.
    *
    * Call it once from the main thread, as soon as there is a file system. Also deletes old
    * crash files, and keeps the newest 5. The game works the same if this fails.
    *
    * The start time goes into the name of the file. Use the same one for the log, so the two
    * are easy to match.
    *
    * Windows ends the game without a crash file when it finds damaged memory, such as a write
    * past the end of an array on the stack. No program can prevent that from the inside.
    *
    * Implements: NF-09
    */
    Result<void> installCrashHandler(FileSystem& files,
                                     std::chrono::system_clock::time_point startTime);

    // Keeps some stack free, so a stack overflow in the current thread can still leave a crash
    // file. Call it first in the function that the thread runs, together with setThreadName().
    // The main thread doesn't need it, because installCrashHandler() does the same
    void prepareThreadForCrashes();
} // namespace eclipse::platform
