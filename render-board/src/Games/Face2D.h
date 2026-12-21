#pragma once
// Drawing and steering for games played on one flat face. The picture is on
// the front and back faces at once, each reading left to right for someone
// standing in front of it. u counts rightward, z upward.
#include "CubeCore.h"
#include "UARTReceiver.h"

namespace Face2D {
    constexpr int W = RNDR_X;
    constexpr int H = RNDR_Z;

    inline void dot(int u, int z, const CRGB &c) {
        if (u < 0 || u >= W || z < 0 || z >= H) return;
#ifdef HARDWARE_BURNCUBE
        setVoxel(0, u, z, c);  // turned 90 degrees: the front is obstructed
        setVoxel(RNDR_X - 1, RNDR_Y - 1 - u, z, c);
#else
        // The desktop's front face runs right to left in x.
        setVoxel(RNDR_X - 1 - u, 0, z, c);
        setVoxel(u, RNDR_Y - 1, z, c);
#endif
    }

    // Player one if there, else player two.
    inline GamepadState pad() {
        const GamepadState p1 = RemoteInputs::gamepad(ROLE_MASTER);
        return p1.connected ? p1 : RemoteInputs::gamepad(ROLE_PLAYER_2);
    }

    struct Dir {
        int8_t du, dz;
        bool operator==(const Dir &o) const { return du == o.du && dz == o.dz; }
        explicit operator bool() const { return du || dz; }
    };
    // One of four directions, from the d-pad or the stick.
    inline Dir steer(const GamepadState &p) {
        if (!p.connected) return {0, 0};
        if (p.dpad & CubinaInput::DpadUp) return {0, 1};
        if (p.dpad & CubinaInput::DpadDown) return {0, -1};
        if (p.dpad & CubinaInput::DpadLeft) return {-1, 0};
        if (p.dpad & CubinaInput::DpadRight) return {1, 0};
        const int x = p.axisX, y = p.axisY;
        if (abs(x) <= 200 && abs(y) <= 200) return {0, 0};
        if (abs(x) > abs(y)) return {int8_t(x > 0 ? 1 : -1), 0};
        return {0, int8_t(y > 0 ? -1 : 1)};
    }
}
