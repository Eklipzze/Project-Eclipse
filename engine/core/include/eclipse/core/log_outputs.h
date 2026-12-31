// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/core/log.h>
#include <eclipse/platform/file_system.h>
#include <eclipse/platform/result.h>

#include <chrono>
#include <memory>
#include <string>

namespace eclipse::core {

    // Turns a message into one line of a log, without \n at the end. The time is UTC.
    // If the text has several lines, the ones after the first are indented, so nothing in a
    // message can look like another message
    std::string toLine(const LogMessage& message);

    // Starts a new file in the Logs folder, and deletes the oldest logs so that 10 are left.
    // Fails if the folder cannot be used. If writing fails later, for example because the
    // disk is full, the output says so once in the terminal and then does nothing.
    // The start time goes into the name of the file
    //
    // Implements: NF-09
    platform::Result<std::shared_ptr<LogOutput>> createLogFile(
        platform::FileSystem& files, std::chrono::system_clock::time_point startTime);


    // Writes to the terminal that started the game. Warnings and errors go to stderr, and
    // the rest to stdout
    //
    // Implements: TF-08
    std::shared_ptr<LogOutput> createTerminalOutput();
} // namespace eclipse::core