#pragma once

// Easing curves shared by the effects. No other project headers, so the host
// tests can include it on its own.
namespace Easing {
    // 0 to 1 with a soft start and a soft stop. Input outside 0..1 is clamped.
    inline float smoothStep(float t) {
        t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t; // No library call: some effects run this per light.
        return t * t * (3.0f - 2.0f * t);
    }
}
