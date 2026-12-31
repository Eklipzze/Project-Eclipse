// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <string>
#include <string_view>

namespace eclipse::platform {

    /*
    * Names the current thread, so we can find it in the debugger and in crash dumps.
    * Call it first in the function that the thread runs, such as setThreadName("Worker 1").
    *
    * Linux keeps only the first 15 characters, so put what matters at the start. Use plain
    * English letters, because all others become ?. Don't name the main thread. On Linux that
    * would rename the whole program.
    *
    * Implements: NF-09
    */
    void setThreadName(std::string_view name);

    // The name of the current thread. Without a name of its own, this is empty on Windows,
    // and the name of the thread that started it on Linux
    std::string threadName();
} // namespace eclipse::platform
