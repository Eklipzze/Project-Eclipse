// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

namespace eclipse::core {

    // Chooses if a failed assertion stops the program, and returns what it was before.
    // Only for tests, which could not go on otherwise
    bool setAssertionsStop(bool stop);

    // Forgets which assertions have failed, so each place is logged again. Only for tests,
    // so that one test can't change what the next one sees
    void forgetFailedAssertions();
} // namespace eclipse::core
