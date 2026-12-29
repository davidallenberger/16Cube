// Every d-pad and stick position, on both cubes, against the direction code the
// games each carried before Games/GameInput.h.
#include <cassert>
#include <cstdio>
#include "Games/GameInput.h"

static GamepadState pads[2];
static int reads = 0;
GamepadState RemoteInputs::gamepad(ControllerRole role) {
    ++reads;
    return pads[role == ROLE_PLAYER_2];
}

int main() {
    const int leans[] = {-512, -201, -200, 0, 200, 201, 512};
    for (int dpad = 0; dpad < 16; ++dpad) for (int x : leans) for (int y : leans) {
        GamepadState pad;
        pad.dpad = uint8_t(dpad);
        pad.axisX = int16_t(x);
        pad.axisY = int16_t(y);
        bool up = pad.dpad & CubinaInput::DpadUp || pad.axisY < -200;
        bool down = pad.dpad & CubinaInput::DpadDown || pad.axisY > 200;
        bool left = pad.dpad & CubinaInput::DpadLeft || pad.axisX < -200;
        bool right = pad.dpad & CubinaInput::DpadRight || pad.axisX > 200;
        const GameInput::Directions hand = GameInput::held(pad);
        assert(hand.up == up && hand.down == down && hand.left == left && hand.right == right);
#ifdef HARDWARE_BURNCUBE
        const bool wasUp = up;
        up = left;
        left = down;
        down = right;
        right = wasUp;
#endif
        const GameInput::Directions cube = GameInput::heldOnCube(pad);
        assert(cube.up == up && cube.down == down && cube.left == left && cube.right == right);
    }
    // Player one wins when both are there; both pads are read either way.
    pads[0].dpad = CubinaInput::DpadUp;
    pads[1].dpad = CubinaInput::DpadDown;
    pads[1].connected = true;
    assert(GameInput::activePad().dpad == CubinaInput::DpadDown);
    pads[0].connected = true;
    assert(GameInput::activePad().dpad == CubinaInput::DpadUp);
    assert(reads == 4);
    puts("Game input: directions on both cubes and the active player pass.");
}
