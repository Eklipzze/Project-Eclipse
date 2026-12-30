// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include "action_state.h"

#include <eclipse/platform/input.h>

#include <optional>
#include <vector>

struct SDL_Gamepad;
struct SDL_Window;
union SDL_Event;

namespace eclipse::platform {
    /*
    * Turns SDL's keyboard, mouse and controller events into input for the game.
    * Only one controller is used at a time: the first one, until the player presses a
    * button on another.
    *
    * Implements: PF-45, NF-01, NF-10
    */
    class SdlInput final : public Input {
    public:
        // Receives the window's events for as long as this exists. Tests can pass null,
        // start SDL's controllers if they need them, and call handleEvent() themselves
        explicit SdlInput(Window* window);
        ~SdlInput() override;
        SdlInput(const SdlInput&) = delete;
        SdlInput& operator=(const SdlInput&) = delete;

        void handleEvent(const SDL_Event& event);

        void update() override;

        bool pressed(Action action) const override { return m_actions.pressed(action); }
        bool held(Action action) const override { return m_actions.held(action); }
        float axis(Axis axis) const override { return m_actions.axis(axis); }
        MouseState mouse() const override { return m_mouse; }

        void setContext(InputContext context) override;
        InputContext context() const override { return m_actions.context(); }

        InputBindings& bindings() override { return m_bindings; }
        std::optional<Binding> pressedInput() const override { return m_pressedInput; }

        Device lastDevice() const override { return m_lastDevice; }

        Result<void> setMouseCaptured(bool captured) override;
        void rumble(float strength, float seconds) override;

    private:
        // A mouse button, for MouseState
        struct Click {
            bool down = false;
            bool clicked = false;   // it went down since the last update()
        };

        void setInput(const Binding& input, float amount);
        void useDevice(Device device);
        void setMouseButton(int sdlButton, bool down);
        void releaseMouse();

        void addController(SDL_Gamepad* controller);
        void removeController(SDL_Gamepad* controller);
        void setControllerButton(SDL_Gamepad* controller, int sdlButton, bool down);
        void setControllerAxis(SDL_Gamepad* controller, int sdlAxis, float amount);

        Window* m_window;
        SDL_Window* m_sdlWindow = nullptr;
        bool m_hasFocus = true;

        bool m_controllersStarted = false;
        std::vector<SDL_Gamepad*> m_controllers;    // every one that is plugged in
        SDL_Gamepad* m_controller = nullptr;        // the one in use, or null

        InputBindings m_bindings;
        ActionState m_actions{m_bindings};  // must come after the bindings it uses

        // Collected since the last update()
        MouseState m_nextMouse;
        Click m_left;
        Click m_right;
        std::optional<Binding> m_nextPressedInput;
        Device m_nextDevice = Device::KeyboardMouse;

        // How far the mouse moved since a device was last used. Not cleared every frame
        MouseMovement m_mouseTravel;


        // What the game sees during this frame
        MouseState m_mouse;
        std::optional<Binding> m_pressedInput;
        Device m_lastDevice = Device::KeyboardMouse;
    };
} // namespace eclipse::platform
