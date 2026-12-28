#pragma once

#include <eclipse/platform/file_system.h>

#include <memory>
#include <string>

namespace eclipse::platform {

    // Where the game's folders are on this computer. Each path ends with a separator
    struct FolderPaths {
        std::string install;
        std::string settings; // the next three are inside this one
        std::string saves;
        std::string logs;
        std::string mods;
    };

    // Asks SDL where the folders are. SDL also creates the settings folder.
    // Tests use another app name, so they stay away from the player's files
    Result<FolderPaths> findFolders(const char* appName);

    // Creates the folders that are missing, except install.
    // Tests use this with a temporary folder
    Result<std::unique_ptr<FileSystem>> createSdlFileSystem(FolderPaths paths);

} // namespace eclipse::platform
