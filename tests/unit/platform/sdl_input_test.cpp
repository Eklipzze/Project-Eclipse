// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "sdl_input.h"

#include <eclipse/platform/window.h>

#include <doctest/doctest.h>

#include <SDL3/SDL.h>

#include <cstddef>
#include <initializer_list>
#include <set>

using namespace eclipse::platform;

namespace {

    void sendKey(SdlInput& input, SDL_Scancode code, bool down, bool repeat = false)
    {
        SDL_Event event{};
        event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        event.key.scancode = code;
        event.key.down = down;
        event.key.repeat = repeat;
        input.handleEvent(event);
    }

    void sendButton(SdlInput& input, int button, bool down)
    {
        SDL_Event event{};
        event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.button = static_cast<Uint8>(button);
        event.button.down = down;
        input.handleEvent(event);
    }

    void sendWheel(SdlInput& input, float amount, int wholeSteps)
    {
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_WHEEL;
        event.wheel.y = amount;
        event.wheel.integer_y = wholeSteps;
        input.handleEvent(event);
    }

    void sendMotion(SdlInput& input, float x, float y, float xrel, float yrel)
    {
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_MOTION;
        event.motion.x = x;
        event.motion.y = y;
        event.motion.xrel = xrel;
        event.motion.yrel = yrel;
        input.handleEvent(event);
    }

    void sendFocusLost(SdlInput& input)
    {
        SDL_Event event{};
        event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        input.handleEvent(event);
    }

    // A pretend controller that is plugged in until unplug() or the end of the test.
    // Create it before the input, so that the input is gone first
    class TestController {
    public:
        TestController()
        {
            REQUIRE(SDL_InitSubSystem(SDL_INIT_GAMEPAD));

            SDL_VirtualJoystickDesc description;
            SDL_INIT_INTERFACE(&description);
            description.type = SDL_JOYSTICK_TYPE_GAMEPAD;
            description.naxes = SDL_GAMEPAD_AXIS_COUNT;
            description.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
            description.userdata = this;
            description.Rumble = [](void* self, Uint16 low, Uint16) {
                static_cast<TestController*>(self)->rumblePower = low;
                return true;
            };
            m_id = SDL_AttachVirtualJoystick(&description);
            REQUIRE(m_id != 0);
            m_joystick = SDL_OpenJoystick(m_id);
            REQUIRE(m_joystick);
        }
        ~TestController()
        {
            unplug();
            SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
        }
        TestController(const TestController&) = delete;
        TestController& operator=(const TestController&) = delete;

        void setButton(SDL_GamepadButton button, bool down)
        {
            REQUIRE(SDL_SetJoystickVirtualButton(m_joystick, button, down));
        }

        // Takes -1 to 1, and down is positive like in SDL. A trigger at rest is -1
        void setAxis(SDL_GamepadAxis axis, float value)
        {
            REQUIRE(SDL_SetJoystickVirtualAxis(m_joystick, axis,
                                               static_cast<Sint16>(value * SDL_JOYSTICK_AXIS_MAX)));
        }

        void unplug()
        {
            if (m_joystick) {
                SDL_CloseJoystick(m_joystick);
                SDL_DetachVirtualJoystick(m_id);
                m_joystick = nullptr;
            }
        }

        SDL_JoystickID id() const { return m_id; }

        int rumblePower = 0;

    private:
        SDL_JoystickID m_id = 0;
        SDL_Joystick* m_joystick = nullptr;
    };

    // Passes on what happened to the pretend controllers and starts a new frame. Skips
    // real controllers, so that one plugged into this computer cannot disturb the tests
    void updateFrom(SdlInput& input, std::initializer_list<const TestController*> controllers)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            for (const TestController* controller : controllers) {
                if (event.type >= SDL_EVENT_GAMEPAD_AXIS_MOTION
                    && event.type <= SDL_EVENT_GAMEPAD_REMOVED
                    && event.gdevice.which == controller->id()) {
                    input.handleEvent(event);
                }
            }
        }
        input.update();
    }
} // namespace

TEST_CASE("SDL keys press and hold actions, and key repeat is ignored")
{
    SdlInput input(nullptr);

    sendKey(input, SDL_SCANCODE_SPACE, true);
    input.update();
    CHECK(input.pressed(Action::Jump));
    CHECK(input.held(Action::Jump));
    CHECK(input.pressedInput() == Binding{Key::Space});

    sendKey(input, SDL_SCANCODE_SPACE, true, true);
    input.update();
    CHECK_FALSE(input.pressed(Action::Jump));
    CHECK(input.held(Action::Jump));
    CHECK_FALSE(input.pressedInput().has_value());

    sendKey(input, SDL_SCANCODE_SPACE, false);
    input.update();
    CHECK_FALSE(input.held(Action::Jump));
    CHECK_FALSE(input.pressedInput().has_value());
}

