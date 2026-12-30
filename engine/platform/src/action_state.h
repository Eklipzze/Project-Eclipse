// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/input.h>

#include <map>
#include <optional>
#include <set>

namespace eclipse::platform {

    /*
    * Works out which actions are pressed or held, and the value of each axis from the
    * keys, buttons and sticks that are down. Knows nothing about SDL
    *
    * Implements: PF-45, NF-10
    */
    class ActionState {
    public:
        // The bindings must exist for as long as this does
        explicit ActionState(const InputBindings& bindings) : m_bindings(bindings) {}

        // Tells how far an input is pushed, from 0 to 1. Keys and buttons use only 0 and 1.
        // Call it for every change, and as often as needed within a frame.
        // Returns true if the input went down, which a slight push does not do
        bool setInput(const Binding& input, float amount);

        // Lets go of everything, for when the window loses focus
        void releaseAll();

        // Lets go of one device, for when a controller is unplugged
        void release(Device device);

        // Starts a new frame with everything that changed since the last one
        void update();

        void setContext(InputContext context);
        InputContext context() const { return m_context; }

        // These work as described in input.h
        bool pressed(Action action) const { return m_pressed.contains(action); }
        bool held(Action action) const { return m_held.contains(action); }
        float axis(Axis axis) const;

    private:
        struct InputState {
            float amount = 0.0f;
            bool down = false;
            bool ignored = false;   // it was down during a context change
        };

        // The action that an input triggers in the active context
        std::optional<Action> findAction(const Binding& input) const;

        // Treats ignored inputs as up
        bool isDown(Action action) const;

        // Axes use these. They count ignored inputs too, so movement does not stop
        float inputAmount(const Binding& input) const;
        float actionAmount(Action action) const;
        void updateAxes();

        const InputBindings& m_bindings;
        InputContext m_context = InputContext::OnFoot;

        std::map<Binding, InputState> m_inputs; // an input that is missing is up
        std::set<Action> m_nextPressed;         // pressed since the last update()

        // What the game sees during this frame
        std::set<Action> m_pressed;
        std::set<Action> m_held;
        std::map<Axis, float> m_axes;           // an axis that is missing is 0
    };
} // namespace eclipse::platform
