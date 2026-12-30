// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <functional>

struct SDL_Window;
union SDL_Event;

// What the real input needs from the real window. Only Platform uses this.
namespace eclipse::platform {
    class Window;

    using SdlEventHandler = std::function<void(const SDL_Event&)>;

    // SDL's own window, or null if this is a placeholder window
    SDL_Window* sdlHandle(Window& window);

    // Window::processEvents() passes every event to the handler. There is only one at a
    // time, and an empty one stops it. Does nothing for a placeholder window
    void setSdlEventHandler(Window& window, SdlEventHandler handler);
} // namespace eclipse::platform
