// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "action_state.h"

#include <doctest/doctest.h>

using namespace eclipse::platform;

TEST_CASE("An action is pressed for one frame and held until its input is let go")
{
    const InputBindings bindings;
    ActionState state(bindings);

    state.setInput(Key::Space, 1.0f);
    CHECK_FALSE(state.pressed(Action::Jump)); // nothing changes before update()

    state.update();
    CHECK(state.pressed(Action::Jump));
    CHECK(state.held(Action::Jump));
    CHECK_FALSE(state.held(Action::Sneak));

    state.setInput(Key::Space, 1.0f); // key repeat
    state.update();
    CHECK_FALSE(state.pressed(Action::Jump));
    CHECK(state.held(Action::Jump));

    state.setInput(Key::Space, 0.0f);
    state.update();
    CHECK_FALSE(state.held(Action::Jump));
}

TEST_CASE("A quick tap within one frame is still pressed")
{
    const InputBindings bindings;
    ActionState state(bindings);

    state.setInput(Key::Space, 1.0f);
    state.setInput(Key::Space, 0.0f);
    state.update();

    CHECK(state.pressed(Action::Jump));
    CHECK_FALSE(state.held(Action::Jump));

    state.update();
    CHECK_FALSE(state.pressed(Action::Jump));
}

TEST_CASE("Letting go and pressing again within one frame is a new press")
{
    const InputBindings bindings;
    ActionState state(bindings);
    state.setInput(Key::Space, 1.0f);
    state.update();

    state.setInput(Key::Space, 0.0f);
    state.setInput(Key::Space, 1.0f);
    state.update();

    CHECK(state.pressed(Action::Jump));
    CHECK(state.held(Action::Jump));
}

TEST_CASE("Two devices on the same action count as one press")
{
    const InputBindings bindings;
    ActionState state(bindings);
    state.setInput(Key::Space, 1.0f);
    state.update();

    state.setInput(ControllerButton::North, 1.0f);
    state.update();
    CHECK_FALSE(state.pressed(Action::Jump));

    state.setInput(Key::Space, 0.0f);
    state.update();
    CHECK(state.held(Action::Jump)); // the controller still holds it
}

TEST_CASE("Rebinding takes effect right away")
{
    InputBindings bindings;
    ActionState state(bindings);
    REQUIRE(bindings.rebind(InputContext::OnFoot, Action::Jump, Key::G).hasValue());

    state.setInput(Key::Space, 1.0f);
    state.update();
    CHECK_FALSE(state.pressed(Action::Jump));

    state.setInput(Key::G, 1.0f);
    state.update();
    CHECK(state.pressed(Action::Jump));
}

TEST_CASE("Only the active context's bindings count")
{
    const InputBindings bindings;
    ActionState state(bindings);
    state.setContext(InputContext::Menu);

    state.setInput(Key::E, 1.0f);
    state.update();

    CHECK(state.context() == InputContext::Menu);
    CHECK(state.pressed(Action::MenuConfirm));
    CHECK_FALSE(state.pressed(Action::Activate));
}

TEST_CASE("A button held during a context change waits until it is pressed again")
{
    const InputBindings bindings;
    ActionState state(bindings);
    state.setInput(Key::E, 1.0f);
    state.update();
    REQUIRE(state.pressed(Action::Activate));

    state.setContext(InputContext::Mounted); // uses E for the same action
    CHECK_FALSE(state.pressed(Action::Activate));
    CHECK_FALSE(state.held(Action::Activate));

    state.setInput(Key::E, 1.0f); // key repeat
    state.update();
    CHECK_FALSE(state.pressed(Action::Activate));
    CHECK_FALSE(state.held(Action::Activate));

    state.setInput(Key::E, 0.0f);
    state.setInput(Key::E, 1.0f);
    state.update();
    CHECK(state.pressed(Action::Activate));
    CHECK(state.held(Action::Activate));
}

TEST_CASE("Axes carry over when the context changes")
{
    const InputBindings bindings;
    ActionState state(bindings);
    state.setInput(Key::W, 1.0f);
    state.setInput(ControllerButton::RightStickRight, 0.75f);
    state.update();

    state.setContext(InputContext::Mounted);
    CHECK(state.axis(Axis::MoveForward) == 1.0f); // no gap before the next update()
    CHECK(state.axis(Axis::LookRight) == 0.75f);

    state.update();
    CHECK(state.axis(Axis::MoveForward) == 1.0f);
    CHECK(state.axis(Axis::LookRight) == 0.75f);
    CHECK_FALSE(state.pressed(Action::MoveForward));
}

TEST_CASE("Axes are 0 in menus and come back afterwards")
{
    const InputBindings bindings;
    ActionState state(bindings);
    state.setInput(Key::W, 1.0f);
    state.setInput(ControllerButton::RightStickUp, 1.0f);
    state.update();

    for (const InputContext context : {InputContext::Menu, InputContext::Dialogue,
                                       InputContext::Lockpicking}) {
        state.setContext(context);
        state.update();
        CHECK(state.axis(Axis::MoveForward) == 0.0f);
        CHECK(state.axis(Axis::LookUp) == 0.0f);
        CHECK_FALSE(state.pressed(Action::MenuUp)); // W must not move the selection
    }

    state.setContext(InputContext::OnFoot);
    CHECK(state.axis(Axis::MoveForward) == 1.0f);
    CHECK(state.axis(Axis::LookUp) == 1.0f);
}

