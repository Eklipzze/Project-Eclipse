// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/result.h>

#include <cstdint>
#include <variant>
#include <vector>
#include <optional>
#include <string>

namespace eclipse::platform {

    // Something the player can do. Game code asks about these, never about keys.
    // The hand actions use whatever that hand holds, such as a weapon, shield or spell.
    // UsePower uses the equipped Kindled Tongue word or other power.
    // Implements: PF-45, NF-10
    enum class Action : std::uint16_t {
        MoveForward, MoveBack, MoveLeft, MoveRight,
        Jump, Sprint, Sneak,
        UseRightHand, UseLeftHand, UsePower,
        Activate, ReadyWeapon,
        ToggleView, OpenMenu, Wait,
        OpenHub, OpenFavorites, OpenJournal,
        QuickSave, QuickLoad, CallHorse,
        MenuUp, MenuDown, MenuLeft, MenuRight, MenuConfirm, MenuBack
    };

    // The situation the player is in. Only the active context's bindings count.
    enum class InputContext { OnFoot, Mounted, Menu, Dialogue, Lockpicking };

    // Lets the UI show prompts that match, such as the "Press E" or "Press A"
    enum class Device { KeyboardMouse, Controller };

    // A position on the keyboard, named after the US layout. W is the same
    // physical key everywhere, even where another letter is printed on it
    enum class Key : std::uint16_t {
        A, B, C, D, E, F, G, H, I, J, K, L, M,
        N, O, P, Q, R, S, T, U, V, W, X, Y, Z,

        Digit0, Digit1, Digit2, Digit3, Digit4,
        Digit5, Digit6, Digit7, Digit8, Digit9,

        F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,

        Escape, Tab, CapsLock, Space, Enter, Backspace,
        LeftShift, RightShift, LeftCtrl, RightCtrl, LeftAlt, RightAlt,

        Up, Down, Left, Right,
        Insert, Delete, Home, End, PageUp, PageDown,

        Grave, Minus, Equals, LeftBracket, RightBracket, Backslash,
        Semicolon, Apostrophe, Comma, Period, Slash,

        Keypad0, Keypad1, Keypad2, Keypad3, Keypad4,
        Keypad5, Keypad6, Keypad7, Keypad8, Keypad9,
        KeypadPlus, KeypadMinus, KeypadMultiply, KeypadDivide,
        KeypadPeriod, KeypadEnter
    };

    // Each step of the wheel counts as one quick press
    enum class MouseButton { Left, Right, Middle, Back, Forward, WheelUp, WheelDown };

    // Face buttons are named by position, because their labels differ between
    // controllers. South is A on Xbox and Cross on PlayStation.
    // Triggers and stick directions are included so they can be bound too.
    enum class ControllerButton {
        South, East, West, North,
        LeftShoulder, RightShoulder, LeftTrigger, RightTrigger,
        LeftStickClick, RightStickClick,
        DpadUp, DpadDown, DpadLeft, DpadRight,
        Start, Back,
        LeftStickUp, LeftStickDown, LeftStickLeft, LeftStickRight,
        RightStickUp, RightStickDown, RightStickLeft, RightStickRight
    };

    // One key, mouse button or controller button
    using Binding = std::variant<Key, MouseButton, ControllerButton>;

    // Says that a binding triggers an action while a context is active
    struct ActionBinding {
        InputContext context;
        Action action;
        Binding binding;

        bool operator==(const ActionBinding&) const = default;
    };

    // The action's name in code, such as "Jump". For error messages and the settings file
    const char* actionName(Action action);

    // False for the few actions that open, confirm and leave menus. Their inputs are fixed,
    // so that players can always reach the settings and undo a mistake
    bool canRebind(Action action);

    // The device that a binding belongs to
    Device deviceOf(const Binding& binding);

    /*
    * Which input triggers each action in each context. Starts with the defaults.
    * An action has at most one binding per device in each context, and an input
    * triggers at most one action in each context.
    *
    * Implements: PF-45, NF-11
    */
    class InputBindings {
    public:
        InputBindings();

        // Every binding, in no particular order
        const std::vector<ActionBinding>& all() const { return m_bindings; }

        // Empty if the action has no binding for this device in this context
        std::optional<Binding> find(InputContext context, Action action, Device device) const;

        // Replaces the action's binding for the device that the new binding belongs to.
        // The other device keeps its binding. Fails and changes nothing if the context
        // does not use the action, or if another action in it already uses the input
        Result<void> rebind(InputContext context, Action action, Binding binding);

        // Go back to the defaults, for one context or for all of them
        void reset(InputContext context);
        void resetAll();

        // For the settings file. One line per action, such as
        // "OnFoot.Jump = Key:Space, Controller:North"
        std::string toText() const;

        // Replaces every binding with the ones in the text, which holds nothing else.
        // Whatever is missing gets its default. Lines that start with # are comments.
        // Skips lines with a mistake, and inputs that another action already uses.
        // Returns every line that was not used completely
        std::vector<std::string> fromText(const std::string& text);

    private:
        std::vector<ActionBinding> m_bindings;
    };
} // namespace eclipse::platform
