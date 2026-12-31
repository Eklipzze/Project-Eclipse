// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/core/log.h>

#include <memory>
#include <ostream>

namespace eclipse::core {

    // createTerminalOutput() for any streams, so tests can read what was written.
    // Warnings and errors go to problems, and the rest to normal
    std::shared_ptr<LogOutput> createStreamOutput(std::ostream& normal, std::ostream& problems);
} // namespace eclipse::core
