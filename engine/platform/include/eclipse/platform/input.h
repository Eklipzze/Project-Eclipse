#pragma once

#include <eclipse/platform/input_bindings.h>
#include <eclipse/platform/result.h>

#include <memory>
#include <optional>

namespace eclipse::platform {
    class Window;

    // A value from -1 to 1. Positive means forward, right or up.
    // Move comes from the movement actions, look from the right stick.
    enum class Axis { MoveForward, MoveRight, LookUp, LookRight };

    // How far the mouse moved. Positive x is right and positive y is up, like Axis.
    struct MouseMovement {
        float x = 0.0f;
        float y = 0.0f;

        bool operator==(const MouseMovement&) const = default;
    };

    /*
    * Turns the keyboard, mouse and controllers into game actions.
    * Everything it reports stays the same until the next update() or setContext().
    * Use it only on the thread that created it.
    *
    * Implements: PF-45, NF-10
    */
    class Input {
    public:
        virtual ~Input() = default;

        // Starts a new frame of input. Call once per frame after Window::processEvents()
        virtual void update() = 0;

        // True for one frame when the action goes down. A quick tap can go down and up
        // within a frame, and then pressed() is true while held() is already false
        virtual bool pressed(Action action) const = 0;

        // True for as long as the action is down
        virtual bool held(Action action) const = 0;

        virtual float axis(Axis axis) const = 0;

        // Movement during the last frame. Not limited to -1 to 1 like axis(), and already
        // a distance, so do not multiply it by the frame time
        virtual MouseMovement mouseMovement() const = 0;

        // Chooses which bindings count. Inputs that are down during a change
        // do nothing in the new context until they are pressed again
        virtual void setContext(InputContext context) = 0;
        virtual InputContext context() const = 0;

        // Use this to read and change the bindings
        virtual InputBindings& bindings() = 0;

        // The key or button that went down this frame, even if no action uses it.
        // For the "press any key" step of rebinding
        virtual std::optional<Binding> pressedInput() const = 0;

        // The device the player used last, so prompts can match it
        virtual Device lastDevice() const = 0;

        // Hides the cursor and keeps it in the window, for looking around.
        // Turn it off for menus
        virtual Result<void> setMouseCaptured(bool captured) = 0;

        // Shakes the controller. Strength goes from 0 to 1.
        // Does nothing without a controller that supports it
        virtual void rumble(float strength, float seconds) = 0;
    };

    /*
    * A pretend input that tests control. Like real input, everything below
    * takes effect at the next update().
    */
    class PlaceholderInput : public Input {
    public:
        // Holds an action down until release()
        virtual void press(Action action) = 0;
        virtual void release(Action action) = 0;

        // Limits the value to -1 to 1, and keeps it until it is set again or the
        // context changes. press() does not change any axis
        virtual void setAxis(Axis axis, float value) = 0;

        // Adds to the movement of the next frame
        virtual void moveMouse(MouseMovement movement) = 0;

        // Makes pressedInput() report this for one frame, and lastDevice() its device.
        // Does not press the action it is bound to
        virtual void pressInput(Binding input) = 0;
    };

    // Reads the real devices. The window must stay open for as long as the input is used.
    // Not written yet, see issue #25
    Result<std::unique_ptr<Input>> createInput(Window& window);

    // Creates a pretend input that needs no window or devices, for tests
    // and for work that starts before the real input is finished
    std::unique_ptr<PlaceholderInput> createPlaceholderInput();

} // namespace eclipse::platform