TEST_CASE("A press that is still waiting is dropped when the context changes")
{
    const InputBindings bindings;
    ActionState state(bindings);
    state.setInput(Key::E, 1.0f);

    state.setContext(InputContext::Mounted);
    state.update();

    CHECK_FALSE(state.pressed(Action::Activate));
}

TEST_CASE("Setting the same context changes nothing")
{
    const InputBindings bindings;
    ActionState state(bindings);
    state.setInput(Key::Space, 1.0f);
    state.update();

    state.setContext(InputContext::OnFoot);

    CHECK(state.pressed(Action::Jump));
    CHECK(state.held(Action::Jump));
}

TEST_CASE("Keys move an axis, and opposite keys cancel out")
{
    const InputBindings bindings;
    ActionState state(bindings);

    state.setInput(Key::S, 1.0f);
    state.setInput(Key::D, 1.0f);
    state.update();
    CHECK(state.axis(Axis::MoveForward) == -1.0f);
    CHECK(state.axis(Axis::MoveRight) == 1.0f);

    state.setInput(Key::W, 1.0f);
    state.update();
    CHECK(state.axis(Axis::MoveForward) == 0.0f);
}

TEST_CASE("Sticks move an axis part of the way")
{
    const InputBindings bindings;
    ActionState state(bindings);

    state.setInput(ControllerButton::LeftStickUp, 0.25f);
    state.setInput(ControllerButton::RightStickDown, 0.75f);
    state.setInput(ControllerButton::RightStickLeft, 0.5f);
    state.update();

    CHECK(state.axis(Axis::MoveForward) == 0.25f);
    CHECK_FALSE(state.held(Action::MoveForward)); // not pushed far enough to count as down
    CHECK(state.axis(Axis::LookUp) == -0.75f);
    CHECK(state.axis(Axis::LookRight) == -0.5f);
}

TEST_CASE("Axis values stay within -1 to 1")
{
    const InputBindings bindings;
    ActionState state(bindings);

    state.setInput(Key::W, 1.0f);
    state.setInput(ControllerButton::LeftStickUp, 1.0f);
    state.setInput(ControllerButton::RightStickUp, 5.0f);
    state.update();

    CHECK(state.axis(Axis::MoveForward) == 1.0f);
    CHECK(state.axis(Axis::LookUp) == 1.0f);
}

TEST_CASE("Triggers do not flicker between down and up")
{
    const InputBindings bindings;
    ActionState state(bindings);

    state.setInput(ControllerButton::RightTrigger, 0.45f);
    state.update();
    CHECK_FALSE(state.held(Action::UseRightHand));

    state.setInput(ControllerButton::RightTrigger, 0.55f);
    state.update();
    CHECK(state.pressed(Action::UseRightHand));

    state.setInput(ControllerButton::RightTrigger, 0.45f);
    state.setInput(ControllerButton::RightTrigger, 0.55f);
    state.update();
    CHECK_FALSE(state.pressed(Action::UseRightHand));
    CHECK(state.held(Action::UseRightHand));

    state.setInput(ControllerButton::RightTrigger, 0.35f);
    state.update();
    CHECK_FALSE(state.held(Action::UseRightHand));
}

TEST_CASE("Setting an input tells when it goes down")
{
    const InputBindings bindings;
    ActionState state(bindings);

    CHECK_FALSE(state.setInput(ControllerButton::RightTrigger, 0.3f));
    CHECK(state.setInput(ControllerButton::RightTrigger, 0.7f));
    CHECK_FALSE(state.setInput(ControllerButton::RightTrigger, 1.0f)); // already down
    CHECK_FALSE(state.setInput(ControllerButton::RightTrigger, 0.0f));
}

TEST_CASE("Releasing one device keeps the inputs of the other")
{
    const InputBindings bindings;
    ActionState state(bindings);
    state.setInput(Key::W, 1.0f);
    state.setInput(ControllerButton::North, 1.0f);
    state.setInput(ControllerButton::RightStickUp, 1.0f);
    state.update();
    REQUIRE(state.held(Action::Jump));

    state.release(Device::Controller);
    state.update();

    CHECK_FALSE(state.held(Action::Jump));
    CHECK(state.axis(Axis::LookUp) == 0.0f);
    CHECK(state.held(Action::MoveForward));
}

TEST_CASE("Releasing everything lets go of all inputs")
{
    const InputBindings bindings;
    ActionState state(bindings);
    state.setInput(Key::W, 1.0f);
    state.setInput(ControllerButton::RightStickUp, 1.0f);
    state.update();
    state.setInput(Key::Space, 1.0f); // still waiting for update()

    state.releaseAll();
    state.update();

    CHECK_FALSE(state.held(Action::MoveForward));
    CHECK_FALSE(state.pressed(Action::Jump));
    CHECK(state.axis(Axis::MoveForward) == 0.0f);
    CHECK(state.axis(Axis::LookUp) == 0.0f);

    state.setInput(Key::W, 1.0f);
    state.update();
    CHECK(state.pressed(Action::MoveForward));
}
