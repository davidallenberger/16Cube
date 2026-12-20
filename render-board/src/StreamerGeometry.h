#pragma once
#include "CubeCore.h"

#include <math.h>

namespace StreamerGeometry {
    inline float getThicknessFromVolume(float volPercent) {
        float planeArea = (float)(RNDR_X * RNDR_Y);
        float targetArea = planeArea * volPercent;
        return sqrtf(targetArea) / 2.0f;
    }

    // Distance from a light to a vertical helix, in all three directions.
    // The light is at distance r from the axis; miss = its angle minus the
    // helix's angle at the light's own height; twist = radians per layer.
    // Anything about 3 lights away or more returns 3.
    inline float helixDistance(float r, float radius, float miss, float twist) {
        miss = remainderf(miss, 2.0f * float(M_PI));
        const float pull = r * radius;
        // How far up or down the nearest point of the curve is: exact for a
        // straight line, then one Newton step for the bend.
        const float steep = 1.0f + pull * twist * twist;
        if (pull * miss * miss > 9.0f * steep) return 3.0f; // Far away: skip the slow math.
        float rise = pull * twist * miss / steep;
        const float left = miss - twist * rise;
        const float slope = 1.0f + pull * twist * twist * cosf(left);
        if (slope > 0.5f) rise -= (rise - pull * twist * sinf(left)) / slope;
        const float squared = r * r + radius * radius - 2.0f * pull * cosf(miss - twist * rise) + rise * rise;
        return sqrtf(fmaxf(0.0f, squared));
    }

    // DNA Spiral Smooth's strands run around a rounded square, not a circle, to
    // fill the cube: 1 toward the faces, 1.19 times as far toward the corners.
    inline float dnaReach(float angle) {
        const float s = sinf(angle), c = cosf(angle);
        return 1.0f / sqrtf(sqrtf(s * s * s * s + c * c * c * c));
    }

    // DNA Spiral Smooth: brightness 0..1 of a light at distance r from the
    // axis. miss = its angle minus strand 1's angle at its own height (strand 2
    // is opposite). rungHeight = height measured along the moving ladder, which
    // misses one rung in four; a gap between two layers is shared by both.
    // reach = dnaReach() at the light's angle.
    inline float dnaLevel(float r, float radius, float reach, float miss, float twist, float rungHeight) {
        constexpr float strandCore = 1.15f, rungCore = 1.25f; // Fade to black over the last light; a thicker strand closes the gaps between turns.
        const float strand = strandCore - reach * helixDistance(r / reach, radius, remainderf(miss, float(M_PI)), twist);
        float rung = 0.0f;
        if (r <= radius * reach) rung = fminf(1.0f, rungCore - r * fabsf(sinf(miss))) *
                                fminf(1.0f, fabsf(remainderf(rungHeight, 4.0f)));
        return fmaxf(0.0f, fminf(1.0f, fmaxf(strand, rung)));
    }
}
