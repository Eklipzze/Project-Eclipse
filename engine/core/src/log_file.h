// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/core/log_outputs.h>

#include <chrono>
#include <functional>
#include <memory>
#include <string>

namespace eclipse::core {

    // createLogFile() for any time, so tests do not depend on the clock.
    // Calls reportProblem when writing fails later
    platform::Result<std::shared_ptr<LogOutput>> createLogFileAt(
        platform::FileSystem& files, std::chrono::system_clock::time_point time,
        std::function<void(const std::string&)> reportProblem);
} // namespace eclipse::core