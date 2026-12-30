// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "sdl_input.h"
#include "sdl_window.h"
#include "stick.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace eclipse::platform {

    namespace {

        // Less than this does not count as using a device, so that a worn trigger or a
        // bumped mouse does not change the button prompts. The mouse uses SDL's units.
        constexpr float kClearPush = 0.05f;
        constexpr float kClearMouseTravel = 20.0f;

        // Counts on from a key, for keys that have the same order in SDL and in Key
        Key keyAfter(Key first, int steps)
        {
            return static_cast<Key>(static_cast<int>(first) + steps);
        }

        // Scancodes are positions on the keyboard, just like Key.
        // Empty for keys that the game does not use, such as the Windows key.
        std::optional<Key> toKey(SDL_Scancode code)
        {
            if (code >= SDL_SCANCODE_A && code <= SDL_SCANCODE_Z) {
                return keyAfter(Key::A, code - SDL_SCANCODE_A);
            }
            if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_9) {
                return keyAfter(Key::Digit1, code - SDL_SCANCODE_1);
            }
            if (code >= SDL_SCANCODE_F1 && code <= SDL_SCANCODE_F12) {
                return keyAfter(Key::F1, code - SDL_SCANCODE_F1);
            }
            if (code >= SDL_SCANCODE_KP_1 && code <= SDL_SCANCODE_KP_9) {
                return keyAfter(Key::Keypad1, code - SDL_SCANCODE_KP_1);
            }

            switch (code) {
                // SDL puts 0 after 9, like the keyboard does.
                case SDL_SCANCODE_0:            return Key::Digit0;
                case SDL_SCANCODE_KP_0:         return Key::Keypad0;

                case SDL_SCANCODE_ESCAPE:       return Key::Escape;
                case SDL_SCANCODE_TAB:          return Key::Tab;
                case SDL_SCANCODE_CAPSLOCK:     return Key::CapsLock;
                case SDL_SCANCODE_SPACE:        return Key::Space;
                case SDL_SCANCODE_RETURN:       return Key::Enter;
                case SDL_SCANCODE_BACKSPACE:    return Key::Backspace;
                case SDL_SCANCODE_LSHIFT:       return Key::LeftShift;
                case SDL_SCANCODE_RSHIFT:       return Key::RightShift;
                case SDL_SCANCODE_LCTRL:        return Key::LeftCtrl;
                case SDL_SCANCODE_RCTRL:        return Key::RightCtrl;
                case SDL_SCANCODE_LALT:         return Key::LeftAlt;
                case SDL_SCANCODE_RALT:         return Key::RightAlt;

                case SDL_SCANCODE_UP:           return Key::Up;
                case SDL_SCANCODE_DOWN:         return Key::Down;
                case SDL_SCANCODE_LEFT:         return Key::Left;
                case SDL_SCANCODE_RIGHT:        return Key::Right;
                case SDL_SCANCODE_INSERT:       return Key::Insert;
                case SDL_SCANCODE_DELETE:       return Key::Delete;
                case SDL_SCANCODE_HOME:         return Key::Home;
                case SDL_SCANCODE_END:          return Key::End;
                case SDL_SCANCODE_PAGEUP:       return Key::PageUp;
                case SDL_SCANCODE_PAGEDOWN:     return Key::PageDown;

                case SDL_SCANCODE_GRAVE:        return Key::Grave;
                case SDL_SCANCODE_MINUS:        return Key::Minus;
                case SDL_SCANCODE_EQUALS:       return Key::Equals;
                case SDL_SCANCODE_LEFTBRACKET:  return Key::LeftBracket;
                case SDL_SCANCODE_RIGHTBRACKET: return Key::RightBracket;
                case SDL_SCANCODE_BACKSLASH:    return Key::Backslash;
                case SDL_SCANCODE_SEMICOLON:    return Key::Semicolon;
                case SDL_SCANCODE_APOSTROPHE:   return Key::Apostrophe;
                case SDL_SCANCODE_COMMA:        return Key::Comma;
                case SDL_SCANCODE_PERIOD:       return Key::Period;
                case SDL_SCANCODE_SLASH:        return Key::Slash;

                case SDL_SCANCODE_KP_PLUS:      return Key::KeypadPlus;
                case SDL_SCANCODE_KP_MINUS:     return Key::KeypadMinus;
                case SDL_SCANCODE_KP_MULTIPLY:  return Key::KeypadMultiply;
                case SDL_SCANCODE_KP_DIVIDE:    return Key::KeypadDivide;
                case SDL_SCANCODE_KP_PERIOD:    return Key::KeypadPeriod;
                case SDL_SCANCODE_KP_ENTER:     return Key::KeypadEnter;

                default:                        return std::nullopt;
            }
        }

        // Empty for buttons that the game does not use, such as the Xbox button
        std::optional<ControllerButton> toControllerButton(int sdlButton)
        {
            switch (sdlButton) {
                case SDL_GAMEPAD_BUTTON_SOUTH:          return ControllerButton::South;
                case SDL_GAMEPAD_BUTTON_EAST:           return ControllerButton::East;
                case SDL_GAMEPAD_BUTTON_WEST:           return ControllerButton::West;
                case SDL_GAMEPAD_BUTTON_NORTH:          return ControllerButton::North;
                case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:  return ControllerButton::LeftShoulder;
                case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return ControllerButton::RightShoulder;
                case SDL_GAMEPAD_BUTTON_LEFT_STICK:     return ControllerButton::LeftStickClick;
                case SDL_GAMEPAD_BUTTON_RIGHT_STICK:    return ControllerButton::RightStickClick;
                case SDL_GAMEPAD_BUTTON_DPAD_UP:        return ControllerButton::DpadUp;
                case SDL_GAMEPAD_BUTTON_DPAD_DOWN:      return ControllerButton::DpadDown;
                case SDL_GAMEPAD_BUTTON_DPAD_LEFT:      return ControllerButton::DpadLeft;
                case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:     return ControllerButton::DpadRight;
                case SDL_GAMEPAD_BUTTON_START:          return ControllerButton::Start;
                case SDL_GAMEPAD_BUTTON_BACK:           return ControllerButton::Back;
                default:                                return std::nullopt;
            }
        }

        // SDL gives -32768 to 32767 for sticks, and 0 to 32767 for triggers
        float toAmount(Sint16 sdlValue)
        {
            return static_cast<float>(sdlValue) / SDL_JOYSTICK_AXIS_MAX;
        }

        // In SDL, down is positive.
        StickPosition readStick(SDL_Gamepad* controller, SDL_GamepadAxis x, SDL_GamepadAxis y)
        {
            return applyDeadZone({toAmount(SDL_GetGamepadAxis(controller, x)),
                                  -toAmount(SDL_GetGamepadAxis(controller, y))});
        }
    } // namespace

    SdlInput::SdlInput(Window* window) : m_window(window)
    {
        if (m_window) {
            m_sdlWindow = sdlHandle(*m_window);
            setSdlEventHandler(*m_window, [this](const SDL_Event& event) { handleEvent(event); });

            // The game also works without controllers, so a failure here is fine.
            // SDL reports the ones that are already plugged in as new.
            m_controllersStarted = SDL_InitSubSystem(SDL_INIT_GAMEPAD);
        }
    }

    SdlInput::~SdlInput()
    {
        if (m_window) {
            setSdlEventHandler(*m_window, {});
        }
        for (SDL_Gamepad* controller : m_controllers) {
            SDL_CloseGamepad(controller);
        }
        if (m_controllersStarted) {
            SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
        }
    }


    void SdlInput::handleEvent(const SDL_Event& event)
    {
        switch (event.type) {
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
                if (event.key.repeat) {
                    break;
                }
                if (const std::optional<Key> key = toKey(event.key.scancode)) {
                    setInput(*key, event.key.down ? 1.0f : 0.0f);
                }
                break;

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                setMouseButton(event.button.button, event.button.down);
                break;

            case SDL_EVENT_MOUSE_WHEEL:
                m_nextMouse.wheel += event.wheel.y;
                useDevice(Device::KeyboardMouse);

                // Smooth wheels send parts of a step. integer_y is only set for whole ones.
                if (event.wheel.integer_y != 0) {
                    const MouseButton step = event.wheel.integer_y > 0 ? MouseButton::WheelUp
                                                                       : MouseButton::WheelDown;
                    setInput(step, 1.0f);
                    setInput(step, 0.0f); // a wheel cannot be held
                }
                break;

            case SDL_EVENT_MOUSE_MOTION: {
                // SDL uses its own units, which can be larger than pixels.
                const float density = m_sdlWindow ? SDL_GetWindowPixelDensity(m_sdlWindow) : 1.0f;
                m_nextMouse.cursorX = event.motion.x * density;
                m_nextMouse.cursorY = event.motion.y * density;

                // There can be several of these in one frame. In SDL, down is positive.
                m_nextMouse.movement.x += event.motion.xrel;
                m_nextMouse.movement.y -= event.motion.yrel;

                // Adds up over several frames, so that slow movements count too.
                m_mouseTravel.x += event.motion.xrel;
                m_mouseTravel.y -= event.motion.yrel;
                if (std::hypot(m_mouseTravel.x, m_mouseTravel.y) >= kClearMouseTravel) {
                    useDevice(Device::KeyboardMouse);
                }
                break;
            }

            // Keys that are let go in another program are never reported here.
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                m_hasFocus = false;
                m_actions.releaseAll();
                releaseMouse();
                m_nextPressedInput.reset();
                break;

            case SDL_EVENT_WINDOW_FOCUS_GAINED:
                m_hasFocus = true;
                break;

            case SDL_EVENT_GAMEPAD_ADDED:
                addController(SDL_OpenGamepad(event.gdevice.which));
                break;

            case SDL_EVENT_GAMEPAD_REMOVED:
                removeController(SDL_GetGamepadFromID(event.gdevice.which));
                break;

            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            case SDL_EVENT_GAMEPAD_BUTTON_UP:
                setControllerButton(SDL_GetGamepadFromID(event.gbutton.which),
                                    event.gbutton.button, event.gbutton.down);
                break;

            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                setControllerAxis(SDL_GetGamepadFromID(event.gaxis.which), event.gaxis.axis,
                                  toAmount(event.gaxis.value));
                break;

            default:
                break;
        }
    }

    void SdlInput::update()
    {
        m_actions.update();

        m_mouse = m_nextMouse;
        m_mouse.leftDown = m_left.down || m_left.clicked;
        m_mouse.rightDown = m_right.down || m_right.clicked;
        m_pressedInput = m_nextPressedInput;
        m_lastDevice = m_nextDevice;

        // These last for one frame. The cursor stays where it is.
        m_nextMouse.movement = {};
        m_nextMouse.wheel = 0.0f;
        m_left.clicked = false;
        m_right.clicked = false;
        m_nextPressedInput.reset();
    }

    void SdlInput::setContext(InputContext context)
    {
        if (context == m_actions.context()) {
            return;
        }
        m_actions.setContext(context);
        releaseMouse();

        // Only the cursor carries over into the new context.
        m_mouse.movement = {};
        m_mouse.wheel = 0.0f;
        m_mouse.leftDown = false;
        m_mouse.rightDown = false;
    }

    Result<void> SdlInput::setMouseCaptured(bool captured)
    {
        if (!SDL_SetWindowRelativeMouseMode(m_sdlWindow, captured)) {
            return Error{std::string("Failed to capture or release the mouse: ") + SDL_GetError()};
        }
        return {};
    }

    void SdlInput::rumble(float strength, float seconds)
    {
        if (!m_controller) {
            return;
        }
        const auto power = static_cast<Uint16>(std::clamp(strength, 0.0f, 1.0f) * 0xFFFF);
        // SDL stops after about a minute anyway.
        const auto milliseconds = static_cast<Uint32>(std::clamp(seconds, 0.0f, 60.0f) * 1000.0f);

        // Fails if the controller cannot rumble, and then there is nothing to do.
        SDL_RumbleGamepad(m_controller, power, power, milliseconds);
    }

    void SdlInput::setInput(const Binding& input, float amount)
    {
        if (m_actions.setInput(input, amount)) {
            m_nextPressedInput = input;
        }
        if (amount >= kClearPush) {
            useDevice(deviceOf(input));
        }
    }

    void SdlInput::useDevice(Device device)
    {
        m_nextDevice = device;
        m_mouseTravel = {};
    }

    void SdlInput::setMouseButton(int sdlButton, bool down)
    {
        const float amount = down ? 1.0f : 0.0f;
        switch (sdlButton) {
            case SDL_BUTTON_LEFT:
                setInput(MouseButton::Left, amount);
                m_left = {down, m_left.clicked || down};
                break;
            case SDL_BUTTON_RIGHT:
                setInput(MouseButton::Right, amount);
                m_right = {down, m_right.clicked || down};
                break;
            case SDL_BUTTON_MIDDLE: setInput(MouseButton::Middle, amount);  break;
            case SDL_BUTTON_X1:     setInput(MouseButton::Back, amount);    break;
            case SDL_BUTTON_X2:     setInput(MouseButton::Forward, amount); break;
            default:                break;
        }
    }

    void SdlInput::releaseMouse()
    {
        m_left = {};
        m_right = {};
        m_nextMouse.movement = {};
        m_nextMouse.wheel = 0.0f;
    }

    void SdlInput::addController(SDL_Gamepad* controller)
    {
        if (!controller) {
            return; // SDL could not open it
        }
        m_controllers.push_back(controller);
        if (!m_controller) {
            m_controller = controller;
        }
    }

    void SdlInput::removeController(SDL_Gamepad* controller)
    {
        if (!controller) {
            return; // it was never opened
        }
        std::erase(m_controllers, controller);
        if (controller == m_controller) {
            m_actions.release(Device::Controller);
            m_controller = m_controllers.empty() ? nullptr : m_controllers.front();
            useDevice(Device::KeyboardMouse);
        }
        SDL_CloseGamepad(controller);
    }

    void SdlInput::setControllerButton(SDL_Gamepad* controller, int sdlButton, bool down)
    {
        if (!m_hasFocus) {
            return;
        }
        if (down && controller != m_controller) {
            m_actions.release(Device::Controller); // the player picked up another one
            m_controller = controller;
        }
        if (controller != m_controller) {
            return;
        }
        if (const std::optional<ControllerButton> button = toControllerButton(sdlButton)) {
            setInput(*button, down ? 1.0f : 0.0f);
        }
    }

    void SdlInput::setControllerAxis(SDL_Gamepad* controller, int sdlAxis, float amount)
    {
        // SDL still reports a stick that moves back while another program is in front.
        if (!m_hasFocus || controller != m_controller) {
            return;
        }

        switch (sdlAxis) {
            // The dead zone needs both directions, so read the whole stick.
            case SDL_GAMEPAD_AXIS_LEFTX:
            case SDL_GAMEPAD_AXIS_LEFTY: {
                const StickPosition stick =
                    readStick(controller, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY);
                setInput(ControllerButton::LeftStickUp, stick.y);
                setInput(ControllerButton::LeftStickDown, -stick.y);
                setInput(ControllerButton::LeftStickLeft, -stick.x);
                setInput(ControllerButton::LeftStickRight, stick.x);
                break;
            }
            case SDL_GAMEPAD_AXIS_RIGHTX:
            case SDL_GAMEPAD_AXIS_RIGHTY: {
                const StickPosition stick =
                    readStick(controller, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY);
                setInput(ControllerButton::RightStickUp, stick.y);
                setInput(ControllerButton::RightStickDown, -stick.y);
                setInput(ControllerButton::RightStickLeft, -stick.x);
                setInput(ControllerButton::RightStickRight, stick.x);
                break;
            }
            case SDL_GAMEPAD_AXIS_LEFT_TRIGGER:
                setInput(ControllerButton::LeftTrigger, amount);
                break;
            case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER:
                setInput(ControllerButton::RightTrigger, amount);
                break;
            default:
                break;
        }
    }

    Result<std::unique_ptr<Input>> createInput(Window& window)
    {
        if (!sdlHandle(window)) {
            return Error{"Real input needs a real window. Use createPlaceholderInput() instead"};
        }
        return std::unique_ptr<Input>(std::make_unique<SdlInput>(&window));
    }
} // namespace eclipse::platform
