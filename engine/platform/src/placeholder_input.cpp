// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/input.h>

#include <algorithm>
#include <map>
#include <set>

namespace eclipse::platform {

    namespace {

        class PlaceholderInputImpl final : public PlaceholderInput {
        public:
            void update() override
            {
                m_current = m_next;

                // These last for one frame. Held actions and axes stay up as they are
                m_next.pressed.clear();
                m_next.mouse.movement = {};
                m_next.mouse.wheel = 0.0f;
                m_next.pressedInput.reset();
            }

            bool pressed(Action action) const override { return m_current.pressed.contains(action); }
            bool held(Action action) const override { return m_current.held.contains(action); }

            float axis(Axis axis) const override
            {
                const auto found = m_current.axes.find(axis);
                return found != m_current.axes.end() ? found->second : 0.0f;
            }

            MouseState mouse() const override { return m_current.mouse; }

            void setContext(InputContext context) override
            {
                if(context == m_context)    return;

                m_context = context;

                // Clear both frames so nothing from the old context reaches the new one.
                for (Frame* frame : {&m_current, &m_next}) {
                    frame->pressed.clear();
                    frame->held.clear();
                    frame->axes.clear();
                    frame->mouse.wheel = 0.0f;
                    frame->mouse.leftDown = false;
                    frame->mouse.rightDown = false;
                    frame->mouse.movement = {};
                }
            }

            InputContext context() const override { return m_context; }

            InputBindings& bindings() override { return m_bindings; }

            std::optional<Binding> pressedInput() const override { return m_current.pressedInput; }

            Device lastDevice() const override { return m_current.lastDevice; }

            // There is no cursor or controller, so these have nothing to do.
            Result<void> setMouseCaptured(bool) override { return {}; }
            void rumble(float, float) override {}

            void press(Action action) override
            {
                // insert() tells whether the action was up. If it was already down,
                // this is not a new press.
                if (m_next.held.insert(action).second) {
                    m_next.pressed.insert(action);
                }
            }

            void release(Action action) override { m_next.held.erase(action); }

            void setAxis(Axis axis, float value) override
            {
                m_next.axes[axis] = std::clamp(value, -1.0f, 1.0f);
            }

            void setMouse(const MouseState& mouse) override { m_next.mouse = mouse; }

            void pressInput(Binding input) override
            {
                m_next.pressedInput = input;
                m_next.lastDevice = deviceOf(input);
            }
        private:
            // Everything the input reports during one frame
            struct Frame {
                std::set<Action> pressed;
                std::set<Action> held;
                std::map<Axis, float> axes;     // an axis that is missing is 0
                MouseState mouse;
                std::optional<Binding> pressedInput;
                Device lastDevice = Device::KeyboardMouse;
            };

            Frame m_current;    // what the game sees
            Frame m_next;       // what the test has set up for the next update()
            InputContext m_context = InputContext::OnFoot;
            InputBindings m_bindings;
        };

    } // namespace

    std::unique_ptr<PlaceholderInput> createPlaceholderInput()
    {
        return std::make_unique<PlaceholderInputImpl>();
    }

} // namespace eclipse::platform
