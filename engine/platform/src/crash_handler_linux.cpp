// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "crash_file.h"

namespace eclipse::platform {

    Result<void> startCrashHandler(const std::string&)
    {
        return Error{"This is not ready on Linux yet"};
    }
} // namespace eclipse::platform
