// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <string>

namespace eclipse::platform {

    /*  Returns the name of the operating system, such as "Windows" or "Linux"
        Implements: NF-01
    */

    const char* osName();

    // The parts of the computer that tell us why the game is slow or fails on it
    struct ComputerInfo {
        std::string processor; // "Unknown processor" if the system doesn't tell
        int threads = 0;       // how many threads the processor can run at the same time
        int memory = 0;        // in MiB, a bit less than what is built in
    };

    /*  Returns what the player's computer has, for the log. Never add anything personal, such
        as the name of the computer or the user, because players send us their logs

        Implements: NF-02, NF-09
    */
    ComputerInfo computerInfo();
} // namespace eclipse::platform
