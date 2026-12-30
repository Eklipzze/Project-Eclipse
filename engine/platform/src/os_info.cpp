// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/os_info.h>

#include <SDL3/SDL_platform.h>

namespace eclipse::platform {

    const char* osName()
    {
        return SDL_GetPlatform();
    }
} // namespace eclipse::platform