TEST_CASE("Every key in the Key list can be pressed")
{
    SdlInput input(nullptr);
    std::set<Binding> found;

    for (int code = 0; code < SDL_SCANCODE_COUNT; ++code) {
        sendKey(input, static_cast<SDL_Scancode>(code), true);
        input.update();
        if (input.pressedInput()) {
            CHECK(found.insert(*input.pressedInput()).second); // no key appears twice
        }
    }

    // KeypadEnter is the last one in the list.
    CHECK(found.size() == static_cast<std::size_t>(Key::KeypadEnter) + 1);
}

TEST_CASE("SDL keys match the right Key")
{
    struct Pair {
        SDL_Scancode code;
        Key key;
    };
    // The first and last of each group that is counted instead of listed.
    for (const Pair& pair : {Pair{SDL_SCANCODE_A, Key::A}, Pair{SDL_SCANCODE_Z, Key::Z},
                             Pair{SDL_SCANCODE_1, Key::Digit1}, Pair{SDL_SCANCODE_9, Key::Digit9},
                             Pair{SDL_SCANCODE_0, Key::Digit0}, Pair{SDL_SCANCODE_F1, Key::F1},
                             Pair{SDL_SCANCODE_F12, Key::F12}, Pair{SDL_SCANCODE_KP_1, Key::Keypad1},
                             Pair{SDL_SCANCODE_KP_9, Key::Keypad9},
                             Pair{SDL_SCANCODE_KP_0, Key::Keypad0}}) {
        SdlInput input(nullptr);
        sendKey(input, pair.code, true);
        input.update();
        CHECK(input.pressedInput() == Binding{pair.key});
    }
}

TEST_CASE("Every mouse button can be pressed")
{
    struct Pair {
        int sdlButton;
        MouseButton button;
    };
    for (const Pair& pair : {Pair{SDL_BUTTON_LEFT, MouseButton::Left},
                             Pair{SDL_BUTTON_RIGHT, MouseButton::Right},
                             Pair{SDL_BUTTON_MIDDLE, MouseButton::Middle},
                             Pair{SDL_BUTTON_X1, MouseButton::Back},
                             Pair{SDL_BUTTON_X2, MouseButton::Forward}}) {
        SdlInput input(nullptr);
        sendButton(input, pair.sdlButton, true);
        input.update();
        CHECK(input.pressedInput() == Binding{pair.button});
    }
}

TEST_CASE("Mouse buttons trigger actions and show in the mouse state")
{
    SdlInput input(nullptr);

    sendButton(input, SDL_BUTTON_LEFT, true);
    input.update();
    CHECK(input.pressed(Action::UseRightHand));
    CHECK(input.mouse().leftDown);
    CHECK_FALSE(input.mouse().rightDown);

    input.update();
    CHECK(input.held(Action::UseRightHand));
    CHECK(input.mouse().leftDown);

    sendButton(input, SDL_BUTTON_LEFT, false);
    input.update();
    CHECK_FALSE(input.held(Action::UseRightHand));
    CHECK_FALSE(input.mouse().leftDown);
}

TEST_CASE("A quick click is down for one frame")
{
    SdlInput input(nullptr);
    sendButton(input, SDL_BUTTON_RIGHT, true);
    sendButton(input, SDL_BUTTON_RIGHT, false);

    input.update();
    CHECK(input.pressed(Action::UseLeftHand));
    CHECK(input.mouse().rightDown);

    input.update();
    CHECK_FALSE(input.mouse().rightDown);
}

TEST_CASE("The wheel adds up, and each whole step is a quick press")
{
    SdlInput input(nullptr);
    REQUIRE(input.bindings().rebind(InputContext::OnFoot, Action::Jump, MouseButton::WheelUp)
                .hasValue());

    sendWheel(input, 0.5f, 0); // half a step on a smooth wheel
    input.update();
    CHECK(input.mouse().wheel == 0.5f);
    CHECK_FALSE(input.pressed(Action::Jump));

    sendWheel(input, 0.5f, 1);
    sendWheel(input, 1.0f, 1);
    input.update();
    CHECK(input.mouse().wheel == 1.5f);
    CHECK(input.pressed(Action::Jump));
    CHECK_FALSE(input.held(Action::Jump));
    CHECK(input.pressedInput() == Binding{MouseButton::WheelUp});

    sendWheel(input, -1.0f, -1);
    input.update();
    CHECK(input.mouse().wheel == -1.0f);
    CHECK_FALSE(input.pressed(Action::Jump));
    CHECK(input.pressedInput() == Binding{MouseButton::WheelDown});

    input.update();
    CHECK(input.mouse().wheel == 0.0f);
}

