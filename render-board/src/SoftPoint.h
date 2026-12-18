#pragma once
#include "CubeCore.h"
#include <math.h>

// Anti-aliased points that stay bright (owner, 2026-12-18). drawWuVoxel splits
// one light's worth of color over up to eight lights, so the brightest of them
// averages 41%. Here the nearest light gets the full color and the others keep
// their proportion to it. The brighter light wins over a trail or another
// point, so colors never add up to white (add = true sums them, as drawWuVoxel).
namespace SoftPoint {
    inline void plot(int x, int y, int z, CRGB color, float level, bool add = false) {
        if (level < 0.02f || x < 0 || y < 0 || z < 0 || x >= RNDR_X || y >= RNDR_Y || z >= RNDR_Z) return;
        color.nscale8(uint8_t(level * 255.0f + 0.5f));
        const CRGB existing = getVoxel(x, y, z);
        if (add) setVoxel(x, y, z, existing + color);
        else if (max(color.r, max(color.g, color.b)) > max(existing.r, max(existing.g, existing.b))) setVoxel(x, y, z, color);
    }

    // One light thick. boost 1 keeps the nearest light at full color; 0 is plain
    // anti-aliasing; between them trades brightness for a softer glide.
    inline void draw(float x, float y, float z, CRGB color, float boost = 1.0f, bool add = false) {
        const int ix = int(floorf(x)), iy = int(floorf(y)), iz = int(floorf(z));
        const float fx = x - ix, fy = y - iy, fz = z - iz;
        const float nearest = max(fx, 1 - fx) * max(fy, 1 - fy) * max(fz, 1 - fz);
        const float gain = boost == 1.0f ? 1.0f / nearest : powf(nearest, -boost);
        for (int i = 0; i < 8; ++i) {
            plot(ix + (i & 1), iy + (i >> 1 & 1), iz + (i >> 2), color,
                 gain * (i & 1 ? fx : 1 - fx) * (i & 2 ? fy : 1 - fy) * (i & 4 ? fz : 1 - fz), add);
        }
    }

    // A ball: full color inside, fading over one light at the rim.
    inline void drawBall(float x, float y, float z, float radius, CRGB color) {
        const float reach = radius + 0.5f;
        for (int vz = int(ceilf(z - reach)); vz <= int(floorf(z + reach)); ++vz)
            for (int vy = int(ceilf(y - reach)); vy <= int(floorf(y + reach)); ++vy)
                for (int vx = int(ceilf(x - reach)); vx <= int(floorf(x + reach)); ++vx) {
                    const float dx = vx - x, dy = vy - y, dz = vz - z;
                    const float squared = dx * dx + dy * dy + dz * dz;
                    if (squared < reach * reach) plot(vx, vy, vz, color, min(1.0f, reach - sqrtf(squared)));
                }
    }
}
