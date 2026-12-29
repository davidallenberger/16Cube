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
            tex.advance(now - lastFrame);
            lastFrame = now;
            clearAll();
            draw(step);
            showCube();
            yield();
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

    static void animatePulseBoxSequenceInternal(uint8_t iterations, bool travel, RenderMode rMode, ShaderMode sMode,
                                                CRGBPalette16 pal, uint32_t moveMs) {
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
            PaletteUtils::logTexture("Flying Boxes", plan);
            TextureState tex(plan.sMode, plan.palette, 1.0f);

            animateFastCornerPulse(rMode, tex, travel, moveMs);
        }
    }

    // --- animatePulseBoxSequence ---
    static void animatePulseBoxSequence(uint8_t iterations, bool travel, RenderMode rMode, CRGBPalette16 pal,
                                        ShaderMode sMode, uint32_t moveMs = 44) {
        pal = Shapes::applyShapeColorHacks(SHAPE_BOX, pal, sMode);
        animatePulseBoxSequenceInternal(iterations, travel, rMode, sMode, pal, moveMs);
    }
    //If you just pass an HTMLColorCode, it implies solid
    static void animatePulseBoxSequence(uint8_t iterations, bool travel, RenderMode rMode,
                                        CRGB::HTMLColorCode colorCode, uint32_t moveMs = 44) {
        animatePulseBoxSequence(iterations, travel, rMode, CRGBPalette16(CRGB(colorCode)), MODE_SOLID, moveMs);
    }
    //If you just pass a ShaderMode for something like hiphotic, it implies an ignored palette
    static void animatePulseBoxSequence(uint8_t iterations, bool travel, RenderMode rMode, ShaderMode sMode,
                                        uint32_t moveMs = 44) {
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
        const auto high = [r](float center, int size) {
            return uint8_t(min(size - 1, int(floorf(center + r + 1.0f))));
        };
        GeometryEngine::rasterFastBox(low(x), low(y), low(z), high(x, RNDR_X), high(y, RNDR_Y), high(z, RNDR_Z),
                                      RENDER_SOLID, [&](uint8_t px, uint8_t py, uint8_t pz) {
            const uint8_t cover = scale8(scale8(boxCoverage(px, x, r), boxCoverage(py, y, r)), boxCoverage(pz, z, r));
            if (cover) setVoxel(px, py, pz, blend(getVoxel(px, py, pz), tex.getColor(px, py, pz), cover));
        });
    }

    // Three boxes, each sliding around its own rectangle, on the clock.
    // The moving faces are anti-aliased (over crisp ones).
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

        // 2. Initialize the persistent states before the loop so they can
        // animate their phases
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

    // One frame of each: the same picture as sampling every light on its own
    // (TextureStudies::BoxBrush::sample), with the shared work done once.
    // Lattice is made of whole blocks, so each block's color is worked out once.
    static void drawLattice(const TextureStudies::BoxBrush &texture, const CRGBPalette16 &palette) {
        const float block = max(2.0f, min(RNDR_X, min(RNDR_Y, RNDR_Z)) / 4.0f); // As in sample().
        const auto place = [block](float p) { return int(floorf(p / block)); };
        CRGB line[RNDR_X];
        for (int z0 = 0, z1; z0 < RNDR_Z; z0 = z1) {
            for (z1 = z0 + 1; z1 < RNDR_Z && place(z1 - RNDR_CZ) == place(z0 - RNDR_CZ);) ++z1;
            for (int y0 = 0, y1; y0 < RNDR_Y; y0 = y1) {
                for (y1 = y0 + 1; y1 < RNDR_Y && place(y1 - RNDR_CY) == place(y0 - RNDR_CY);) ++y1;
                for (int x = 0; x < RNDR_X; ++x)
                    line[x] = x && place(x - RNDR_CX) == place(x - 1 - RNDR_CX) ? line[x - 1]
                        : texture.sample(x - RNDR_CX, y0 - RNDR_CY, z0 - RNDR_CZ, palette);
                for (int z = z0; z < z1; ++z)
                    for (int y = y0; y < y1; ++y)
                        for (int x = 0; x < RNDR_X; ++x) setVoxel(x, y, z, line[x]);
            }
        }
    }

    // Voronoi: most lights are well inside one cell and simply take its color.
    // Only those near a border between two cells need the blend.
    static void drawVoronoi(const TextureStudies::BoxBrush &texture, const CRGBPalette16 &palette) {
        constexpr unsigned cells = 8;
        texture.prepareColors(palette);
        float acrossX[RNDR_X][cells], border[cells][cells];
        for (unsigned i = 0; i < cells; ++i) {
            for (int x = 0; x < RNDR_X; ++x) {
                const float d = x - texture.seeds[i][0];
                acrossX[x][i] = d * d;
            }
            for (unsigned j = 0; j < cells; ++j) {
                const float dx = texture.seeds[i][0] - texture.seeds[j][0],
                            dy = texture.seeds[i][1] - texture.seeds[j][1],
                            dz = texture.seeds[i][2] - texture.seeds[j][2];
                // A hair wide, so rounding never skips a light that needs the blend.
                border[i][j] =
                    2.01f * texture.settings.cellBlendVoxels * max(0.001f, sqrtf(dx * dx + dy * dy + dz * dz)) + 0.01f;
            }
        }
        for (int z = 0; z < RNDR_Z; ++z) {
            for (int y = 0; y < RNDR_Y; ++y) {
                float rest[cells];
                for (unsigned i = 0; i < cells; ++i) {
                    const float dy = y - texture.seeds[i][1], dz = z - texture.seeds[i][2];
                    rest[i] = dy * dy + dz * dz;
                }
                for (int x = 0; x < RNDR_X; ++x) {
                    const float *across = acrossX[x];
                    float first = 1e9f, second = 1e9f;
                    unsigned closest = 0, runner = 0;
                    for (unsigned i = 0; i < cells; ++i) {
                        const float d = across[i] + rest[i];
                        if (d < first) {
                            second = first;
                            runner = closest;
                            first = d;
                            closest = i;
                        } else if (d < second) {
                            second = d;
                            runner = i;
                        }
                    }
                    setVoxel(x, y, z, second - first > border[closest][runner] ? texture.cellColors[closest]
                             : texture.sample(x - RNDR_CX, y - RNDR_CY, z - RNDR_CZ, palette));
                }
            }
        }
    }

    // The Lattice and Voronoi cards. Seconds since the start drive the
    // pattern, and a long gap counts as 0.1 s, so it never jumps.
    static void animateBrush(uint32_t durationMs, TextureStudies::Brush brush, const CRGBPalette16 &palette) {
        TextureStudies::Settings settings;
        settings.fracturedVoronoi = brush == TextureStudies::Brush::Voronoi;
        durationMs = max(durationMs, uint32_t(18000));
        const uint32_t started = millis();
        uint32_t lastFrame = micros();
        float time = 0;
        while (TestDemo::routineTimeRemaining(uint32_t(millis() - started), durationMs)) {
            const uint32_t now = micros();
            time += min(0.1f, uint32_t(now - lastFrame) * 0.000001f);
            lastFrame = now;
            const TextureStudies::BoxBrush texture(brush, time, settings);
            clearAll();
            if (brush == TextureStudies::Brush::Voronoi) drawVoronoi(texture, palette);
            else drawLattice(texture, palette);
            showCube();
            yield();
        }
    }

    // Waving Cell Deep's colors: the Cones' six pairs, then purple and orange.
    // All at full value.
    static constexpr uint8_t wavingCellPairs = 7;
    static PaletteUtils::ShapeColorPair wavingCellPair(uint8_t index) {
        uint8_t count;
        const PaletteUtils::ShapeColorPair *pairs = PaletteUtils::shapeColorPairs(count);
        if (index < count) return pairs[index];
        return {"Purple / Orange", CRGB(90, 0, 255), CRGB(255, 120, 0)};
    }

    // Trial: Waving Cell in two strongly different colors for the BurnCube,
    // where the usual one is hard to see. Nothing goes dark.
    // Calm: a quarter of the usual shift from front to back, so the layers seen
    // through each other mostly agree. Full: the usual shift, so the two colors
    // can be judged on their own.
    static void animateWavingCellDeep(uint32_t durationMs, uint8_t pairIndex, bool fullShift) {
        const int calmDepth = fullShift ? 1 : 4;
        const PaletteUtils::ShapeColorPair pair = wavingCellPair(pairIndex);
        const CRGB one = PaletteUtils::fullValue(pair.c1), two = PaletteUtils::fullValue(pair.c2);
        Serial.printf("Waving Cell Deep | Color: %s | #%02X%02X%02X / #%02X%02X%02X | Front to back: %s\n", pair.name,
                      one.r, one.g, one.b, two.r, two.g, two.b, fullShift ? "Full" : "Calm");
        CRGBPalette16 palette;
        for (uint8_t i = 0; i < 16; ++i) palette[i] = i < 8 ? one : two;
        const uint32_t started = millis();
        while (TestDemo::routineTimeRemaining(uint32_t(millis() - started), durationMs)) {
            const float elapsedMs = float(uint32_t(millis() - started));
            clearAll();
            for (uint8_t x = 0; x < RNDR_X; ++x)
                for (uint8_t y = 0; y < RNDR_Y; ++y)
                    for (uint8_t z = 0; z < RNDR_Z; ++z)
                        setVoxel(x, y, z,
                                 ColorFromPalette(palette,
                                                  TextureDetail::wavingCellIndex(x, y, z, elapsedMs, calmDepth), 255,
                                                  LINEARBLEND));
            showCube();
            yield();
        }
    }
};
