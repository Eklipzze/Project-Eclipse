// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/input_bindings.h>

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <vector>

using namespace eclipse::platform;

namespace {
    // Compare here, because doctest cannot print a Binding
    bool isBound(const InputBindings& bindings, InputContext context, Action action,
        Binding expected) 
    {
        return bindings.find(context, action, deviceOf(expected)) == expected;
    }

    bool isKeyboardOnly(Action action)
    {
        return action == Action::QuickSave || action == Action::QuickLoad;
    }
} // namespace 

TEST_CASE("Default bindings never use an input twice in the same context")
{
    const InputBindings bindings;
    const std::vector<ActionBinding>& all = bindings.all();

    for (std::size_t i = 0; i < all.size(); ++i) {
        for (std::size_t j = i + 1; j < all.size(); ++j) {
            const bool conflict = all[i].context == all[j].context
                && all[i].binding == all[j].binding;

            CAPTURE(actionName(all[i].action));
            CAPTURE(actionName(all[j].action));
            CHECK_FALSE(conflict);
        }
    }
}

TEST_CASE("Default bindings cover both devices in every context")
{
    const InputBindings bindings;

    for (const ActionBinding& entry : bindings.all()) {
        const auto keyboard = bindings.find(entry.context, entry.action, Device::KeyboardMouse);
        const auto controller = bindings.find(entry.context, entry.action, Device::Controller);

        CAPTURE(actionName(entry.action));
        CHECK(keyboard.has_value());
        CHECK(controller.has_value() != isKeyboardOnly(entry.action));
    }
}

TEST_CASE("Every action has a name and is used in at least one context")
{
    const InputBindings bindings;
    const int last = static_cast<int>(Action::MenuBack); // the last action in the enum

    for (int i = 0; i <= last; ++i) {
        const Action action = static_cast<Action>(i);
        bool used = false;
        for (const ActionBinding& entry : bindings.all()) {
            used = used || entry.action == action;
        }

        CAPTURE(i);
        CHECK(std::string(actionName(action)) != "Unknown");
        CHECK(used);
    }
}

TEST_CASE("deviceOf tells which device a binding belongs to")
{
    CHECK(deviceOf(Key::Space) == Device::KeyboardMouse);
    CHECK(deviceOf(MouseButton::WheelUp) == Device::KeyboardMouse);
    CHECK(deviceOf(ControllerButton::South) == Device::Controller);
}

TEST_CASE("Rebinding changes only one device in one context")
{
    InputBindings bindings;

    REQUIRE(bindings.rebind(InputContext::OnFoot, Action::Jump, Key::G).hasValue());

    CHECK(isBound(bindings, InputContext::OnFoot, Action::Jump, Key::G));
    CHECK(isBound(bindings, InputContext::OnFoot, Action::Jump, ControllerButton::North));
    CHECK(isBound(bindings, InputContext::Mounted, Action::Jump, Key::Space));

    // Nothing uses Space on foot any more, so another action can have it.
    CHECK(bindings.rebind(InputContext::OnFoot, Action::Sneak, Key::Space).hasValue());
}

TEST_CASE("Rebinding to an input that is already used names the other action")
{
    InputBindings bindings;
    const std::vector<ActionBinding> before = bindings.all();

    const Result<void> result = bindings.rebind(InputContext::OnFoot, Action::Jump, Key::E);

    REQUIRE_FALSE(result.hasValue());
    CHECK(result.error().message == "This input is already used by Activate");
    const bool unchanged = bindings.all() == before;
    CHECK(unchanged);
}

TEST_CASE("Rebinding an action to the input it already has succeeds")
{
    InputBindings bindings;

    CHECK(bindings.rebind(InputContext::OnFoot, Action::Jump, Key::Space).hasValue());
    CHECK(isBound(bindings, InputContext::OnFoot, Action::Jump, Key::Space));
}

TEST_CASE("Rebinding fails if the context does not use the action")
{
    InputBindings bindings;

    const Result<void> result = bindings.rebind(InputContext::Menu, Action::Jump, Key::G);

    REQUIRE_FALSE(result.hasValue());
    CHECK(result.error().message == "Jump is not used in this context");
}

TEST_CASE("A keyboard-only action can be given a controller button")
{
    InputBindings bindings;
    const ControllerButton button = ControllerButton::LeftShoulder;

    REQUIRE(bindings.rebind(InputContext::OnFoot, Action::QuickSave, button).hasValue());

    CHECK(isBound(bindings, InputContext::OnFoot, Action::QuickSave, button));
    CHECK(isBound(bindings, InputContext::OnFoot, Action::QuickSave, Key::F5));
}

TEST_CASE("The same input can do different things in different contexts")
{
    const InputBindings bindings;

    CHECK(isBound(bindings, InputContext::OnFoot, Action::OpenHub, ControllerButton::East));
    CHECK(isBound(bindings, InputContext::Menu, Action::MenuBack, ControllerButton::East));
}

TEST_CASE("Resetting one context leaves the others alone")
{
    InputBindings bindings;
    REQUIRE(bindings.rebind(InputContext::OnFoot, Action::Jump, Key::G).hasValue());
    REQUIRE(bindings.rebind(InputContext::Menu, Action::MenuUp, Key::Up).hasValue());

    bindings.reset(InputContext::OnFoot);

    CHECK(isBound(bindings, InputContext::OnFoot, Action::Jump, Key::Space));
    CHECK(isBound(bindings, InputContext::Menu, Action::MenuUp, Key::Up));
}

TEST_CASE("Resetting everything restores all the defaults")
{
    InputBindings bindings;
    REQUIRE(bindings.rebind(InputContext::OnFoot, Action::Jump, Key::G).hasValue());
    REQUIRE(bindings.rebind(InputContext::Menu, Action::MenuUp, Key::Up).hasValue());

    bindings.resetAll();

    const bool isDefault = bindings.all() == InputBindings{}.all();
    CHECK(isDefault);
}

TEST_CASE("Players cannot lock themselves out of menus")
{
    InputBindings bindings;
    const std::vector<ActionBinding> before = bindings.all();

    // The actions themselves cannot change, on either device.
    const Result<void> result = bindings.rebind(InputContext::Menu, Action::MenuBack, Key::Q);
    REQUIRE_FALSE(result.hasValue());
    CHECK(result.error().message == "MenuBack cannot be rebound");
    CHECK_FALSE(bindings.rebind(InputContext::Menu, Action::MenuConfirm,
                                ControllerButton::North).hasValue());
    CHECK_FALSE(bindings.rebind(InputContext::OnFoot, Action::OpenMenu, Key::P).hasValue());

    // Other actions cannot take their inputs.
    CHECK_FALSE(bindings.rebind(InputContext::Menu, Action::MenuUp, Key::Escape).hasValue());
    CHECK_FALSE(bindings.rebind(InputContext::OnFoot, Action::Jump,
                                ControllerButton::Start).hasValue());

    const bool unchanged = bindings.all() == before;
    CHECK(unchanged);
}
