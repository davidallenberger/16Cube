#pragma once
// Drawing and steering for games played on one flat face. The picture is on
// the front and back faces at once, each reading left to right for someone
// standing in front of it. u counts rightward, z upward.
#include "CubeCore.h"
#include "GameInput.h"
#include "TextureEngine.h"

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

    // A rainbow hue at full value.
    inline CRGB fullHue(uint8_t hue) {
        CRGB c;
        hsv2rgb_rainbow(CHSV(hue, 255, 255), c);
        return PaletteUtils::fullValue(c);
    }

    inline GamepadState pad() { return GameInput::activePad(); }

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
        if (abs(x) <= GameInput::STICK_THRESHOLD && abs(y) <= GameInput::STICK_THRESHOLD) return {0, 0};
        if (abs(x) > abs(y)) return {int8_t(x > 0 ? 1 : -1), 0};
        return {0, int8_t(y > 0 ? -1 : 1)};
    }
}
