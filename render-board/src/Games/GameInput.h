#pragma once
// Reading the game pad: which player's pad to use and which directions are held.
#include "GamepadState.h"
#include "UARTReceiver.h"

namespace GameInput {
    // How far the stick must lean to count as a direction (full is 512).
    constexpr int STICK_THRESHOLD = 200;

    // Player one if there, else player two. Reads both pads every time: reading
    // clears a pad's remembered presses.
    inline GamepadState activePad() {
        const GamepadState p1 = RemoteInputs::gamepad(ROLE_MASTER);
        const GamepadState p2 = RemoteInputs::gamepad(ROLE_PLAYER_2);
        return p1.connected ? p1 : p2;
    }

    struct Directions {
        bool up, down, left, right;
    };

    // Held on the d-pad or the stick, as the player's hand sees them.
    inline Directions held(const GamepadState &pad) {
        return {pad.dpad & CubinaInput::DpadUp || pad.axisY < -STICK_THRESHOLD,
                pad.dpad & CubinaInput::DpadDown || pad.axisY > STICK_THRESHOLD,
                pad.dpad & CubinaInput::DpadLeft || pad.axisX < -STICK_THRESHOLD,
                pad.dpad & CubinaInput::DpadRight || pad.axisX > STICK_THRESHOLD};
    }

    // The same, turned to match the cube for games seen from above. The BurnCube
    // stands a quarter turn clockwise from the desktop cube.
    inline Directions heldOnCube(const GamepadState &pad) {
        const Directions hand = held(pad);
#ifdef HARDWARE_BURNCUBE
        return {hand.left, hand.right, hand.down, hand.up};
#else
        return hand;
#endif
    }
}
