#pragma once
#include "TestDemo.h"
#include "CubeCore.h"
#include "GeometryEngine.h"
#include "TextureEngine.h"

// Trials (owner, 2026-12-26): the tumbling Cylinder and Hemispheres with a
// cleaner edge, to compare with the originals on the BurnCube. Size, turning
// and colors are the originals' (Shapes.h, GeometryEngine.h). Only the edge
// differs: theirs fades over about two lights in three steps, this one over
// one light and evenly.
struct SmoothSolids {
    enum class Solid : uint8_t { Cylinder, Hemispheres };

    static void draw(Solid solid, GeometryEngine::Point3 angles, CRGB ends, CRGB body) {
        const GeometryEngine::TumbleRotation turn(angles);
        const bool cylinder = solid == Solid::Cylinder;
        const float halfHeight = 7.5f, radius = cylinder ? 7.0f * 0.707106f : 7.5f;
        for (uint8_t x = 0; x < RNDR_X; ++x)
            for (uint8_t y = 0; y < RNDR_Y; ++y)
                for (uint8_t z = 0; z < RNDR_Z; ++z) {
                    const GeometryEngine::Point3 p = turn.apply({x - RNDR_CX, y - RNDR_CY, z - RNDR_CZ});
                    const float cap = fabsf(p.z) - halfHeight; // Negative inside, in lights.
                    if (cap >= 0.5f) continue;
                    // Hemispheres: two half balls, domes touching at the center.
                    const float across = p.x * p.x + p.y * p.y + (cylinder ? 0.0f : cap * cap);
                    if (across >= (radius + 0.5f) * (radius + 0.5f)) continue;
                    const float side = sqrtf(across) - radius;
                    const float inside = 0.5f - max(side, cap);
                    if (inside <= 0.0f) continue;
                    // Cylinder takes the ends' color wherever it touches the
                    // outside of the cube, so the edge reads as the edge (owner).
                    const bool face = cylinder && (x == 0 || x == RNDR_X - 1 || y == 0 || y == RNDR_Y - 1 ||
                                                   z == 0 || z == RNDR_Z - 1);
                    CRGB color = cap > side || face ? ends : body;
                    if (inside < 1.0f) color.nscale8(uint8_t(inside * 255.0f));
                    setVoxel(x, y, z, color);
                }
    }

    static void animateTumbling(Solid solid, uint32_t durationMs, float tumbleSpeed, uint8_t pairIndex) {
        uint8_t count;
        const PaletteUtils::ShapeColorPair *pairs = PaletteUtils::shapeColorPairs(count);
        const PaletteUtils::ShapeColorPair &pair = pairs[pairIndex % count];
        Serial.printf("%s Smooth | Color: %s | #%02X%02X%02X / #%02X%02X%02X\n",
                      solid == Solid::Cylinder ? "Cylinder" : "Hemispheres", pair.name,
                      pair.c1.r, pair.c1.g, pair.c1.b, pair.c2.r, pair.c2.g, pair.c2.b);
        const uint32_t started = millis();
        while (TestDemo::routineTimeRemaining(uint32_t(millis() - started), durationMs)) {
            clearAll();
            draw(solid, GeometryEngine::tumbleAngles(0.2f * float(uint32_t(millis() - started)), tumbleSpeed), pair.c1, pair.c2);
            showCube();
            yield();
        }
    }
};