TEST_CASE("Mouse movement adds up over one frame, and up is positive")
{
    SdlInput input(nullptr);
    sendMotion(input, 100.0f, 50.0f, 4.0f, -2.0f);
    sendMotion(input, 103.0f, 45.0f, 3.0f, -5.0f);

    input.update();
    CHECK(input.mouse().movement == MouseMovement{7.0f, 7.0f});
    CHECK(input.mouse().cursorX == 103.0f);
    CHECK(input.mouse().cursorY == 45.0f);

    input.update();
    CHECK(input.mouse().movement == MouseMovement{});
    CHECK(input.mouse().cursorX == 103.0f); // the cursor is still there
}

TEST_CASE("Losing focus releases every input")
{
    SdlInput input(nullptr);
    sendKey(input, SDL_SCANCODE_W, true);
    sendButton(input, SDL_BUTTON_LEFT, true);
    input.update();
    REQUIRE(input.held(Action::MoveForward));
    sendKey(input, SDL_SCANCODE_SPACE, true); // still waiting for update()

    sendFocusLost(input);
    input.update();

    CHECK_FALSE(input.held(Action::MoveForward));
    CHECK(input.axis(Axis::MoveForward) == 0.0f);
    CHECK_FALSE(input.held(Action::UseRightHand));
    CHECK_FALSE(input.mouse().leftDown);
    CHECK_FALSE(input.pressed(Action::Jump));
    CHECK_FALSE(input.pressedInput().has_value());

    sendKey(input, SDL_SCANCODE_W, true); // the player is back
    input.update();
    CHECK(input.pressed(Action::MoveForward));
}

TEST_CASE("A context change lets go of the mouse but keeps the cursor")
{
    SdlInput input(nullptr);
    sendMotion(input, 100.0f, 50.0f, 4.0f, 0.0f);
    sendWheel(input, 1.0f, 1);
    sendButton(input, SDL_BUTTON_LEFT, true);
    input.update();
    sendMotion(input, 110.0f, 50.0f, 10.0f, 0.0f); // still waiting for update()

    MouseState expected;
    expected.cursorX = 100.0f;
    expected.cursorY = 50.0f;
    input.setContext(InputContext::Menu);
    CHECK(input.context() == InputContext::Menu);
    CHECK(input.mouse() == expected);

    expected.cursorX = 110.0f;
    input.update();
    CHECK(input.mouse() == expected);

    sendButton(input, SDL_BUTTON_LEFT, false);
    sendButton(input, SDL_BUTTON_LEFT, true);
    input.update();
    CHECK(input.mouse().leftDown);
}

TEST_CASE("Capturing the mouse fails clearly without a window")
{
    SdlInput input(nullptr);
    CHECK_FALSE(input.setMouseCaptured(true).hasValue());
}

TEST_CASE("Real input cannot use a placeholder window")
{
    const auto window = createPlaceholderWindow({});
    REQUIRE(window.hasValue());
    CHECK_FALSE(createInput(*window.value()).hasValue());
}


TEST_CASE("Every controller button can be pressed")
{
    TestController controller;
    SdlInput input(nullptr);
    updateFrom(input, {&controller}); // plugs it in
    std::set<Binding> found;

    for (int button = 0; button < SDL_GAMEPAD_BUTTON_COUNT; ++button) {
        controller.setButton(static_cast<SDL_GamepadButton>(button), true);
        updateFrom(input, {&controller});
        if (input.pressedInput()) {
            CHECK(found.insert(*input.pressedInput()).second); // no button appears twice
        }
    }
    CHECK(found.size() == 14); // without the triggers and stick directions
}

TEST_CASE("Controller buttons press and hold actions")
{
    TestController controller;
    SdlInput input(nullptr);
    updateFrom(input, {&controller}); // plugs it in

    controller.setButton(SDL_GAMEPAD_BUTTON_NORTH, true);
    updateFrom(input, {&controller});
    CHECK(input.pressed(Action::Jump));
    CHECK(input.held(Action::Jump));

    controller.setButton(SDL_GAMEPAD_BUTTON_NORTH, false);
    updateFrom(input, {&controller});
    CHECK_FALSE(input.held(Action::Jump));
}

