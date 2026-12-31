// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "terminal_output.h"

#include <eclipse/core/log_outputs.h>

#include <doctest/doctest.h>

#include <sstream>
#include <string>

using namespace eclipse::core;

TEST_CASE("The terminal shows the same lines as the log file, with problems apart")
{
    std::ostringstream normal;
    std::ostringstream problems;
    const auto output = createStreamOutput(normal, problems);

    const LogMessage debug{LogLevel::Debug, LogChannel::Core, {}, "debug"};
    const LogMessage info{LogLevel::Info, LogChannel::World, {}, "info\nsecond line"};
    const LogMessage warning{LogLevel::Warning, LogChannel::Mods, {}, "warning"};
    const LogMessage error{LogLevel::Error, LogChannel::Tools, {}, "error"};
    for (const LogMessage& message : {debug, info, warning, error}) {
        output->write(message);
    }

    CHECK(normal.str() == toLine(debug) + "\n" + toLine(info) + "\n");
    CHECK(problems.str() == toLine(warning) + "\n" + toLine(error) + "\n");
}
