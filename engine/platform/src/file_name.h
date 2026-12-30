// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/file_system.h>
#include <eclipse/platform/result.h>

#include <string>
#include <string_view>

namespace eclipse::platform {

    // Checks the name in a FilePath, such as "FrostPeaks/manifest.json". Names can come
    // from mods, so this keeps them inside the game's folders. The rules are the same on
    // every system, so a mod made on Linux also works on Windows.
    // An empty name is allowed, because it means the folder itself
    // Implements: NF-01, NF-09, TF-12
    Result<void> checkFileName(std::string_view name);

    // For error messages, such as "saves/quick.sav"
    std::string describe(const FilePath& path);
} // namespace eclipse::platform