TEST_CASE("Controller sticks move and look, and up is positive")
{
    TestController controller;
    SdlInput input(nullptr);
    updateFrom(input, {&controller}); // plugs it in

    controller.setAxis(SDL_GAMEPAD_AXIS_LEFTY, -1.0f);
    controller.setAxis(SDL_GAMEPAD_AXIS_RIGHTX, -1.0f);
    updateFrom(input, {&controller});
    CHECK(input.axis(Axis::MoveForward) == 1.0f);
    CHECK(input.axis(Axis::MoveRight) == 0.0f);
    CHECK(input.axis(Axis::LookRight) == -1.0f);
    CHECK(input.axis(Axis::LookUp) == 0.0f);

    // Let go. Real sticks stop near the center, not exactly on it.
    controller.setAxis(SDL_GAMEPAD_AXIS_LEFTY, -0.08f);
    controller.setAxis(SDL_GAMEPAD_AXIS_RIGHTX, -0.1f);
    updateFrom(input, {&controller});
    CHECK(input.axis(Axis::MoveForward) == 0.0f);
    CHECK(input.axis(Axis::LookRight) == 0.0f);
}

TEST_CASE("Controller triggers work as buttons and can be bound")
{
    TestController controller;
    SdlInput input(nullptr);
    updateFrom(input, {&controller}); // plugs it in

    controller.setAxis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 1.0f);
    controller.setAxis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -1.0f);
    updateFrom(input, {&controller});
    CHECK(input.pressed(Action::UseRightHand));
    CHECK_FALSE(input.held(Action::UseLeftHand));
    CHECK(input.pressedInput() == Binding{ControllerButton::RightTrigger});

    controller.setAxis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -1.0f);
    updateFrom(input, {&controller});
    CHECK_FALSE(input.held(Action::UseRightHand));
}

TEST_CASE("Unplugging the controller releases its inputs, and it can come back")
{
    TestController controller;
    SdlInput input(nullptr);
    updateFrom(input, {&controller}); // plugs it in
    controller.setButton(SDL_GAMEPAD_BUTTON_NORTH, true);
    controller.setAxis(SDL_GAMEPAD_AXIS_LEFTY, -1.0f);
    sendKey(input, SDL_SCANCODE_LSHIFT, true);
    updateFrom(input, {&controller});
    REQUIRE(input.held(Action::Jump));

    controller.unplug();
    updateFrom(input, {&controller});
    CHECK_FALSE(input.held(Action::Jump));
    CHECK(input.axis(Axis::MoveForward) == 0.0f);
    CHECK(input.held(Action::Sprint)); // the keyboard is not affected
    input.rumble(1.0f, 1.0f);          // does nothing, and must not crash

    TestController again;
    updateFrom(input, {&again});
    again.setButton(SDL_GAMEPAD_BUTTON_NORTH, true);
    updateFrom(input, {&again});
    CHECK(input.pressed(Action::Jump));
}

TEST_CASE("Pressing a button on another controller switches to it")
{
    TestController first;
    TestController second;
    SdlInput input(nullptr);
    updateFrom(input, {&first, &second}); // plugs them in
    first.setAxis(SDL_GAMEPAD_AXIS_LEFTY, -1.0f);
    second.setAxis(SDL_GAMEPAD_AXIS_LEFTX, 1.0f); // must not disturb the first one
    updateFrom(input, {&first, &second});
    CHECK(input.axis(Axis::MoveForward) == 1.0f);
    CHECK(input.axis(Axis::MoveRight) == 0.0f);

    second.setButton(SDL_GAMEPAD_BUTTON_NORTH, true);
    updateFrom(input, {&first, &second});
    CHECK(input.pressed(Action::Jump));
    CHECK(input.axis(Axis::MoveForward) == 0.0f);

    second.unplug(); // back to the first one
    first.setButton(SDL_GAMEPAD_BUTTON_SOUTH, true);
    updateFrom(input, {&first, &second});
    CHECK_FALSE(input.held(Action::Jump));
    CHECK(input.pressed(Action::Activate));
}

TEST_CASE("The controller does nothing while another program is in front")
{
    TestController controller;
    SdlInput input(nullptr);
    updateFrom(input, {&controller}); // plugs it in
    controller.setAxis(SDL_GAMEPAD_AXIS_LEFTY, -1.0f);
    updateFrom(input, {&controller});
    REQUIRE(input.held(Action::MoveForward));

    sendFocusLost(input);
    controller.setAxis(SDL_GAMEPAD_AXIS_LEFTY, -0.9f);
    controller.setButton(SDL_GAMEPAD_BUTTON_NORTH, true);
    updateFrom(input, {&controller});
    CHECK(input.axis(Axis::MoveForward) == 0.0f);
    CHECK_FALSE(input.pressed(Action::Jump));

    SDL_Event event{};
    event.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
    input.handleEvent(event);
    controller.setAxis(SDL_GAMEPAD_AXIS_LEFTY, -1.0f);
    updateFrom(input, {&controller});
    CHECK(input.axis(Axis::MoveForward) == 1.0f);
}

