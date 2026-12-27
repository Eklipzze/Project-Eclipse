#include <eclipse/platform/input.h>

#include <doctest/doctest.h>

#include <memory>

using namespace eclipse::platform;

TEST_CASE("Placeholder input starts with nothing pressed")
{
    const std::unique_ptr<PlaceholderInput> input = createPlaceholderInput();
    input->update();

    CHECK_FALSE(input->pressed(Action::Jump));
    CHECK_FALSE(input->held(Action::Jump));
    CHECK(input->axis(Axis::MoveForward) == 0.0f);
    CHECK(input->mouseMovement() == MouseMovement{});
    CHECK_FALSE(input->pressedInput().has_value());
    CHECK(input->context() == InputContext::OnFoot);
    CHECK(input->lastDevice() == Device::KeyboardMouse);
    CHECK_FALSE(input->bindings().all().empty());
}

TEST_CASE("Placeholder input presses an action for one frame and holds it until release")
{
    const std::unique_ptr<PlaceholderInput> input = createPlaceholderInput();

    input->press(Action::Jump);
    CHECK_FALSE(input->pressed(Action::Jump)); // nothing changes before update()

    input->update();
    CHECK(input->pressed(Action::Jump));
    CHECK(input->held(Action::Jump));
    CHECK_FALSE(input->pressed(Action::UseRightHand));

    input->update();
    CHECK_FALSE(input->pressed(Action::Jump));
    CHECK(input->held(Action::Jump));

    input->release(Action::Jump);
    input->update();
    CHECK_FALSE(input->held(Action::Jump));
}

TEST_CASE("Placeholder input does not press an action again while it is held")
{
    const std::unique_ptr<PlaceholderInput> input = createPlaceholderInput();
    input->press(Action::Jump);
    input->update();

    input->press(Action::Jump);
    input->update();

    CHECK_FALSE(input->pressed(Action::Jump));
    CHECK(input->held(Action::Jump));
}

TEST_CASE("Placeholder input reports a quick tap")
{
    const std::unique_ptr<PlaceholderInput> input = createPlaceholderInput();

    input->press(Action::Jump);
    input->release(Action::Jump);
    input->update();

    CHECK(input->pressed(Action::Jump));
    CHECK_FALSE(input->held(Action::Jump));
}

TEST_CASE("Placeholder input keeps axis values, limited to -1 to 1")
{
    const std::unique_ptr<PlaceholderInput> input = createPlaceholderInput();

    input->setAxis(Axis::MoveForward, 0.5f);
    input->setAxis(Axis::MoveRight, 5.0f);
    input->setAxis(Axis::LookUp, -5.0f);

    for (int frame = 0; frame < 2; ++frame) {
        input->update();
        CHECK(input->axis(Axis::MoveForward) == 0.5f);
        CHECK(input->axis(Axis::MoveRight) == 1.0f);
        CHECK(input->axis(Axis::LookUp) == -1.0f);
    }
}

TEST_CASE("Placeholder input adds up mouse movement for one frame")
{
    const std::unique_ptr<PlaceholderInput> input = createPlaceholderInput();

    input->moveMouse({1.0f, 2.0f});
    input->moveMouse({3.0f, 4.0f});
    input->update();
    CHECK(input->mouseMovement() == MouseMovement{4.0f, 6.0f});

    input->update();
    CHECK(input->mouseMovement() == MouseMovement{});
}

TEST_CASE("Placeholder input drops held and waiting input when the context changes")
{
    const std::unique_ptr<PlaceholderInput> input = createPlaceholderInput();
    input->press(Action::Sprint);
    input->setAxis(Axis::MoveForward, 1.0f);
    input->update();
    input->press(Action::Activate); // still waiting for update()

    input->setContext(InputContext::Menu);
    CHECK(input->context() == InputContext::Menu);
    CHECK_FALSE(input->held(Action::Sprint));

    input->update();
    CHECK_FALSE(input->held(Action::Sprint));
    CHECK_FALSE(input->pressed(Action::Activate));
    CHECK(input->axis(Axis::MoveForward) == 0.0f);

    input->press(Action::Activate);
    input->update();
    CHECK(input->pressed(Action::Activate));
}

TEST_CASE("Placeholder input changes nothing when the context stays the same")
{
    const std::unique_ptr<PlaceholderInput> input = createPlaceholderInput();
    input->press(Action::Sprint);
    input->update();

    input->setContext(InputContext::OnFoot);

    CHECK(input->held(Action::Sprint));
}

TEST_CASE("Placeholder input reports the pressed input and its device")
{
    const std::unique_ptr<PlaceholderInput> input = createPlaceholderInput();

    input->pressInput(ControllerButton::South);
    input->update();
    const bool isSouth = input->pressedInput() == Binding{ControllerButton::South};
    CHECK(isSouth);
    CHECK(input->lastDevice() == Device::Controller);

    input->update();
    CHECK_FALSE(input->pressedInput().has_value());
    CHECK(input->lastDevice() == Device::Controller); // stays until another device is used

    input->pressInput(MouseButton::Left);
    input->update();
    CHECK(input->lastDevice() == Device::KeyboardMouse);
}

TEST_CASE("Placeholder input accepts mouse capture and rumble without any devices")
{
    const std::unique_ptr<PlaceholderInput> input = createPlaceholderInput();

    CHECK(input->setMouseCaptured(true).hasValue());
    CHECK(input->setMouseCaptured(false).hasValue());
    input->rumble(1.0f, 0.5f);
}