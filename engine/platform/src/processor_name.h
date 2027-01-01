// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <istream>
#include <string>

namespace eclipse::platform {

    // Removes the spaces around the name, because some processors fill the rest with them.
    // Returns "Unknown processor" if nothing is left
    std::string cleanProcessorName(std::string name);

    // Finds the name in the text of /proc/cpuinfo, and cleans it. Linux has no name there on
    // ARM processors, so the result is then "Unknown processor"
    std::string findProcessorName(std::istream& cpuinfo);
} // namespace eclipse::platform
