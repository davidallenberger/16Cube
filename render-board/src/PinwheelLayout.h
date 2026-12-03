#pragma once
// Pinwheel Arms' arm layouts (4, 6, 8 and 10 arms) and the morph between
// them, used by Swirls::animatePinwheelArms.
#include "GeometryEngine.h"

namespace PinwheelLayout {
    // Arm directions and colors for Pinwheel layout `layout` (0-3: 4, 6, 8
    // and 10 arms), `progress` 0..1 of the way in from the previous layout
    // (1 = settled). Returns the arm count, old arms still fading out
    // included (at most 10). Used by Pinwheel Arms (Swirls).
    // Each arm's rainbow color is lifted to full value before any fade
    // (owner, 2026-12-03, after a still side-by-side: the raw Rainbow
    // palette peaks at 67% on orange, yellow, teal and purple).
    inline int frame(int layout, float progress, uint8_t hue,
                     GeometryEngine::Point3 *frameDirections, CRGB *frameColors) {
        using GeometryEngine::Point3;
        constexpr float diagonal = 0.57735027f;
        constexpr float ringRadius = 0.89442719f;
        constexpr float ringHeight = 0.44721360f;
        // Tetrahedron, octahedron, cube corners, then a pentagonal
        // antiprism. Adjacent entries share a hue, pairing opposite arms
        // whenever the layout has them.
        const Point3 directions[4][10] = {
            {{diagonal, diagonal, diagonal}, {-diagonal, -diagonal, diagonal},
             {diagonal, -diagonal, -diagonal}, {-diagonal, diagonal, -diagonal}},
            {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}},
            {{diagonal, diagonal, diagonal}, {-diagonal, -diagonal, -diagonal},
             {diagonal, diagonal, -diagonal}, {-diagonal, -diagonal, diagonal},
             {diagonal, -diagonal, diagonal}, {-diagonal, diagonal, -diagonal},
             {diagonal, -diagonal, -diagonal}, {-diagonal, diagonal, diagonal}},
            {{ringRadius, 0, ringHeight}, {-ringRadius, 0, -ringHeight},
             {0.27639320f, 0.85065081f, ringHeight}, {-0.27639320f, -0.85065081f, -ringHeight},
             {-0.72360680f, 0.52573111f, ringHeight}, {0.72360680f, -0.52573111f, -ringHeight},
             {-0.72360680f, -0.52573111f, ringHeight}, {0.72360680f, 0.52573111f, -ringHeight},
             {0.27639320f, -0.85065081f, ringHeight}, {-0.27639320f, 0.85065081f, -ringHeight}}
        };
        // For each target layout, map its arms back to nearby directions in
        // the preceding layout. -1 marks a new arm.
        constexpr int8_t previousArm[4][10] = {
            {2, 6, 5, 9},
            {0, 1, 3, 2, -1, -1},
            {0, 1, 2, 3, 4, 5, -1, -1},
            {-1, -1, 0, 1, 7, 6, 3, 2, 4, 5},
        };
        const CRGBPalette16 palette(RainbowColors_p);
        const int arms = 4 + 2 * layout;
        const auto armColor = [&](int arm, int count) {
            CRGB color = ColorFromPalette(palette, uint8_t(hue + (arm / 2) * 256 / (count / 2)), 255, LINEARBLEND);
            const uint8_t peak = max(color.r, max(color.g, color.b));
            if (peak > 0) {
                color.r = uint8_t(unsigned(color.r) * 255 / peak);
                color.g = uint8_t(unsigned(color.g) * 255 / peak);
                color.b = uint8_t(unsigned(color.b) * 255 / peak);
            }
            return color;
        };
        int frameArms = arms;
        if (progress < 1.0f) {
            const int oldLayout = (layout + 3) % 4;
            const int oldArms = 4 + 2 * oldLayout;
            const float t = fmaxf(0.0f, progress);
            const float mix = t * t * (3.0f - 2.0f * t);
            const uint8_t weight = uint8_t(lroundf(255.0f * mix));
            uint16_t carried = 0;
            for (int arm = 0; arm < arms; ++arm) {
                const Point3& to = directions[layout][arm];
                const int old = previousArm[layout][arm];
                frameDirections[arm] = to;
                frameColors[arm] = armColor(arm, arms);
                if (old < 0) {
                    frameColors[arm].nscale8(weight);
                    continue;
                }
                carried |= 1u << old;
                const Point3& from = directions[oldLayout][old];
                const Point3 direction{from.x + mix * (to.x - from.x),
                                       from.y + mix * (to.y - from.y),
                                       from.z + mix * (to.z - from.z)};
                // Keep the arm's reach while its direction changes.
                const float inverseLength = 1.0f / sqrtf(direction.x * direction.x +
                                                          direction.y * direction.y +
                                                          direction.z * direction.z);
                frameDirections[arm] = {direction.x * inverseLength, direction.y * inverseLength,
                                        direction.z * inverseLength};
                frameColors[arm] = blend(armColor(old, oldArms), frameColors[arm], weight);
            }
            for (int old = 0; old < oldArms; ++old) {
                if (carried & (1u << old)) continue;
                frameDirections[frameArms] = directions[oldLayout][old];
                frameColors[frameArms] = armColor(old, oldArms);
                frameColors[frameArms++].nscale8(255 - weight);
            }
        } else {
            for (int arm = 0; arm < arms; ++arm) {
                frameDirections[arm] = directions[layout][arm];
                frameColors[arm] = armColor(arm, arms);
            }
        }
        return frameArms;
    }
}
