#include <eclipse/platform/os_info.h>

#include <SDL3/SDL_platform.h>

namespace eclipse::platform {

    const char* osName()
    {
        return SDL_GetPlatform();
    }
} // namespace eclipse::platform
