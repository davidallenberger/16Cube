#pragma once
#include "Shapes.h"
#include "TestDemo.h"
#include "CubeCore.h"
#include "TextureEngine.h"
#include "GeometryEngine.h"

class Boxes {
    // One whole light every moveMs; the texture flows in between.
    template <typename Draw>
    static void animateSteps(int steps, uint32_t moveMs, TextureState &tex, Draw draw) {
        const uint32_t started = millis();
        uint32_t lastFrame = started;
        while (true) {
            const uint32_t now = millis();
            const int step = (now - started) / max(uint32_t(1), moveMs);
            if (step >= steps) return;
            tex.advance(now - lastFrame); lastFrame = now;
            clearAll(); draw(step); showCube(); yield();
        }
    }

    // Grows out of one corner to fill the cube, then shrinks into the same or
    // another corner.
    static void animateFastCornerPulse(RenderMode rMode, TextureState &tex, bool travel, uint32_t moveMs) {
        uint8_t from[3], to[3];
        for (uint8_t &high : from) high = random8(2);
        do {
            for (int axis = 0; axis < 3; ++axis) to[axis] = travel ? random8(2) : from[axis];
        } while (travel && from[0] == to[0] && from[1] == to[1] && from[2] == to[2]);

        const int dims[3] = {RNDR_X, RNDR_Y, RNDR_Z};
        const int maxSize = max(dims[0], max(dims[1], dims[2]));
        animateSteps(2 * maxSize - 1, moveMs, tex, [&](int step) {
            const bool growing = step < maxSize;
            const int size = growing ? step + 1 : 2 * maxSize - 1 - step;
            uint8_t low[3], high[3];
            for (int axis = 0; axis < 3; ++axis) {
                const bool atHigh = growing ? from[axis] : to[axis];
                low[axis] = atHigh ? max(0, dims[axis] - size) : 0;
                high[axis] = atHigh ? dims[axis] - 1 : min(dims[axis], size) - 1;
            }
            GeometryEngine::drawFastBox(low[0], low[1], low[2], high[0], high[1], high[2], rMode, tex);
        });
    }

    static void animateFastCenterPulse(RenderMode rMode, TextureState &tex, uint32_t moveMs) {
        const int dims[3] = {RNDR_X, RNDR_Y, RNDR_Z};
        const int maxRadius = max(dims[0], max(dims[1], dims[2])) / 2;
        animateSteps(2 * maxRadius + 1, moveMs, tex, [&](int step) {
            const int r = maxRadius - abs(step - maxRadius);
            uint8_t low[3], high[3];
            for (int axis = 0; axis < 3; ++axis) {
                low[axis] = max(0, (dims[axis] - 1) / 2 - r);
                high[axis] = min(dims[axis] - 1, dims[axis] / 2 + r);
            }
            GeometryEngine::drawFastBox(low[0], low[1], low[2], high[0], high[1], high[2], rMode, tex);
        });
    }

