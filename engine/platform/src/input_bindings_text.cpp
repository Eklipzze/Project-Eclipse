// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/input_bindings.h>

#include <algorithm>
#include <cstddef>
#include <sstream>

namespace eclipse::platform {

    namespace {

        template <typename T>
        struct Named {
            T value;
            const char* name;
        };

        // The names are saved in players' settings files, so never change one.
        const std::vector<Named<InputContext>> kContexts{
            {InputContext::OnFoot, "OnFoot"}, {InputContext::Mounted, "Mounted"},
            {InputContext::Menu, "Menu"}, {InputContext::Dialogue, "Dialogue"},
            {InputContext::Lockpicking, "Lockpicking"},
        };

        const std::vector<Named<Key>> kKeys{
            {Key::A, "A"}, {Key::B, "B"}, {Key::C, "C"}, {Key::D, "D"}, {Key::E, "E"},
            {Key::F, "F"}, {Key::G, "G"}, {Key::H, "H"}, {Key::I, "I"}, {Key::J, "J"},
            {Key::K, "K"}, {Key::L, "L"}, {Key::M, "M"}, {Key::N, "N"}, {Key::O, "O"},
            {Key::P, "P"}, {Key::Q, "Q"}, {Key::R, "R"}, {Key::S, "S"}, {Key::T, "T"},
            {Key::U, "U"}, {Key::V, "V"}, {Key::W, "W"}, {Key::X, "X"}, {Key::Y, "Y"},
            {Key::Z, "Z"},

            {Key::Digit0, "Digit0"}, {Key::Digit1, "Digit1"}, {Key::Digit2, "Digit2"},
            {Key::Digit3, "Digit3"}, {Key::Digit4, "Digit4"}, {Key::Digit5, "Digit5"},
            {Key::Digit6, "Digit6"}, {Key::Digit7, "Digit7"}, {Key::Digit8, "Digit8"},
            {Key::Digit9, "Digit9"},

            {Key::F1, "F1"}, {Key::F2, "F2"}, {Key::F3, "F3"}, {Key::F4, "F4"},
            {Key::F5, "F5"}, {Key::F6, "F6"}, {Key::F7, "F7"}, {Key::F8, "F8"},
            {Key::F9, "F9"}, {Key::F10, "F10"}, {Key::F11, "F11"}, {Key::F12, "F12"},

            {Key::Escape, "Escape"}, {Key::Tab, "Tab"}, {Key::CapsLock, "CapsLock"},
            {Key::Space, "Space"}, {Key::Enter, "Enter"}, {Key::Backspace, "Backspace"},
            {Key::LeftShift, "LeftShift"}, {Key::RightShift, "RightShift"},
            {Key::LeftCtrl, "LeftCtrl"}, {Key::RightCtrl, "RightCtrl"},
            {Key::LeftAlt, "LeftAlt"}, {Key::RightAlt, "RightAlt"},

            {Key::Up, "Up"}, {Key::Down, "Down"}, {Key::Left, "Left"}, {Key::Right, "Right"},
            {Key::Insert, "Insert"}, {Key::Delete, "Delete"}, {Key::Home, "Home"},
            {Key::End, "End"}, {Key::PageUp, "PageUp"}, {Key::PageDown, "PageDown"},

            {Key::Grave, "Grave"}, {Key::Minus, "Minus"}, {Key::Equals, "Equals"},
            {Key::LeftBracket, "LeftBracket"}, {Key::RightBracket, "RightBracket"},
            {Key::Backslash, "Backslash"}, {Key::Semicolon, "Semicolon"},
            {Key::Apostrophe, "Apostrophe"}, {Key::Comma, "Comma"},
            {Key::Period, "Period"}, {Key::Slash, "Slash"},

            {Key::Keypad0, "Keypad0"}, {Key::Keypad1, "Keypad1"}, {Key::Keypad2, "Keypad2"},
            {Key::Keypad3, "Keypad3"}, {Key::Keypad4, "Keypad4"}, {Key::Keypad5, "Keypad5"},
            {Key::Keypad6, "Keypad6"}, {Key::Keypad7, "Keypad7"}, {Key::Keypad8, "Keypad8"},
            {Key::Keypad9, "Keypad9"}, {Key::KeypadPlus, "KeypadPlus"},
            {Key::KeypadMinus, "KeypadMinus"}, {Key::KeypadMultiply, "KeypadMultiply"},
            {Key::KeypadDivide, "KeypadDivide"}, {Key::KeypadPeriod, "KeypadPeriod"},
            {Key::KeypadEnter, "KeypadEnter"},
        };

