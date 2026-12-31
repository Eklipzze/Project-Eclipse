// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/file_system.h>

#include <chrono>
#include <string>

namespace eclipse::platform {

    // Deletes old crash files, and returns the full path for the next one, which does not
    // exist yet. The time goes into its name
    Result<std::string> prepareCrashFile(FileSystem& files,
                                         std::chrono::system_clock::time_point time);

    // Writes this file when the game crashes. Every system has its own version
    Result<void> startCrashHandler(const std::string& path);
} // namespace eclipse::platform
