// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/file_system.h>

#include <memory>
#include <string>

namespace eclipse::platform {

    // Where the game's folders are on this computer. Each path ends with a separator.
    // No folder is inside another one, so a file can only be reached through its own folder
    struct FolderPaths {
        std::string install;
        std::string settings;
        std::string saves;
        std::string logs;
        std::string mods;
    };

    // Asks SDL where the folders are. SDL also creates the folder
    // that holds all of them except install.
    // Tests use another app name, so they stay away from the player's files
    Result<FolderPaths> findFolders(const char* appName);

    // Creates the folders that are missing, except install.
    // Tests use this with a temporary folder
    Result<std::unique_ptr<FileSystem>> createSdlFileSystem(FolderPaths paths);

} // namespace eclipse::platform
