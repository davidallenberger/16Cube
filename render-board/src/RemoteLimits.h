#pragma once
// Brightness from the phone remote (docs/ideas/WEB_REMOTE.md). Pure
// arithmetic, host-tested by tests/remote_limits_test.cpp.
//
// The page sends a percentage; the result is 0..ceiling and can never be
// above the ceiling, whatever arrives. The ceiling is the build's
// BRIGHTNESS (64 BurnCube, 32 desktop), which this never raises. The
// FastLED power cap (POWER_CAP_AMPS) still trims each frame on top of this.
#include <stdint.h>

namespace RemoteLimits {
    constexpr uint8_t brightnessFromPercent(long percent, uint8_t ceiling) {
        return uint8_t(((percent < 0 ? 0 : percent > 100 ? 100 : percent) * long(ceiling) + 50) / 100);
    }
    static_assert(brightnessFromPercent(100, 64) == 64, "100% is the ceiling");
    static_assert(brightnessFromPercent(1000, 64) == 64, "over 100% clamps");
    static_assert(brightnessFromPercent(-5, 64) == 0, "negative clamps to 0");
    static_assert(brightnessFromPercent(50, 64) == 32, "half");

    constexpr uint16_t clampSpeedPercent(long percent) {
        return uint16_t(percent < 25 ? 25 : percent > 400 ? 400 : percent);
    }
}
