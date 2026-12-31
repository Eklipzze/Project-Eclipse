// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/result.h>

#include <string>

namespace eclipse::platform {

    /*
    * Shows an error to the player in a small window, and waits until they close it. Write the
    * error to the log first, because the game does nothing else while it waits.
    *
    * Works even if the game window can't open. Call it from the main thread, and never in an
    * automatic test, because nobody is there to close the window. Fails without a screen.
    *
    * Implements: NF-01, NF-09
    */
    Result<void> showError(const std::string& title, const std::string& message);
} // namespace eclipse::platform