TEST_CASE("The controller rumbles, and the strength is limited")
{
    TestController controller;
    SdlInput input(nullptr);
    input.rumble(1.0f, 1.0f); // nothing is plugged in yet
    updateFrom(input, {&controller});

    input.rumble(0.5f, 1.0f);
    CHECK(controller.rumblePower == 0xFFFF / 2);

    input.rumble(5.0f, 1.0f);
    CHECK(controller.rumblePower == 0xFFFF);
}


TEST_CASE("The last device follows what the player uses")
{
    TestController controller;
    SdlInput input(nullptr);
    CHECK(input.lastDevice() == Device::KeyboardMouse);
    updateFrom(input, {&controller});
    CHECK(input.lastDevice() == Device::KeyboardMouse); // connecting is not using

    const auto useController = [&] {
        controller.setButton(SDL_GAMEPAD_BUTTON_SOUTH, true);
        updateFrom(input, {&controller});
        CHECK(input.lastDevice() == Device::Controller);
        controller.setButton(SDL_GAMEPAD_BUTTON_SOUTH, false);
        updateFrom(input, {&controller});
    };

    useController();
    sendKey(input, SDL_SCANCODE_W, true);
    CHECK(input.lastDevice() == Device::Controller); // nothing changes before update()
    input.update();
    CHECK(input.lastDevice() == Device::KeyboardMouse);

    useController();
    sendKey(input, SDL_SCANCODE_W, false); // letting go is not using
    input.update();
    CHECK(input.lastDevice() == Device::Controller);

    sendButton(input, SDL_BUTTON_LEFT, true);
    input.update();
    CHECK(input.lastDevice() == Device::KeyboardMouse);

    useController();
    sendWheel(input, 1.0f, 1);
    input.update();
    CHECK(input.lastDevice() == Device::KeyboardMouse);

    useController();
    sendMotion(input, 100.0f, 100.0f, 30.0f, 0.0f);
    input.update();
    CHECK(input.lastDevice() == Device::KeyboardMouse);
}

TEST_CASE("Sticks and triggers switch to the controller, but drift does not")
{
    for (const SDL_GamepadAxis axis : {SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_RIGHTY,
                                       SDL_GAMEPAD_AXIS_LEFT_TRIGGER}) {
        CAPTURE(static_cast<int>(axis));
        TestController controller;
        SdlInput input(nullptr);
        updateFrom(input, {&controller}); // plugs it in

        // A trigger at rest is -1, so -0.95 is a very slight pull.
        const bool isTrigger = axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
        controller.setAxis(axis, isTrigger ? -0.95f : 0.15f);
        updateFrom(input, {&controller});
        CHECK(input.lastDevice() == Device::KeyboardMouse);

        controller.setAxis(axis, isTrigger ? 0.0f : 0.5f);
        updateFrom(input, {&controller});
        CHECK(input.lastDevice() == Device::Controller);
    }
}

TEST_CASE("Tiny mouse movements change nothing, but a slow movement counts")
{
    TestController controller;
    SdlInput input(nullptr);
    updateFrom(input, {&controller}); // plugs it in
    controller.setButton(SDL_GAMEPAD_BUTTON_SOUTH, true);
    updateFrom(input, {&controller});

    for (int frame = 0; frame < 100; ++frame) { // shaking on the spot
        sendMotion(input, 100.0f, 100.0f, frame % 2 == 0 ? 2.0f : -2.0f, 0.0f);
        input.update();
    }
    CHECK(input.lastDevice() == Device::Controller);

    for (int frame = 0; frame < 25; ++frame) { // moving slowly in one direction
        sendMotion(input, 100.0f, 100.0f, 1.0f, 0.0f);
        input.update();
    }
    CHECK(input.lastDevice() == Device::KeyboardMouse);
}

TEST_CASE("Unplugging the controller switches to keyboard and mouse")
{
    TestController controller;
    SdlInput input(nullptr);
    updateFrom(input, {&controller}); // plugs it in
    controller.setButton(SDL_GAMEPAD_BUTTON_SOUTH, true);
    updateFrom(input, {&controller});
    REQUIRE(input.lastDevice() == Device::Controller);

    controller.unplug();
    updateFrom(input, {&controller});
    CHECK(input.lastDevice() == Device::KeyboardMouse);
}
