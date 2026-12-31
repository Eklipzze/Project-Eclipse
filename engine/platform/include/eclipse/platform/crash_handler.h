// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/file_system.h>

namespace eclipse::platform {

    /*
    * From now on, a crash writes a file into the logs folder that shows where it happened.
    * On Windows it is a crash dump (.dmp), which Visual Studio can open.
    *
    * Call it once from the main thread, as soon as there is a file system. Also deletes old
    * crash files, and keeps the newest 5. The game works the same if this fails.
    *
    * Windows ends the game without a crash file for a few kinds of crash, such as when it
    * finds damaged memory. A stack overflow only leaves a file in the main thread.
    *
    * Implements: NF-09
    */
    Result<void> installCrashHandler(FileSystem& files);
} // namespace eclipse::platform
