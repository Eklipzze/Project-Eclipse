#pragma once

#include "action_state.h"

#include <eclipse/platform/input.h>

#include <optional>

struct SDL_Window;
union SDL_Event;

namespace eclipse::platform {
    /*
    * Turns SDL's keyboard and mouse events into input for the game.
    *
    * Implements: PF-45, NF-01, NF-10
    */
    class SdlInput final : public Input {
    public:
        // Receives the window's events for as long as this exists. Tests can pass null
        // and call handleEvent() themselves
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

        // Controllers are not supported yet, see issues #26 and #27
        Device lastDevice() const override { return Device::KeyboardMouse; }
        void rumble(float, float) override {}

        Result<void> setMouseCaptured(bool captured) override;

    private:
        // A mouse button, for MouseState
        struct Click {
            bool down = false;
            bool clicked = false;   // it went down since the last update()
        };

        void setInput(const Binding& input, bool down);
        void setMouseButton(int sdlButton, bool down);
        void releaseMouse();

        Window* m_window;
        SDL_Window* m_sdlWindow = nullptr;

        InputBindings m_bindings;
        ActionState m_actions{m_bindings};  // must come after the bindings it uses

        // Collected since the last update()
        MouseState m_nextMouse;
        Click m_left;
        Click m_right;
        std::optional<Binding> m_nextPressedInput;

        // What the game sees during this frame
        MouseState m_mouse;
        std::optional<Binding> m_pressedInput;
    };
} // namespace eclipse::platform