    static void animatePulseBoxSequenceInternal(uint8_t iterations, bool travel, RenderMode rMode, ShaderMode sMode, CRGBPalette16 pal, uint32_t moveMs) {
        if (iterations == 0) return;
        TextureState tex(sMode, pal, 1.0f);
        for (int i = 0; i < iterations - 1; i++) animateFastCornerPulse(rMode, tex, travel, moveMs);
        for (int i = 0; i < 2; i++) animateFastCenterPulse(rMode, tex, moveMs);
    }

public:
    // --- animateFlyingBox ---
    static void animateFlyingBox(uint32_t durationMs, uint32_t moveMs) {
        uint32_t startTime = millis();

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            bool travel = (random8(2) == 0);
            RenderMode rMode = (RenderMode)random8(3);
#if CUBINA_WEB_REMOTE
            WebRemote::publishVariant(0, "This pass", "Same corner 50%|Corner to corner 50%", travel ? 1 : 0, false);
            WebRemote::publishVariant(1, "Drawn as", "Solid|Shell|Wireframe", int(rMode), false);
#endif

            // Ask the engine for a guaranteed good aesthetic pairing
            TexturePlan plan = PaletteUtils::getRandomTexturePlan(false, rMode != RENDER_WIREFRAME);
            PaletteUtils::logTexture("Flying Box", plan);
            TextureState tex(plan.sMode, plan.palette, 1.0f);

            animateFastCornerPulse(rMode, tex, travel, moveMs);
        }
    }

    // --- animatePulseBoxSequence ---
    static void animatePulseBoxSequence(uint8_t iterations, bool travel, RenderMode rMode, CRGBPalette16 pal, ShaderMode sMode, uint32_t moveMs = 44) {
        pal = Shapes::applyShapeColorHacks(SHAPE_BOX, pal, sMode);
        animatePulseBoxSequenceInternal(iterations, travel, rMode, sMode, pal, moveMs);
    }
    //If you just pass an HTMLColorCode, it implies SOLID
    static void animatePulseBoxSequence(uint8_t iterations, bool travel, RenderMode rMode, CRGB::HTMLColorCode colorCode, uint32_t moveMs = 44) {
        animatePulseBoxSequence(iterations, travel, rMode, CRGBPalette16(CRGB(colorCode)), MODE_SOLID, moveMs);
    }
    //If you just pass a ShaderMode for something like hiphotic, it implies an ignored palette
    static void animatePulseBoxSequence(uint8_t iterations, bool travel, RenderMode rMode, ShaderMode sMode, uint32_t moveMs = 44) {
        animatePulseBoxSequence(iterations, travel, rMode, RainbowColors_p, sMode, moveMs);
    }

    // How much of light `at` a box covers along one axis, 0-255. The box reaches
    // half a light past center +/- r, so on whole lights it is fully lit.
    static uint8_t boxCoverage(int at, float center, float r) {
        return uint8_t(255.0f * constrain(r + 1.0f - fabsf(at - center), 0.0f, 1.0f) + 0.5f);
    }

    // A solid box with anti-aliased faces: a face between two layers of lights
    // fades from one to the next. Over another box it blends instead of dimming.
    static void drawSmoothBox(float x, float y, float z, float r, const TextureState &tex) {
        const auto low = [r](float center) { return uint8_t(max(0, int(ceilf(center - r - 1.0f)))); };
        const auto high = [r](float center, int size) { return uint8_t(min(size - 1, int(floorf(center + r + 1.0f)))); };
        GeometryEngine::rasterFastBox(low(x), low(y), low(z), high(x, RNDR_X), high(y, RNDR_Y), high(z, RNDR_Z),
                                      RENDER_SOLID, [&](uint8_t px, uint8_t py, uint8_t pz) {
            const uint8_t cover = scale8(scale8(boxCoverage(px, x, r), boxCoverage(py, y, r)), boxCoverage(pz, z, r));
            if (cover) setVoxel(px, py, pz, blend(getVoxel(px, py, pz), tex.getColor(px, py, pz), cover));
        });
    }

    // Three boxes, each sliding around its own rectangle, on the clock.
    // The moving faces are anti-aliased (owner, 2026-12-23, over crisp ones).
    static void animateMovingBoxes(uint32_t durationMs, float lightsPerSecond) {
        uint32_t startTime = millis();
        uint32_t lastFrame = millis();
        //float r = RNDR_X / 8.0f;
        float r = (RNDR_X > 8) ? (RNDR_X / 8.0f) : 1.5f;

        float x[3], y[3], z[3];
        float *u[3], *v[3];
        float maxU[3], maxV[3];
        uint8_t edge[3] = {0, 0, 0};

        // 1. Store the randomized plans
        TexturePlan plan[3];

        for (int i = 0; i < 3; i++) {
            x[i] = roundf(random16(r * 10, (RNDR_X - 1 - r) * 10) / 10.0f);
            y[i] = roundf(random16(r * 10, (RNDR_Y - 1 - r) * 10) / 10.0f);
            z[i] = roundf(random16(r * 10, (RNDR_Z - 1 - r) * 10) / 10.0f);

            // Generate a guaranteed good shader/palette pairing for each box
            plan[i] = PaletteUtils::getRandomTexturePlan(false, true);
            PaletteUtils::logTexture("Moving Boxes", plan[i], i + 1);
            bool reverse = (random8(2) == 0);

            if (i == 0) {
                u[i] = reverse ? &y[i] : &x[i]; v[i] = reverse ? &x[i] : &y[i];
                maxU[i] = reverse ? (RNDR_Y - 1 - r) : (RNDR_X - 1 - r); maxV[i] = reverse ? (RNDR_X - 1 - r) : (RNDR_Y - 1 - r);
            } else if (i == 1) {
                u[i] = reverse ? &z[i] : &x[i]; v[i] = reverse ? &x[i] : &z[i];
                maxU[i] = reverse ? (RNDR_Z - 1 - r) : (RNDR_X - 1 - r); maxV[i] = reverse ? (RNDR_X - 1 - r) : (RNDR_Z - 1 - r);
            } else {
                u[i] = reverse ? &z[i] : &y[i]; v[i] = reverse ? &y[i] : &z[i];
                maxU[i] = reverse ? (RNDR_Z - 1 - r) : (RNDR_Y - 1 - r); maxV[i] = reverse ? (RNDR_Y - 1 - r) : (RNDR_Z - 1 - r);
            }
        }

        // 2. Initialize the persistent states BEFORE the loop so they can animate their phases
        TextureState tex[3] = {
            TextureState(plan[0].sMode, plan[0].palette, 1.0f),
            TextureState(plan[1].sMode, plan[1].palette, 1.0f),
            TextureState(plan[2].sMode, plan[2].palette, 1.0f)
        };


        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            uint32_t now = millis();
            uint32_t deltaMs = now - lastFrame;
            lastFrame = now;

            const float step = lightsPerSecond * deltaMs / 1000.0f;
            clearAll();

            for (int i = 0; i < 3; i++) {
                if (edge[i] == 0) {
                    *u[i] += step; if (*u[i] >= maxU[i]) { *u[i] = maxU[i]; edge[i] = 1; }
                } else if (edge[i] == 1) {
                    *v[i] += step; if (*v[i] >= maxV[i]) { *v[i] = maxV[i]; edge[i] = 2; }
                } else if (edge[i] == 2) {
                    *u[i] -= step; if (*u[i] <= r) { *u[i] = r; edge[i] = 3; }
                } else if (edge[i] == 3) {
                    *v[i] -= step; if (*v[i] <= r) { *v[i] = r; edge[i] = 0; }
                }

                // 3. Render and advance phase
                drawSmoothBox(x[i], y[i], z[i], r, tex[i]);
                tex[i].advance(deltaMs);
            }

            showCube();
            yield();
        }
    }
};
