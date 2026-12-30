// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/input_bindings.h>

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

using namespace eclipse::platform;

namespace {

    using Lines = std::vector<std::string>;

    // The order does not matter
    bool sameBindings(const InputBindings& a, const InputBindings& b)
    {
        return std::is_permutation(a.all().begin(), a.all().end(), b.all().begin(), b.all().end());
    }

    std::optional<Binding> keyboardMouse(const InputBindings& bindings, Action action)
    {
        return bindings.find(InputContext::OnFoot, action, Device::KeyboardMouse);
    }

    std::optional<Binding> controller(const InputBindings& bindings, Action action)
    {
        return bindings.find(InputContext::OnFoot, action, Device::Controller);
    }
} // namespace

TEST_CASE("Bindings become one line per action")
{
    const std::string text = InputBindings().toText();

    CHECK(text.find("OnFoot.Jump = Key:Space, Controller:North\n") != std::string::npos);
    CHECK(text.find("OnFoot.UseRightHand = Mouse:Left, Controller:RightTrigger\n")
          != std::string::npos);
    CHECK(text.find("OnFoot.QuickSave = Key:F5\n") != std::string::npos); // keyboard only
    CHECK(text.find("Unknown") == std::string::npos);
}

TEST_CASE("Turning bindings into text and back gives the same bindings")
{
    InputBindings bindings;
    REQUIRE(bindings.rebind(InputContext::OnFoot, Action::Jump, Key::G).hasValue());
    REQUIRE(bindings.rebind(InputContext::OnFoot, Action::QuickSave,
                            ControllerButton::LeftShoulder).hasValue());
    REQUIRE(bindings.rebind(InputContext::Mounted, Action::Sprint, MouseButton::Back).hasValue());

    InputBindings loaded;
    CHECK(loaded.fromText(bindings.toText()) == Lines{});
    CHECK(sameBindings(loaded, bindings));
    CHECK(loaded.toText() == bindings.toText());
}

TEST_CASE("Every input has a name that can be read back")
{
    std::vector<Binding> inputs;
    for (int i = 0; i <= static_cast<int>(Key::KeypadEnter); ++i) {
        inputs.push_back(static_cast<Key>(i));
    }
    for (int i = 0; i <= static_cast<int>(MouseButton::WheelDown); ++i) {
        inputs.push_back(static_cast<MouseButton>(i));
    }
    for (int i = 0; i <= static_cast<int>(ControllerButton::RightStickRight); ++i) {
        inputs.push_back(static_cast<ControllerButton>(i));
    }

    for (const Binding& input : inputs) {
        // Lockpicking uses only a few inputs, so nearly every other one is free.
        InputBindings bindings;
        if (!bindings.rebind(InputContext::Lockpicking, Action::MoveLeft, input).hasValue()) {
            continue; // the defaults use it, and the test above covers those
        }
        const std::string all = bindings.toText();
        const std::size_t start = all.find("Lockpicking.MoveLeft");
        const std::string text = all.substr(start, all.find('\n', start) - start);
        CAPTURE(text);
        InputBindings loaded;
        CHECK(loaded.fromText(text) == Lines{});
        CHECK(sameBindings(loaded, bindings));
    }
}

TEST_CASE("Empty text gives the defaults")
{
    InputBindings bindings;
    REQUIRE(bindings.rebind(InputContext::OnFoot, Action::Jump, Key::G).hasValue());

    CHECK(bindings.fromText("") == Lines{});
    CHECK(sameBindings(bindings, InputBindings()));
    CHECK(bindings.fromText("\n  \n\r\n") == Lines{});
}

TEST_CASE("Whatever is missing from the text keeps its default")
{
    InputBindings bindings;
    CHECK(bindings.fromText("  OnFoot.Jump=Key:G  \r\n") == Lines{}); // spaces do not matter

    CHECK(keyboardMouse(bindings, Action::Jump) == Binding{Key::G});
    CHECK(controller(bindings, Action::Jump) == Binding{ControllerButton::North});
    CHECK(keyboardMouse(bindings, Action::Sneak) == Binding{Key::LeftCtrl});
}

