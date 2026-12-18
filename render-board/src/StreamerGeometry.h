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
}