        const std::vector<Named<MouseButton>> kMouseButtons{
            {MouseButton::Left, "Left"}, {MouseButton::Right, "Right"},
            {MouseButton::Middle, "Middle"}, {MouseButton::Back, "Back"},
            {MouseButton::Forward, "Forward"}, {MouseButton::WheelUp, "WheelUp"},
            {MouseButton::WheelDown, "WheelDown"},
        };

        const std::vector<Named<ControllerButton>> kControllerButtons{
            {ControllerButton::South, "South"}, {ControllerButton::East, "East"},
            {ControllerButton::West, "West"}, {ControllerButton::North, "North"},
            {ControllerButton::LeftShoulder, "LeftShoulder"},
            {ControllerButton::RightShoulder, "RightShoulder"},
            {ControllerButton::LeftTrigger, "LeftTrigger"},
            {ControllerButton::RightTrigger, "RightTrigger"},
            {ControllerButton::LeftStickClick, "LeftStickClick"},
            {ControllerButton::RightStickClick, "RightStickClick"},
            {ControllerButton::DpadUp, "DpadUp"}, {ControllerButton::DpadDown, "DpadDown"},
            {ControllerButton::DpadLeft, "DpadLeft"}, {ControllerButton::DpadRight, "DpadRight"},
            {ControllerButton::Start, "Start"}, {ControllerButton::Back, "Back"},
            {ControllerButton::LeftStickUp, "LeftStickUp"},
            {ControllerButton::LeftStickDown, "LeftStickDown"},
            {ControllerButton::LeftStickLeft, "LeftStickLeft"},
            {ControllerButton::LeftStickRight, "LeftStickRight"},
            {ControllerButton::RightStickUp, "RightStickUp"},
            {ControllerButton::RightStickDown, "RightStickDown"},
            {ControllerButton::RightStickLeft, "RightStickLeft"},
            {ControllerButton::RightStickRight, "RightStickRight"},
        };

        template <typename T>
        std::string nameOf(const std::vector<Named<T>>& list, T value)
        {
            for (const Named<T>& entry : list) {
                if (entry.value == value) {
                    return entry.name;
                }
            }
            return "Unknown";
        }

        // Such as "OnFoot.Jump"
        std::string actionText(InputContext context, Action action)
        {
            return nameOf(kContexts, context) + "." + actionName(action);
        }

        // Such as "Key:Space"
        std::string bindingText(const Binding& binding)
        {
            if (const Key* key = std::get_if<Key>(&binding)) {
                return "Key:" + nameOf(kKeys, *key);
            }
            if (const MouseButton* button = std::get_if<MouseButton>(&binding)) {
                return "Mouse:" + nameOf(kMouseButtons, *button);
            }
            return "Controller:" + nameOf(kControllerButtons, std::get<ControllerButton>(binding));
        }

        // The opposite of bindingText(). Empty if there is no such input
        std::optional<Binding> findBinding(const std::string& text)
        {
            for (const auto& entry : kKeys) {
                if (bindingText(entry.value) == text) {
                    return entry.value;
                }
            }
            for (const auto& entry : kMouseButtons) {
                if (bindingText(entry.value) == text) {
                    return entry.value;
                }
            }
            for (const auto& entry : kControllerButtons) {
                if (bindingText(entry.value) == text) {
                    return entry.value;
                }
            }
            return std::nullopt;
        }

        std::string withoutSpacesAround(const std::string& text)
        {
            const char* spaces = " \t\r";
            const std::size_t first = text.find_first_not_of(spaces);
            if (first == std::string::npos) {
                return "";
            }
            return text.substr(first, text.find_last_not_of(spaces) - first + 1);
        }

        bool contains(const std::vector<ActionBinding>& bindings, const ActionBinding& entry)
        {
            return std::find(bindings.begin(), bindings.end(), entry) != bindings.end();
        }

        // One line of the text, and the bindings it asks for
        struct Line {
            std::string text;
            std::vector<ActionBinding> bindings;
        };

