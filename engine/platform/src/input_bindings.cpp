// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/input_bindings.h>

#include <string>

namespace eclipse::platform {

    namespace {

        // One row of the defaults: an action and its input on each device
        struct DefaultBinding {
            InputContext context;
            Action action;
            Binding keyboardMouse;
            std::optional<Binding> controller;
        };

        // Short names, to keep the table readable
        using In = InputContext;
        using Do = Action;
        using Mouse = MouseButton;
        using Pad = ControllerButton;

        // For actions that controller players reach through the pause menu instead
        constexpr std::nullopt_t kKeyboardOnly = std::nullopt;

        // The right stick is left out, because it always looks around.
        const std::vector<DefaultBinding> kDefaults{
            {In::OnFoot, Do::MoveForward,   Key::W,          Pad::LeftStickUp},
            {In::OnFoot, Do::MoveBack,      Key::S,          Pad::LeftStickDown},
            {In::OnFoot, Do::MoveLeft,      Key::A,          Pad::LeftStickLeft},
            {In::OnFoot, Do::MoveRight,     Key::D,          Pad::LeftStickRight},
            {In::OnFoot, Do::Jump,          Key::Space,      Pad::North},
            {In::OnFoot, Do::Sprint,        Key::LeftShift,  Pad::LeftStickClick},
            {In::OnFoot, Do::Sneak,         Key::LeftCtrl,   Pad::RightStickClick},
            {In::OnFoot, Do::UseRightHand,  Mouse::Left,     Pad::RightTrigger},
            {In::OnFoot, Do::UseLeftHand,   Mouse::Right,    Pad::LeftTrigger},
            {In::OnFoot, Do::UsePower,      Key::Z,          Pad::RightShoulder},
            {In::OnFoot, Do::Activate,      Key::E,          Pad::South},
            {In::OnFoot, Do::ReadyWeapon,   Key::R,          Pad::West},
            {In::OnFoot, Do::ToggleView,    Key::V,          Pad::DpadDown},
            {In::OnFoot, Do::OpenMenu,      Key::Escape,     Pad::Start},
            {In::OnFoot, Do::Wait,          Key::T,          Pad::Back},
            {In::OnFoot, Do::OpenHub,       Key::Tab,        Pad::East},
            {In::OnFoot, Do::OpenFavorites, Key::Q,          Pad::DpadRight},
            {In::OnFoot, Do::OpenJournal,   Key::J,          Pad::DpadUp},
            {In::OnFoot, Do::CallHorse,     Key::H,          Pad::DpadLeft},
            {In::OnFoot, Do::QuickSave,     Key::F5,         kKeyboardOnly},
            {In::OnFoot, Do::QuickLoad,     Key::F9,         kKeyboardOnly},

            // The same as On Foot, without Sneak and CallHorse. Activate gets off the horse.
            {In::Mounted, Do::MoveForward,   Key::W,          Pad::LeftStickUp},
            {In::Mounted, Do::MoveBack,      Key::S,          Pad::LeftStickDown},
            {In::Mounted, Do::MoveLeft,      Key::A,          Pad::LeftStickLeft},
            {In::Mounted, Do::MoveRight,     Key::D,          Pad::LeftStickRight},
            {In::Mounted, Do::Jump,          Key::Space,      Pad::North},
            {In::Mounted, Do::Sprint,        Key::LeftShift,  Pad::LeftStickClick},
            {In::Mounted, Do::UseRightHand,  Mouse::Left,     Pad::RightTrigger},
            {In::Mounted, Do::UseLeftHand,   Mouse::Right,    Pad::LeftTrigger},
            {In::Mounted, Do::UsePower,      Key::Z,          Pad::RightShoulder},
            {In::Mounted, Do::Activate,      Key::E,          Pad::South},
            {In::Mounted, Do::ReadyWeapon,   Key::R,          Pad::West},
            {In::Mounted, Do::ToggleView,    Key::V,          Pad::DpadDown},
            {In::Mounted, Do::OpenMenu,      Key::Escape,     Pad::Start},
            {In::Mounted, Do::Wait,          Key::T,          Pad::Back},
            {In::Mounted, Do::OpenHub,       Key::Tab,        Pad::East},
            {In::Mounted, Do::OpenFavorites, Key::Q,          Pad::DpadRight},
            {In::Mounted, Do::OpenJournal,   Key::J,          Pad::DpadUp},
            {In::Mounted, Do::QuickSave,     Key::F5,         kKeyboardOnly},
            {In::Mounted, Do::QuickLoad,     Key::F9,         kKeyboardOnly},

            {In::Menu, Do::MenuUp,      Key::W,       Pad::LeftStickUp},
            {In::Menu, Do::MenuDown,    Key::S,       Pad::LeftStickDown},
            {In::Menu, Do::MenuLeft,    Key::A,       Pad::LeftStickLeft},
            {In::Menu, Do::MenuRight,   Key::D,       Pad::LeftStickRight},
            {In::Menu, Do::MenuConfirm, Key::E,       Pad::South},
            {In::Menu, Do::MenuBack,    Key::Escape,  Pad::East},

            {In::Dialogue, Do::MenuUp,      Key::W,       Pad::LeftStickUp},
            {In::Dialogue, Do::MenuDown,    Key::S,       Pad::LeftStickDown},
            {In::Dialogue, Do::MenuConfirm, Key::E,       Pad::South},
            {In::Dialogue, Do::MenuBack,    Key::Escape,  Pad::East},

            // Move turns the pick, and Activate turns the lock.
            {In::Lockpicking, Do::MoveLeft,  Key::A,       Pad::LeftStickLeft},
            {In::Lockpicking, Do::MoveRight, Key::D,       Pad::LeftStickRight},
            {In::Lockpicking, Do::Activate,  Key::E,       Pad::South},
            {In::Lockpicking, Do::MenuBack,  Key::Escape,  Pad::East},
        };
    } // namespace

