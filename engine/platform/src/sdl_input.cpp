#include "sdl_input.h"
#include "sdl_window.h"

#include <SDL3/SDL.h>

#include <string>

namespace eclipse::platform {

    namespace {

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
    } // namespace

    SdlInput::SdlInput(Window* window) : m_window(window)
    {
        if (m_window) {
            m_sdlWindow = sdlHandle(*m_window);
            setSdlEventHandler(*m_window, [this](const SDL_Event& event) { handleEvent(event); });
        }
    }

    SdlInput::~SdlInput()
    {
        if (m_window) {
            setSdlEventHandler(*m_window, {});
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
                    setInput(*key, event.key.down);
                }
                break;

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                setMouseButton(event.button.button, event.button.down);
                break;

            case SDL_EVENT_MOUSE_WHEEL:
                m_nextMouse.wheel += event.wheel.y;

                // Smooth wheels send parts of a step. integer_y is only set for whole ones.
                if (event.wheel.integer_y != 0) {
                    const MouseButton step = event.wheel.integer_y > 0 ? MouseButton::WheelUp
                                                                       : MouseButton::WheelDown;
                    setInput(step, true);
                    setInput(step, false); // a wheel cannot be held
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
                break;
            }

            // Keys that are let go in another program are never reported here.
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                m_actions.releaseAll();
                releaseMouse();
                m_nextPressedInput.reset();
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

    void SdlInput::setInput(const Binding& input, bool down)
    {
        m_actions.setInput(input, down ? 1.0f : 0.0f);
        if (down) {
            m_nextPressedInput = input;
        }
    }

    void SdlInput::setMouseButton(int sdlButton, bool down)
    {
        switch (sdlButton) {
            case SDL_BUTTON_LEFT:
                setInput(MouseButton::Left, down);
                m_left = {down, m_left.clicked || down};
                break;
            case SDL_BUTTON_RIGHT:
                setInput(MouseButton::Right, down);
                m_right = {down, m_right.clicked || down};
                break;
            case SDL_BUTTON_MIDDLE: setInput(MouseButton::Middle, down);  break;
            case SDL_BUTTON_X1:     setInput(MouseButton::Back, down);    break;
            case SDL_BUTTON_X2:     setInput(MouseButton::Forward, down); break;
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

    Result<std::unique_ptr<Input>> createInput(Window& window)
    {
        if (!sdlHandle(window)) {
            return Error{"Real input needs a real window. Use createPlaceholderInput() instead"};
        }
        return std::unique_ptr<Input>(std::make_unique<SdlInput>(&window));
    }
} // namespace eclipse::platform