        // Empty if the line has a mistake
        std::optional<Line> readLine(const std::string& text,
                                     const std::vector<ActionBinding>& defaults)
        {
            const std::size_t equals = text.find('=');
            if (equals == std::string::npos) {
                return std::nullopt;
            }

            // The defaults have every action of every context.
            const std::string name = withoutSpacesAround(text.substr(0, equals));
            const auto action =
                std::find_if(defaults.begin(), defaults.end(), [&](const ActionBinding& entry) {
                    return actionText(entry.context, entry.action) == name;
                });
            if (action == defaults.end()) {
                return std::nullopt;
            }

            Line line{text, {}};
            std::istringstream inputs(text.substr(equals + 1));
            std::string input;
            while (std::getline(inputs, input, ',')) {
                const std::optional<Binding> binding = findBinding(withoutSpacesAround(input));
                if (!binding) {
                    return std::nullopt;
                }
                for (const ActionBinding& other : line.bindings) {
                    if (deviceOf(other.binding) == deviceOf(*binding)) {
                        return std::nullopt; // only one per device
                    }
                }
                const ActionBinding entry{action->context, action->action, *binding};
                if (!canRebind(entry.action) && !contains(defaults, entry)) {
                    return std::nullopt;
                }
                line.bindings.push_back(entry);
            }
            if (line.bindings.empty()) {
                return std::nullopt;
            }
            return line;
        }

        // Replaces the action's binding for the same device, or adds it if there is none
        void setBinding(std::vector<ActionBinding>& bindings, const ActionBinding& entry)
        {
            for (ActionBinding& current : bindings) {
                if (current.context == entry.context && current.action == entry.action
                    && deviceOf(current.binding) == deviceOf(entry.binding)) {
                    current.binding = entry.binding;
                    return;
                }
            }
            bindings.push_back(entry);
        }

        // True if another action in the same context has the same input
        bool isTaken(const std::vector<ActionBinding>& bindings, const ActionBinding& entry)
        {
            return std::any_of(bindings.begin(), bindings.end(), [&](const ActionBinding& other) {
                return other.context == entry.context && other.binding == entry.binding
                    && other.action != entry.action;
            });
        }
    } // namespace

    std::string InputBindings::toText() const
    {
        std::string text;
        for (const ActionBinding& entry : m_bindings) {
            const std::optional<Binding> keyboardMouse =
                find(entry.context, entry.action, Device::KeyboardMouse);
            const std::optional<Binding> controller =
                find(entry.context, entry.action, Device::Controller);

            // An action with both is in the list twice, but gets only one line.
            if (keyboardMouse && entry.binding != *keyboardMouse) {
                continue;
            }
            text += actionText(entry.context, entry.action) + " = " + bindingText(entry.binding);
            if (keyboardMouse && controller) {
                text += ", " + bindingText(*controller);
            }
            text += "\n";
        }
        return text;
    }

    std::vector<std::string> InputBindings::fromText(const std::string& text)
    {
        const std::vector<ActionBinding> defaults = InputBindings().all();
        std::vector<Line> lines;
        std::vector<std::string> skipped;

        std::istringstream stream(text);
        std::string lineText;
        while (std::getline(stream, lineText)) {
            lineText = withoutSpacesAround(lineText);
            if (lineText.empty() || lineText.front() == '#') {
                continue;
            }

            const std::optional<Line> line = readLine(lineText, defaults);
            const bool isRepeated = line && std::any_of(lines.begin(), lines.end(),
                [&](const Line& other) {
                    return other.bindings[0].context == line->bindings[0].context
                        && other.bindings[0].action == line->bindings[0].action;
                });
            if (!line || isRepeated) {
                skipped.push_back(lineText);
            } else {
                lines.push_back(*line);
            }
        }

        // Use all lines at once, because two actions may have swapped their inputs. While
        // an input is used twice, take it out of the last line that causes it and start
        // again. This always ends, because the defaults never use an input twice.
        while (true) {
            m_bindings = defaults;
            for (const Line& line : lines) {
                for (const ActionBinding& entry : line.bindings) {
                    setBinding(m_bindings, entry);
                }
            }

            const auto clashes = [&](const ActionBinding& entry) {
                return !contains(defaults, entry) && isTaken(m_bindings, entry);
            };
            const auto found = std::find_if(lines.rbegin(), lines.rend(), [&](const Line& line) {
                return std::any_of(line.bindings.begin(), line.bindings.end(), clashes);
            });
            if (found == lines.rend()) {
                return skipped;
            }

            // The line's input for the other device still counts.
            std::erase_if(found->bindings, clashes);
            if (std::find(skipped.begin(), skipped.end(), found->text) == skipped.end()) {
                skipped.push_back(found->text);
            }
        }
    }
} // namespace eclipse::platform