    const char* actionName(Action action)
    {
        switch (action) {
            case Action::MoveForward:   return "MoveForward";
            case Action::MoveBack:      return "MoveBack";
            case Action::MoveLeft:      return "MoveLeft";
            case Action::MoveRight:     return "MoveRight";
            case Action::Jump:          return "Jump";
            case Action::Sprint:        return "Sprint";
            case Action::Sneak:         return "Sneak";
            case Action::UseRightHand:  return "UseRightHand";
            case Action::UseLeftHand:   return "UseLeftHand";
            case Action::UsePower:      return "UsePower";
            case Action::Activate:      return "Activate";
            case Action::ReadyWeapon:   return "ReadyWeapon";
            case Action::ToggleView:    return "ToggleView";
            case Action::OpenMenu:      return "OpenMenu";
            case Action::Wait:          return "Wait";
            case Action::OpenHub:       return "OpenHub";
            case Action::OpenFavorites: return "OpenFavorites";
            case Action::OpenJournal:   return "OpenJournal";
            case Action::QuickSave:     return "QuickSave";
            case Action::QuickLoad:     return "QuickLoad";
            case Action::CallHorse:     return "CallHorse";
            case Action::MenuUp:        return "MenuUp";
            case Action::MenuDown:      return "MenuDown";
            case Action::MenuLeft:      return "MenuLeft";
            case Action::MenuRight:     return "MenuRight";
            case Action::MenuConfirm:   return "MenuConfirm";
            case Action::MenuBack:      return "MenuBack";
        }
        return "Unknown";
    }

    bool canRebind(Action action)
    {
        return action != Action::OpenMenu && action != Action::MenuConfirm
            && action != Action::MenuBack;
    }

    Device deviceOf(const Binding& binding)
    {
        return std::holds_alternative<ControllerButton>(binding) ? Device::Controller
                                                                 : Device::KeyboardMouse;
    }

    InputBindings::InputBindings()
    {
        resetAll();
    }

    std::optional<Binding> InputBindings::find(InputContext context, Action action,
                                               Device device) const
    {
        for (const ActionBinding& entry : m_bindings) {
            if (entry.context == context && entry.action == action
                && deviceOf(entry.binding) == device) {
                return entry.binding;
            }
        }
        return std::nullopt;
    }

    Result<void> InputBindings::rebind(InputContext context, Action action, Binding binding)
    {
        if (find(context, action, deviceOf(binding)) == binding) {
            return {}; // nothing to change
        }
        if (!canRebind(action)) {
            return Error{std::string(actionName(action)) + " cannot be rebound"};
        }

        bool actionIsUsed = false;
        ActionBinding* current = nullptr; // this action's binding for the same device

        // Check everything first, so that a failure changes nothing.
        for (ActionBinding& entry : m_bindings) {
            if (entry.context != context) {
                continue;
            }
            if (entry.action == action) {
                actionIsUsed = true;
                if (deviceOf(entry.binding) == deviceOf(binding)) {
                    current = &entry;
                }
            } else if (entry.binding == binding) {
                return Error{std::string("This input is already used by ")
                             + actionName(entry.action)};
            }
        }
        if (!actionIsUsed) {
            return Error{std::string(actionName(action)) + " is not used in this context"};
        }

        if (current) {
            current->binding = binding;
        } else {
            m_bindings.push_back({context, action, binding});
        }
        return {};
    }

    void InputBindings::reset(InputContext context)
    {
        std::erase_if(m_bindings, [context](const ActionBinding& entry) {
            return entry.context == context;
        });

        for (const DefaultBinding& row : kDefaults) {
            if (row.context != context) {
                continue;
            }
            m_bindings.push_back({row.context, row.action, row.keyboardMouse});
            if (row.controller) {
                m_bindings.push_back({row.context, row.action, *row.controller});
            }
        }
    }

    void InputBindings::resetAll()
    {
        for (const InputContext context : {InputContext::OnFoot, InputContext::Mounted,
                                           InputContext::Menu, InputContext::Dialogue,
                                           InputContext::Lockpicking}) {
            reset(context);
        }
    }
} // namespace eclipse::platform