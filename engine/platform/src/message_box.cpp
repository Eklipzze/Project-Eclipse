// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/message_box.h>

#include <SDL3/SDL.h>

namespace eclipse::platform {

    Result<void> showError(const std::string& title, const std::string& message)
    {
        if (!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title.c_str(), message.c_str(), nullptr)) {
            return Error{std::string("Failed to show the error window: ") + SDL_GetError()};
        }
        return {};
    }
} // namespace eclipse::platform
