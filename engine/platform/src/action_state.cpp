// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "action_state.h"

#include <algorithm>

namespace eclipse::platform {

    namespace {

        // Triggers and sticks count as down from the first value, and as up below the
        // second. The gap keeps them from flickering when they rest near one value.
        constexpr float kDownAmount = 0.5f;
        constexpr float kUpAmount = 0.4f;
    } // namespace

    bool ActionState::setInput(const Binding& input, float amount)
    {
        InputState& state = m_inputs[input];
        state.amount = std::clamp(amount, 0.0f, 1.0f);

        if (!state.down && state.amount >= kDownAmount) {
            // Not a new press if the action's other input already holds it down.
            const std::optional<Action> action = findAction(input);
            if (action && !isDown(*action)) {
                m_nextPressed.insert(*action);
            }
            state.down = true;
            return true;
        }
        if (state.down && state.amount < kUpAmount) {
            state.down = false;
            state.ignored = false;
        }
        return false;
    }

    void ActionState::releaseAll()
    {
        m_inputs.clear();
        m_nextPressed.clear();
    }

    void ActionState::release(Device device)
    {
        std::erase_if(m_inputs, [device](const auto& entry) {
            return deviceOf(entry.first) == device;
        });
    }

    void ActionState::update()
    {
        m_pressed = m_nextPressed;
        m_nextPressed.clear();

        m_held.clear();
        for (const ActionBinding& entry : m_bindings.all()) {
            if (entry.context == m_context && isDown(entry.action)) {
                m_held.insert(entry.action);
            }
        }

        updateAxes();
    }

    void ActionState::setContext(InputContext context)
    {
        if (context == m_context) {
            return;
        }
        m_context = context;

        for (auto& [input, state] : m_inputs) {
            state.ignored = state.down;
        }
        m_nextPressed.clear();
        m_pressed.clear();
        m_held.clear();
        updateAxes();
    }

    float ActionState::axis(Axis axis) const
    {
        const auto found = m_axes.find(axis);
        return found != m_axes.end() ? found->second : 0.0f;
    }

    std::optional<Action> ActionState::findAction(const Binding& input) const
    {
        for (const ActionBinding& entry : m_bindings.all()) {
            if (entry.context == m_context && entry.binding == input) {
                return entry.action;
            }
        }
        return std::nullopt;
    }

    bool ActionState::isDown(Action action) const
    {
        for (const Device device : {Device::KeyboardMouse, Device::Controller}) {
            const std::optional<Binding> input = m_bindings.find(m_context, action, device);
            if (!input) {
                continue;
            }
            const auto found = m_inputs.find(*input);
            if (found != m_inputs.end() && found->second.down && !found->second.ignored) {
                return true;
            }
        }
        return false;
    }

    float ActionState::inputAmount(const Binding& input) const
    {
        const auto found = m_inputs.find(input);
        return found != m_inputs.end() ? found->second.amount : 0.0f;
    }

    float ActionState::actionAmount(Action action) const
    {
        // The input that is pushed furthest wins, so keys and stick never add up past 1.
        float amount = 0.0f;
        for (const Device device : {Device::KeyboardMouse, Device::Controller}) {
            if (const std::optional<Binding> input = m_bindings.find(m_context, action, device)) {
                amount = std::max(amount, inputAmount(*input));
            }
        }
        return amount;
    }

        void ActionState::updateAxes()
    {
        // Opposite directions cancel each other out.
        m_axes[Axis::MoveForward] =
            actionAmount(Action::MoveForward) - actionAmount(Action::MoveBack);
        m_axes[Axis::MoveRight] =
            actionAmount(Action::MoveRight) - actionAmount(Action::MoveLeft);

        // The right stick has no bindings, so keep it from turning the camera in menus.
        const bool canLook =
            m_context == InputContext::OnFoot || m_context == InputContext::Mounted;
        m_axes[Axis::LookUp] = canLook ? inputAmount(ControllerButton::RightStickUp)
                - inputAmount(ControllerButton::RightStickDown) : 0.0f;
        m_axes[Axis::LookRight] = canLook ? inputAmount(ControllerButton::RightStickRight)
                - inputAmount(ControllerButton::RightStickLeft) : 0.0f;
    }
} // namespace eclipse::platform