TEST_CASE("Lines with a mistake are skipped and the others still count")
{
    const Lines wrong{
        "hello",
        "OnFoot.Jump",
        "OnFoot.Jump =",
        "OnFoot.Jump = Key:Spcae",
        "OnFoot.Jump = Space",
        "OnFoot.Jump = Key:G, Mouse:Back",   // two for the same device
        "OnFoot.Jump = Key:G, Controller:X", // half right
        "OnFoot.Fly = Key:G",
        "Swimming.Jump = Key:G",
        "Menu.Jump = Key:G",                 // Jump is not used in menus
        "OnFoot.OpenMenu = Key:G",           // cannot be rebound
    };
    std::string text;
    for (const std::string& line : wrong) {
        text += line + "\n";
    }
    text += "OnFoot.Sneak = Key:C\n";

    InputBindings bindings;
    CHECK(bindings.fromText(text) == wrong);

    InputBindings expected;
    REQUIRE(expected.rebind(InputContext::OnFoot, Action::Sneak, Key::C).hasValue());
    CHECK(sameBindings(bindings, expected));
}

TEST_CASE("Comments are ignored")
{
    InputBindings bindings;
    CHECK(bindings.fromText("# my keys\n  # OnFoot.Jump = Key:B\nOnFoot.Jump = Key:G\n")
          == Lines{});
    CHECK(keyboardMouse(bindings, Action::Jump) == Binding{Key::G});
}


TEST_CASE("The first line counts when an action is in the text twice")
{
    InputBindings bindings;
    CHECK(bindings.fromText("OnFoot.Jump = Key:G\nOnFoot.Jump = Key:B\n")
          == Lines{"OnFoot.Jump = Key:B"});
    CHECK(keyboardMouse(bindings, Action::Jump) == Binding{Key::G});
}

TEST_CASE("Two actions can swap their inputs")
{
    InputBindings bindings;
    CHECK(bindings.fromText("OnFoot.Jump = Key:E\nOnFoot.Activate = Key:Space\n") == Lines{});
    CHECK(keyboardMouse(bindings, Action::Jump) == Binding{Key::E});
    CHECK(keyboardMouse(bindings, Action::Activate) == Binding{Key::Space});
}

TEST_CASE("An input that is already used does not affect the other device")
{
    // Activate has South, so Jump keeps its default there but still gets G.
    InputBindings bindings;
    CHECK(bindings.fromText("OnFoot.Jump = Key:G, Controller:South\n")
          == Lines{"OnFoot.Jump = Key:G, Controller:South"});
    CHECK(keyboardMouse(bindings, Action::Jump) == Binding{Key::G});
    CHECK(controller(bindings, Action::Jump) == Binding{ControllerButton::North});

    // Both inputs are used, one of them only after the other line lost its own. The line
    // is still reported once.
    CHECK(bindings.fromText("OnFoot.Jump = Key:LeftCtrl, Controller:South\n"
                            "OnFoot.Sneak = Key:E\n")
          == Lines{"OnFoot.Sneak = Key:E", "OnFoot.Jump = Key:LeftCtrl, Controller:South"});
    CHECK(sameBindings(bindings, InputBindings()));
}

TEST_CASE("Two actions never end up on the same input")
{
    InputBindings bindings;

    // Both lines want G, so the first one gets it.
    CHECK(bindings.fromText("OnFoot.Jump = Key:G\nOnFoot.Sneak = Key:G\n")
          == Lines{"OnFoot.Sneak = Key:G"});
    CHECK(keyboardMouse(bindings, Action::Jump) == Binding{Key::G});
    CHECK(keyboardMouse(bindings, Action::Sneak) == Binding{Key::LeftCtrl});

    // Activate is not in the text, so it keeps E.
    CHECK(bindings.fromText("OnFoot.Jump = Key:E\n") == Lines{"OnFoot.Jump = Key:E"});
    CHECK(sameBindings(bindings, InputBindings()));

    // Half of a swap has a mistake, so Activate goes back to E and Jump cannot have it.
    CHECK(bindings.fromText("OnFoot.Jump = Key:E\nOnFoot.Activate = Key:Spcae\n")
          == Lines{"OnFoot.Activate = Key:Spcae", "OnFoot.Jump = Key:E"});
    CHECK(sameBindings(bindings, InputBindings()));

    // The menu key always works, even if another line comes first.
    CHECK(bindings.fromText("OnFoot.Jump = Key:Escape\nOnFoot.OpenMenu = Key:Escape\n")
          == Lines{"OnFoot.Jump = Key:Escape"});
    CHECK(sameBindings(bindings, InputBindings()));

    // The same input in another context is fine.
    CHECK(bindings.fromText("Mounted.Jump = Key:LeftCtrl\n") == Lines{});
}
