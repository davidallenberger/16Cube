#pragma once
#include "TestDemo.h"
#include "AppMemory.h"
#include "CubeCore.h"
#include "TextureEngine.h"
#include "GeometryEngine.h"
#include "Shapes.h"
#include "JuliaRenderer.h"

class Surfaces {
private:
    // ==========================================
    // Internal directors
    // ==========================================

    static void animateSineWaveInternal(uint32_t durationMs, Orientation axis, WaveShape shape, int period, ShaderMode sMode, CRGBPalette16 pal, float waveSpeed) {
        uint32_t startTime = millis(), lastFrame = millis();
        float geomPhase = 0.0f;

        // 1. The True Amplitude & Origin Fix
        float amp, vShiftCenter, uCenter, vCenter;
        
        if (axis == AXIS_Z) {
            amp = (RNDR_Z / 2.0f) - 1.0f; vShiftCenter = RNDR_Z / 2.0f;
            uCenter = RNDR_CX; vCenter = RNDR_CY;
        } else if (axis == AXIS_Y) {
            amp = (RNDR_Y / 2.0f) - 1.0f; vShiftCenter = RNDR_Y / 2.0f;
            uCenter = RNDR_CX; vCenter = RNDR_CZ;
        } else { // AXIS_X
            amp = (RNDR_X / 2.0f) - 1.0f; vShiftCenter = RNDR_X / 2.0f;
            uCenter = RNDR_CY; vCenter = RNDR_CZ;
        }

        // Normal 1x color clock (the old 4x was wrong).
        TextureState tex(sMode, pal, 1.0f);

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            uint32_t now = millis(); uint32_t deltaMs = now - lastFrame; lastFrame = now;
            
            // Animate the ripple using the passed speed
            geomPhase += waveSpeed * deltaMs;
            int phaseShift = (int)geomPhase % 360;
            
            clearAll();
            
            // Lock the origin (-uCenter, -vCenter) precisely to the middle of the room
            GeometryEngine::drawSineWave(amp, period, phaseShift, vShiftCenter - 0.5f, -uCenter, -vCenter, axis, shape, tex);
            
            showCube(); 
            tex.advance(deltaMs); 
            yield();
        }
    }

    // On the clock: the rates turn in degrees per second, flexRate bends in lights
    // per second. The bend grows from 0 to 21, then starts over the other way.
    static void animateHyperbolicParaboloidInternal(uint32_t durationMs, float rotXRate, float rotYRate, float rotZRate,
                                                    ShaderMode sMode, CRGBPalette16 pal, float flexRate) {
        uint32_t startTime = millis(), lastFrame = millis();
        float flex = 0; int offsetSign = 1; float rx = 0, ry = 0, rz = 0;
        
        TextureState tex(sMode, pal, 1.66f); // Ideal speed for the Saddle math

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            uint32_t now = millis(); uint32_t deltaMs = now - lastFrame; lastFrame = now;
            clearAll();
            const float seconds = deltaMs / 1000.0f;
            rx += rotXRate * seconds;
            ry += rotYRate * seconds;
            rz += rotZRate * seconds;
            if (rx >= 360.0f) rx -= 360.0f; if (rx < 0.0f) rx += 360.0f;
            if (ry >= 360.0f) ry -= 360.0f; if (ry < 0.0f) ry += 360.0f;
            if (rz >= 360.0f) rz -= 360.0f; if (rz < 0.0f) rz += 360.0f;

            GeometryEngine::drawHyperbolicParaboloid(int(flex), offsetSign, rx, ry, rz, tex);
            flex += flexRate * seconds;
            while (flex >= 22.0f) {
                flex -= 22.0f;
                offsetSign = -offsetSign;
            }
            showCube(); tex.advance(deltaMs); yield();
        }
    }

#ifdef TARGET_2026_CUBOID
    static void animateSineWaveSplit2026Internal(uint32_t durationMs, int period, SplitWaveMode2026 mode, ShaderMode sMode, CRGBPalette16 pal, float waveSpeed = 0.8f) {
        uint32_t startTime = millis(), lastFrame = millis();
        float geomPhase = 0.0f, amplitude = 3.5f;
        uint8_t aBot = 2, aTop = 2; bool invBot = false, invTop = false, outOfPhase = false;

        if (mode == SPLIT_2026_MIRRORED_Z) { aBot = 2; aTop = 2; invTop = true; } 
        else if (mode == SPLIT_2026_OPPOSING_X) { aBot = 0; aTop = 0; outOfPhase = true; } 
        else if (mode == SPLIT_2026_OPPOSING_Y) { aBot = 1; aTop = 1; outOfPhase = true; } 
        else if (mode == SPLIT_2026_RANDOM) { aBot = random8(3); aTop = random8(3); invBot = (random8(2) == 1); invTop = (random8(2) == 1); outOfPhase = (random8(2) == 1); }

        TextureState tex(sMode, pal, 1.0f); // Normal 1x color clock.

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            uint32_t now = millis(); uint32_t deltaMs = now - lastFrame; lastFrame = now;
            geomPhase += waveSpeed * deltaMs; clearAll();
            int phaseShiftDegrees = (int)geomPhase % 360;
            uint16_t phaseBot = (uint16_t)(((uint32_t)phaseShiftDegrees * 65536) / 360);
            uint16_t phaseTop = outOfPhase ? (phaseBot + 32768) : phaseBot;
            GeometryEngine::drawSineWaveSplit2026(amplitude, period, phaseBot, phaseTop, aBot, aTop, invBot, invTop, tex);
            showCube(); tex.advance(deltaMs); yield();
        }
    }
#endif
   

  // Two rings with a soft edge, full color inside, as What The Helix.
  static void animateWobblingDishInternal(uint32_t durationMs, float rpm, bool intersectCenter) {
    uint32_t startTime = millis(), lastFrame = millis();

    TexturePlan plan = PaletteUtils::getRandomTexturePlan(true);
#if CUBINA_WEB_REMOTE
    TestDemo::remotePlan(plan);
#endif
    PaletteUtils::logTexture("Wobbling Dish", plan);
    TextureState tex(plan.sMode, plan.palette, 1.5f);

    float wobbleSpeed = TWO_PI * (rpm / 60.0f); 
    float ringRadius = fminf((float)RNDR_CX, (float)RNDR_CY) + 0.5f; 

    // The tilt fix: Strictly 30 degrees
    float maxTanCap = tanf(30.0f * PI / 180.0f); 
    float maxAllowedTan = intersectCenter ? (RNDR_CZ / ringRadius) : (RNDR_CZ / (2.0f * ringRadius));
    float actualTan = fminf(maxTanCap, maxAllowedTan);
    float tiltAngle = atanf(actualTan);

    float kissDistance = intersectCenter ? 0.0f : (2.0f * ringRadius * sinf(tiltAngle));
    
    // Static constants
    float sinTilt = sinf(-tiltAngle), cosTilt = cosf(-tiltAngle);
    float tanTilt = sinTilt / cosTilt;
    
    // The Z=1 floor kiss calculation (fixed)
    // Using absolute sinf() correctly finds the true geometric lowest point of the tilted torus
    float lowestTheoreticalZ = RNDR_CZ - (kissDistance / 2.0f) - (ringRadius * sinf(tiltAngle));
    float zElevation = 1.0f - lowestTheoreticalZ; 

    // Pre-calculated squared boundaries
    const float softEdge = 1.5f;                  // Black this far from the ring's center line.
    const float ringMargin = 2.5f; // Wide enough that no soft edge is cut off.
    const float zMargin = 2.0f;
    float innerBoundSq = (ringRadius - ringMargin) * (ringRadius - ringMargin);
    float outerBoundSq = (ringRadius + ringMargin) * (ringRadius + ringMargin);

    // Master dial to reduce floor brightness (0-255). 
    // 255 = 100% of the original brightness. 127 = 50%, etc.
    uint8_t floorBrightness = 127; 

    // A cool slate-grey blue that peaks at your original brightness level of 40
    CRGB floorColor = CRGB(25, 32, 40); 
    floorColor.nscale8(floorBrightness);

    while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
        uint32_t now = millis(); 
        uint32_t deltaMs = now - lastFrame;
        if (deltaMs == 0) { yield(); continue; }
        lastFrame = now; 

        float timeSec = (now - startTime) / 1000.0f;
        float wobblePhase = timeSec * wobbleSpeed;
        
        clearAll();

        // 1. Draw the slate grey base floor
        for(uint8_t x = 0; x < RNDR_X; x++){
            for(uint8_t y = 0; y < RNDR_Y; y++){
                setVoxel(x, y, 0, floorColor); 
            }
        }

        float phase[2] = { wobblePhase, wobblePhase + (float)PI };
        float cosYaw[2] = { cosf(-phase[0]), cosf(-phase[1]) };
        float sinYaw[2] = { sinf(-phase[0]), sinf(-phase[1]) };
        float offset[2] = { kissDistance / 2.0f, -kissDistance / 2.0f };

        for (int i = 0; i < 2; i++) {
            float cy = cosYaw[i];
            float sy = sinYaw[i];
            float off = offset[i];

            for (uint8_t x = 0; x < RNDR_X; x++) {
                float vx = (float)x - RNDR_CX;
                for (uint8_t y = 0; y < RNDR_Y; y++) {
                    float vy = (float)y - RNDR_CY;

                    float vx1 = vx * cy - vy * sy;
                    float vy1 = vx * sy + vy * cy;

                    float lx_plane = vx1;
                    float ly_plane = vy1 / cosTilt; 
                    
                    float r2 = (lx_plane * lx_plane) + (ly_plane * ly_plane);
                    if (r2 < innerBoundSq || r2 > outerBoundSq) continue;

                    float r_3d = sqrtf(r2);
                    if (fabsf(r_3d - ringRadius) > ringMargin) continue;

                    float exact_z = RNDR_CZ + zElevation + off - vy1 * tanTilt;

                    
                    // 3. The ring raycaster
                    int z_min = max(1, (int)floorf(exact_z - zMargin));
                    int z_max = min((int)RNDR_Z - 1, (int)ceilf(exact_z + zMargin));

                    for (int z = z_min; z <= z_max; z++) {
                        float vz = (float)z - (RNDR_CZ + zElevation) - off;
                        
                        float lx = vx1;
                        float ly = vy1 * cosTilt - vz * sinTilt;
                        float lz = vy1 * sinTilt + vz * cosTilt;

                        float dist_radial = fabsf(sqrtf(lx * lx + ly * ly) - ringRadius);
                        float dist_to_surface = sqrtf(lz * lz + dist_radial * dist_radial);

                        if (dist_to_surface <= softEdge) {
                            CRGB c = tex.getColor(x, y, z);
                            c.nscale8(uint8_t(min(1.0f, softEdge - dist_to_surface) * 255.0f));
                            CRGB existing = getVoxel(x, y, z);
                            setVoxel(x, y, z, existing + c);
                        }
                    }
                }
            }
        }
        
        tex.advance(deltaMs);
        showCube();
        yield();
    }
}
public:
    static void animateAurora(uint32_t durationMs, uint32_t stepMs = 24) {
        struct Curtain {
            float depth;
            float depthSweep;
            float slope;
            float folds;
            float foldWidth;
            float drift;
            float foldPhase;
            uint16_t seed;
        };
        // Two folds at separate depths and a diagonal curtain that crosses both.
        constexpr Curtain curtains[] = {
            {0.27f, -0.15f, 0.00f, 1.00f, 0.14f, -0.62f, 0.3f, 947},
            {0.73f,  0.15f, 0.00f, 1.65f, 0.11f,  0.48f, 2.6f, 6197},
            {0.50f,  0.00f, 0.76f, 1.20f, 0.06f, -0.39f, 4.5f, 10321}
        };
        constexpr float rippleWeight = 0.30f;
        constexpr float foldLean = 0.022f;
        constexpr float rippleLean = 0.018f;
        const CRGB green(18, 255, 53), teal(0, 222, 159);
        const CRGB pink(255, 32, 170), violet(94, 90, 238);
        constexpr int baseZ = 2;
        constexpr int verticalSpan = RNDR_Z - 1 - baseZ;
        const uint32_t started = millis();
        while (true) {
            const uint32_t now = millis();
            const uint32_t elapsed = now - started;
            if (!TestDemo::routineTimeRemaining(elapsed, durationMs)) break;
            const float seconds = elapsed * 0.001f;
            clearAll();

            for (const auto &curtain : curtains) {
                const float depthSpan = RNDR_Y - 1.0f;
                const float depthPhase = seconds * curtain.drift * 0.75f + curtain.foldPhase;
                const float meanDepth = curtain.depth + curtain.depthSweep * (0.5f + 0.5f * sinf(depthPhase));
                // Narrow the folds near a face so the curtain keeps moving smoothly within the cube.
                const float depthRoom = min(meanDepth, 1.0f - meanDepth) - 0.5f * fabsf(curtain.slope);
                const float foldWidth = min(curtain.foldWidth,
                                            (depthRoom - foldLean - rippleLean) / (1.0f + rippleWeight));
                const uint16_t wind = uint16_t(elapsed / 3);
                const uint16_t evolution = uint16_t(elapsed / 13);
                const uint16_t heightWind = uint16_t(elapsed / 12);
                const uint16_t heightEvolution = uint16_t(elapsed / 52);
                for (int x = 0; x < RNDR_X; ++x) {
                    const float along = float(x) / (RNDR_X - 1);
                    const float phase = TWO_PI * along * curtain.folds + seconds * curtain.drift + curtain.foldPhase;
                    const float fold = sinf(phase);
                    const float ripple = sinf(phase * 2.0f + seconds * 1.1f);
                    const float ridge = depthSpan * (meanDepth + curtain.slope * (along - 0.5f) +
                                                     foldWidth * (fold + rippleWeight * ripple));
                    const float lean = depthSpan * (foldLean * cosf(phase) + rippleLean * ripple);

                    // Advect brightness along the sheet. Each sample drives a
                    // whole ray so bright patches stretch vertically as they pass.
                    const float ray = inoise8(uint16_t(curtain.seed + along * 1340.0f) - wind, evolution);
                    const float swell = inoise8(uint16_t(curtain.seed + along * 440.0f) + wind / 2,
                                                uint16_t(1234 + evolution));
                    const float strength = constrain((ray - 65.0f) / 92.0f, 0.0f, 1.0f);
                    const float surge = constrain((swell - 90.0f) / 65.0f, 0.0f, 1.0f);
                    const float rayPower = 0.28f + 0.72f * strength * (0.45f + 0.55f * surge);
                    // Run tip height at quarter speed while light keeps traveling along the curtain.
                    const float heightRay = inoise8(uint16_t(curtain.seed + along * 1340.0f) - heightWind,
                                                    heightEvolution);
                    const float heightSwell = inoise8(uint16_t(curtain.seed + along * 440.0f) + heightWind / 2,
                                                      uint16_t(1234 + heightEvolution));
                    const float heightStrength = constrain((heightRay - 65.0f) / 92.0f, 0.0f, 1.0f);
                    const float heightSurge = constrain((heightSwell - 90.0f) / 65.0f, 0.0f, 1.0f);
                    const float tipPower = 0.28f + 0.72f * heightStrength * (0.45f + 0.55f * heightSurge);
                    const float rayHeight = verticalSpan * (0.66f + 0.26f * heightStrength + 0.28f * heightSurge);
                    const float pinkAmount = 0.08f + 0.76f * constrain((swell - 104.0f) / 63.0f, 0.0f, 1.0f);

                    const int last = min(verticalSpan, int(ceilf(rayHeight)));
                    for (int height = 0; height <= last; ++height) {
                        const float h = min(1.0f, height / rayHeight);
                        const float fade = 1.0f - h;
                        // The visible tips follow the same slow field as their height.
                        const float tipMix = constrain((h - 0.40f) / 0.45f, 0.0f, 1.0f);
                        const float rayLight = rayPower + tipMix * (tipPower - rayPower);
                        // Noise fades in above the full-bright curtain base.
                        const float noiseMix = min(1.0f, 4.0f * height / verticalSpan);
                        const float power = 1.0f - noiseMix * (1.0f - rayLight);
                        const uint8_t brightness = uint8_t(255.0f * power * fade * (0.35f + 0.65f * fade));
                        if (brightness == 0) continue;

                        CRGB color = blend(green, teal, uint8_t(255.0f * h));
                        const float violetMix = surge + tipMix * (heightSurge - surge);
                        color = blend(color, violet, uint8_t(255.0f * violetMix * h * h));
                        const float fringe = max(0.0f, 1.0f - height / (0.24f * verticalSpan));
                        color = blend(color, pink, uint8_t(255.0f * pinkAmount * fringe));
                        color.nscale8(brightness);

                        // One strand with fractional coverage across depth.
                        // The upper tip leans farther than the bright foot.
                        const int32_t depth = lroundf(256.0f * (ridge + h * lean));
                        GeometryEngine::drawWuVoxel(x * 256, depth, (baseZ + height) * 256, color);
                    }
                }
            }
            showCube();
            const uint32_t spent = millis() - now;
            if (spent < stepMs) delay(stepMs - spent);
        }
    }

    // Shared with Audio::animateJulia; normal animation retains timed c motion.
    static void animateJulia(uint32_t durationMs, uint32_t frameMs = 16,
                             bool cycleColors = true, bool varyC = true) {
        JuliaRenderer::animateJulia(durationMs, frameMs, cycleColors, varyC);
    }

    enum class FractalLook { Cavern, Sculpture, RecursiveCube };

    struct FractalSettings {
        uint32_t frameMs = 16;        // No wait of its own: showCube() holds 60 a second.
        uint32_t colorCycleMs = 24000; // One continuous rainbow lap, independent of geometry.
        float cavernSpeed = 3.0f;     // Speed up all cavern motion and its palette cycle together.
        float cavernTravelRate = 0.10f; // Radians/s on a closed three-axis sampling path.
        float sculptureTumbleRate = 4.0f; // Common tumble phase in degrees/s.
        uint32_t scaffoldScaleMs = 12000; // One scale-to-scale handoff.
        uint32_t scaffoldInitialHoldMs = 5000; // Legacy scale/tumble comparison only; mice start immediately.
        uint32_t scaffoldColorMs = 18000; // Independent rainbow lap for scaffolds.
    };

    // One director for sampled fractal fields. Reuse the core
    // coverage/transforms and TextureState color cycling, with no privileged
    // viewing face. Julia is independent; the original bulb is off the deck.
    static void animateFractalVolume(uint32_t durationMs, FractalLook look,
                                     const FractalSettings &settings) {
        const bool cavern = look == FractalLook::Cavern;
        const bool scaffold = look == FractalLook::RecursiveCube;
        const bool holdInitialPose = scaffold;
        const float sceneRate = cavern ? constrain(settings.cavernSpeed, 0.05f, 8.0f) : 1.0f;
        const char *name = cavern ? "Fractal Cavern" :
                           look == FractalLook::RecursiveCube ? "Waffles" : "Fractal Sculpture";
        const float halfSpan = max(1.0f, min(RNDR_CX, min(RNDR_CY, RNDR_CZ)));
        const float unitsPerVoxel = (cavern ? 0.45f : (scaffold ? 1.0f : 1.20f)) / halfSpan;
        // Linear Flow supplies the same cycling color sampler to both fields.
        // Orbit/position contours choose the material index, not brightness.
        const uint32_t colorPeriod = scaffold ? settings.scaffoldColorMs : settings.colorCycleMs;
        const float colorRate = 1280.0f * sceneRate / max(uint32_t(1), colorPeriod);
        TextureState texture(MODE_LINEAR_FLOW, RainbowColors_p, colorRate);
        const uint32_t started = millis();
        uint32_t lastFrame = started, lastReport = started;
        if (!cavern) Serial.printf("%s | Rainbow | cycle=%lums | target=%lums | %s=%.2f\n", name,
                      (unsigned long)lroundf(colorPeriod / sceneRate), (unsigned long)settings.frameMs,
                      cavern ? "translation X peak vox/s" : "tumble phase degrees/s",
                      double(cavern ? 0.25f * settings.cavernTravelRate * sceneRate / unitsPerVoxel
                                    : settings.sculptureTumbleRate));
        if (scaffold) Serial.printf("Waffles | scale cycle=%lums | continuous scale handoff\n",
                                    (unsigned long)settings.scaffoldScaleMs);
        while (TestDemo::routineTimeRemaining(uint32_t(millis() - started), durationMs)) {
            const uint32_t now = millis();
            const uint32_t elapsed = uint32_t(now - started);
            // Pause the geometry clock, not the frame loop or rainbow. Subtract
            // the hold afterward so motion starts continuously from this pose.
            const uint32_t geometryElapsed = holdInitialPose
                ? (elapsed > settings.scaffoldInitialHoldMs ? elapsed - settings.scaffoldInitialHoldMs : 0)
                : elapsed;
            const float seconds = float(geometryElapsed) * (0.001f * sceneRate);
            texture.advance(uint32_t(now - lastFrame));
            lastFrame = now;
            const float path = seconds * settings.cavernTravelRate;
            const GeometryEngine::Point3 origin = cavern ? GeometryEngine::Point3{
                0.25f * sinf(path + 0.4f), 0.25f * sinf(path * 0.83f + 1.2f),
                0.25f * sinf(path * 0.71f + 2.4f)} : GeometryEngine::Point3{0, 0, 0};
            const float tumblePhase = seconds * (cavern ? 1.0f : settings.sculptureTumbleRate);
            const GeometryEngine::TumbleRotation rotation(GeometryEngine::tumbleAngles(tumblePhase, 1.0f));
            const float foldScale = 2.8f + (cavern ? 0.025f * sinf(seconds * 0.07f) : 0.0f);
            const float scaleCycle = float(geometryElapsed % max(uint32_t(1), settings.scaffoldScaleMs)) /
                                     max(uint32_t(1), settings.scaffoldScaleMs);
            const GeometryEngine::RecursiveScaffoldField scaffoldField(
                scaleCycle, unitsPerVoxel);
            clearAll();
            unsigned elements;
            elements = GeometryEngine::rasterFractalVolume(
                unitsPerVoxel, cavern ? 0.40f : (scaffold ? 0.50f : 0.65f),
                [&](GeometryEngine::Point3 point) -> GeometryEngine::FractalSample {
                    auto p = rotation.apply(point);
                    p.x += origin.x;
                    p.y += origin.y;
                    p.z += origin.z;
                    if (scaffold) return scaffoldField(p);
                    return cavern ? GeometryEngine::mandelboxField(p, foldScale) : GeometryEngine::mandelbulbField(p);
                },
                [&](const GeometryEngine::FractalSample &sample, GeometryEngine::Point3 point) {
                    const int contour =
                        int(lroundf(sample.orbitTrap * 144.0f + point.x * 48.0f + point.y * 37.0f + point.z * 29.0f));
                    return texture.getFlowColor(uint8_t(contour));
                });
            const uint32_t drawMs = uint32_t(millis() - now);
            showCube();
            if (!cavern && uint32_t(now - lastReport) >= 1000) {
                lastReport = now;
                Serial.printf("%s | %s=%u/%u draw=%lums frame=%lums\n", name,
                              "lit", elements,
                              unsigned(RNDR_X * RNDR_Y * RNDR_Z), (unsigned long)drawMs,
                              (unsigned long)uint32_t(millis() - now));
            }
            const uint32_t spent = uint32_t(millis() - now);
            if (spent < settings.frameMs) delay(settings.frameMs - spent);
            else yield();
        }
    }

    static void animateFractalCavern(uint32_t durationMs) {
        animateFractalVolume(durationMs, FractalLook::Cavern, FractalSettings{});
    }

    static void animateFractalSculpture(uint32_t durationMs) {
        animateFractalVolume(durationMs, FractalLook::Sculpture, FractalSettings{});
    }

    struct RecursiveMouseSettings {
        uint32_t frameMs = 16; // No wait of its own: showCube() holds 60 a second.
        uint32_t colorCycleMs = 18000;
        float outerSpeed = 36.0f;
        float centerSpeedMultiplier = 3.0f;
        float tailLengthMultiplier = 3.0f; // 1.5x the preceding 2x-Wild-Mouse trail.

        float speedAt(float travel, GeometryEngine::Point3 span) const {
            const auto p = GeometryEngine::RecursiveCubePath::point(travel, span);
            // Cubical depth: zero on every outer face, one at the center.
            // Reflection leaves this value unchanged, so all eight mice can
            // share a clock while accelerating through the hidden interior.
            const float r = max(fabsf(2 * p.x / max(.001f, span.x) - 1),
                                max(fabsf(2 * p.y / max(.001f, span.y) - 1), fabsf(2 * p.z / max(.001f, span.z) - 1)));
            const float depth = constrain(1 - r, 0.0f, 1.0f);
            return outerSpeed * (1 + (max(1.0f, centerSpeedMultiplier) - 1) * depth);
        }
        float advance(float travel, GeometryEngine::Point3 span, uint32_t deltaMs) const {
            // Small midpoint steps make spatial acceleration independent of
            // render cadence. Never recompute elapsed*speed, which would jump
            // the head when its local speed changes.
            while (deltaMs) {
                const uint32_t step = min(uint32_t(5), deltaMs);
                const float seconds = step * .001f;
                const float midpoint = travel + .5f * seconds * speedAt(travel, span);
                travel += seconds * speedAt(midpoint, span);
                deltaMs -= step;
            }
            return travel;
        }
    };

    static void animateRecursiveCube(uint32_t durationMs) {
        const RecursiveMouseSettings settings;
        const uint32_t started = millis();
        uint32_t lastFrame = started;
        const float halfSpan = max(1.0f, min(RNDR_CX, min(RNDR_CY, RNDR_CZ)));
        const GeometryEngine::Point3 span{2 * halfSpan, 2 * halfSpan, 2 * halfSpan};
        const GeometryEngine::Point3 offset{RNDR_CX - halfSpan, RNDR_CY - halfSpan, RNDR_CZ - halfSpan};
        // Wild Mouse's base is RNDR_X*3 positions, capped at 64. Use three
        // times its spatial span, independent of the local head speed.
        constexpr unsigned tailPositions = RNDR_X * 3 < 64 ? RNDR_X * 3 : 64;
        const float tailLength = settings.tailLengthMultiplier * float(tailPositions - 1);
        const unsigned tailSamples = unsigned(ceilf(tailLength * 2));
        static_assert(6 * tailPositions * sizeof(GeometryEngine::Point3) <= SHARED_APP_MEMORY_BYTES,
                      "Waffles' path must fit");
        auto *path = reinterpret_cast<GeometryEngine::Point3 *>(SharedAppMemory);
        TextureState texture(MODE_LINEAR_FLOW, RainbowColors_p, 1280.0f / settings.colorCycleMs);
        float travel = 0;
        Serial.printf(
            "Waffles | 8 synchronized mice | outer=%.1f center-limit=%.1f vox/s | tail=%.1f vox | levels=%u | no hold\n",
            double(settings.outerSpeed), double(settings.outerSpeed * settings.centerSpeedMultiplier),
            double(tailLength), GeometryEngine::RecursiveCubePath::levelsForSpan(span));
        while (TestDemo::routineTimeRemaining(uint32_t(millis() - started), durationMs)) {
            const uint32_t now = millis();
            const uint32_t deltaMs = uint32_t(now - lastFrame);
            texture.advance(deltaMs);
            lastFrame = now;
            clearAll();
            travel = settings.advance(travel, span, deltaMs);
            // All eight run the same path, mirrored: trace it once.
            unsigned points = 0;
            for (; points <= tailSamples; ++points) {
                const float behind = tailLength * points / tailSamples;
                if (behind > travel) break;
                path[points] = GeometryEngine::RecursiveCubePath::point(travel - behind, span);
            }
            for (unsigned mouse = 0; mouse < 8; ++mouse) {
                const CRGB head = texture.getFlowColor(uint8_t(mouse * 32));
                for (unsigned age = 0; age < points; ++age) {
                    auto p = path[age];
                    if (mouse & 1) p.x = span.x - p.x;
                    if (mouse & 2) p.y = span.y - p.y;
                    if (mouse & 4) p.z = span.z - p.z;
                    p.x += offset.x;
                    p.y += offset.y;
                    p.z += offset.z;
                    CRGB color = head;
                    color.nscale8(uint8_t(255 - 240 * age / tailSamples));
                    GeometryEngine::drawCrispVoxel(p, color);
                }
            }
            showCube();
            const uint32_t spent = uint32_t(millis() - now);
            if (spent < settings.frameMs)
                delay(settings.frameMs - spent);
            else yield();
        }
    }


    struct FibonacciSweepSettings {
        uint32_t frameMs = 16; // No wait of its own: showCube() holds 60 a second.
        uint32_t sweepMs = 8000;
        uint32_t edgeHoldMs = 400;
        uint32_t colorCycleMs = 18000;
        float degreesPerPlane = 45;
        unsigned scaffoldTrailPlanes = 8;
        unsigned spiralTrailPlanes = 8;
    };

    struct FibonacciDirectionCycle {
        uint8_t faces[4] = {0, 1, 2, 3};
        unsigned cursor = 4;
        uint8_t last = 255;
        uint8_t nextFace() {
            if (cursor == 4) {
                for (unsigned i = 3; i > 0; --i) {
                    const unsigned j = random8(i + 1);
                    const uint8_t saved = faces[i];
                    faces[i] = faces[j];
                    faces[j] = saved;
                }
                if (faces[0] == last) {
                    const unsigned j = 1 + random8(3);
                    const uint8_t saved = faces[0];
                    faces[0] = faces[j];
                    faces[j] = saved;
                }
                cursor = 0;
            }
            last = faces[cursor++];
            return last;
        }
    };

    // Golden scaffold: four quarter-turn copies of a path whose segments
    // shorten by 1/phi. It turns through every angle, so its lines are
    // anti-aliased. Its corners are whole lights when square, so there every
    // line lies exactly on a row: full brightness, nothing on its neighbors.
    // (GeometryEngine's drawGoldenScaffoldPlane blurs the square ones too.)
    static void drawScaffold(const GeometryEngine::PlaneFrame3D &plane, float halfU, float halfV,
                             const TextureState &texture, uint8_t brightness) {
        // Canvas centers fall between two lights, so lights sit at half steps.
        const auto snap = [](float v) { return copysignf(floorf(fabsf(v)) + .5f, v); };
        const auto corner = [&](unsigned arm, float a, float b) {
            return arm == 0   ? plane.point(snap(a * halfU), snap(b * halfV))
                   : arm == 1 ? plane.point(snap(-b * halfU), snap(a * halfV))
                   : arm == 2 ? plane.point(snap(-a * halfU), snap(-b * halfV))
                              : plane.point(snap(b * halfU), snap(-a * halfV));
        };
        for (unsigned arm = 0; arm < 4; ++arm) {
            float a = -1, b = -1, length = 2;
            auto from = corner(arm, a, b);
            for (unsigned step = 0; step < 5; ++step) {
                if (step % 4 == 0)
                    a += length;
                else if (step % 4 == 1)
                    b += length;
                else if (step % 4 == 2)
                    a -= length;
                else
                    b -= length;
                length *= .618034f;
                const auto to = corner(arm, a, b);
                CRGB color = texture.getFlowColor(uint8_t(step * 36));
                color.nscale8(brightness);
                GeometryEngine::drawSdfLine3D(from.x, from.y, from.z, to.x, to.y, to.z, 0, color, false, true);
                from = to;
            }
        }
    }

    // One leader crosses the cube, leaving stationary fading impressions on
    // planes it has actually passed. Moving delayed copies would re-enter the
    // starting face repeatedly and look like the pattern was restarting.
    static void animateFibonacciSweep(uint32_t durationMs, bool spiral, const FibonacciSweepSettings &settings) {
        const uint32_t started = millis();
        uint32_t lastFrame = started, lastSweep = 0;
        FibonacciDirectionCycle directions;
        unsigned face = directions.nextFace();
        TextureState texture(MODE_LINEAR_FLOW, RainbowColors_p, 1280.0f / max(uint32_t(1), settings.colorCycleMs));
        const uint32_t sweepMs = max(uint32_t(1), settings.sweepMs);
        const uint32_t hold = min(settings.edgeHoldMs, (sweepMs - 1) / 2);
        while (TestDemo::routineTimeRemaining(uint32_t(millis() - started), durationMs)) {
            const uint32_t now = millis(), elapsed = uint32_t(now - started), sweep = elapsed / sweepMs;
            const bool newSweep = sweep != lastSweep;
            if (newSweep) {
                face = directions.nextFace();
                lastSweep = sweep;
            }
            if (elapsed == 0 || newSweep) {
                const char *faceNames[] = {"-X", "+X", "-Y", "+Y"};
                Serial.printf(
                    "%s | from=%s | sweep=%lums | turn=%.1f degrees/plane | trail=%u planes including head | cycling Rainbow\n",
                    spiral ? "Fibonacci Spiral" : "Fibonacci", faceNames[face], (unsigned long)sweepMs,
                    double(settings.degreesPerPlane),
                    spiral ? settings.spiralTrailPlanes : settings.scaffoldTrailPlanes);
            }
            texture.advance(uint32_t(now - lastFrame));
            lastFrame = now;
            const unsigned axis = face / 2;
            const float normalHalf = axis == 0 ? RNDR_CX : axis == 1 ? RNDR_CY : RNDR_CZ;
            const float halfU = axis == 0 ? RNDR_CY : RNDR_CX;
            const float halfV = axis == 2 ? RNDR_CY : RNDR_CZ;
            const float progress = constrain((float(elapsed % sweepMs) - hold) / (sweepMs - 2 * hold), 0.0f, 1.0f);
            const float distance = 2 * normalHalf * progress;
            const unsigned trailPlanes = max(1u, spiral ? settings.spiralTrailPlanes : settings.scaffoldTrailPlanes);
            auto drawAt = [&](float position, uint8_t brightness) {
                const float depth = (face & 1 ? 1.0f : -1.0f) * (normalHalf - position);
                const float angle = position * settings.degreesPerPlane * (PI / 180);
                const float c = cosf(angle), s = sinf(angle);
                GeometryEngine::PlaneFrame3D plane;
                plane.center = {RNDR_CX, RNDR_CY, RNDR_CZ};
                if (axis == 0) {
                    plane.center.x += depth;
                    plane.u = {0, c, s};
                    plane.v = {0, -s, c};
                } else {
                    plane.center.y += depth;
                    plane.u = {c, 0, s};
                    plane.v = {-s, 0, c};
                }
                if (spiral)
                    GeometryEngine::drawFibonacciSpiral3D(plane, halfU, halfV, texture, brightness);
                else
                    drawScaffold(plane, halfU, halfV, texture, brightness);
            };
            clearAll();
            const int passedPlane = int(floorf(distance));
            const int firstPlane = max(0, passedPlane - int(trailPlanes) + 1);
            for (int plane = firstPlane; plane <= passedPlane; ++plane) {
                const float age = distance - plane;
                const uint8_t brightness = uint8_t(255 * constrain(1 - age / trailPlanes, 0.0f, 1.0f));
                if (brightness) drawAt(float(plane), brightness);
            }
            // The only moving pattern is the leader. At an integer plane it
            // coincides with its impression; strongest-hue blending prevents
            // duplicate brightness. Material color cycling remains continuous.
            drawAt(distance, 255);
            showCube();
            const uint32_t spent = uint32_t(millis() - now);
            if (spent < settings.frameMs)
                delay(settings.frameMs - spent);
            else
                yield();
        }
    }

    static void animateFibonacci(uint32_t durationMs) {
        // Spiral is disabled after audition; retain its sweep/geometry for later.
        animateFibonacciSweep(durationMs, false, FibonacciSweepSettings{});
    }

    enum class PrimeStudy { CoprimeWeave, PrimeSymmetry };
    struct PrimeStudySettings {
        uint32_t frameMs = 16; // No wait of its own: showCube() holds 60 a second.
        uint32_t colorCycleMs = TestDemo::ArmComparison::colorCycleMs;
        float ribbonHalfWidthFraction = .22f;
        float ribbonSpeedMultiplier = 2.0f;
        float ribbonTumblePhaseRate = TestDemo::ArmComparison::tumblePhaseRate;
        float primeTumblePhaseRate = TestDemo::ArmComparison::tumblePhaseRate;
        float primeArmSpeedMultiplier = 4.0f; // +300% arm motion; independent of shared tumble.
    };

    // Geometric auditions, not particle simulations. One bounded frame loop
    // handles timing/colors; existing geometry helpers own all voxel coverage.
    static void animatePrimeStudy(uint32_t durationMs, PrimeStudy study,
                                   const PrimeStudySettings &settings) {
        const uint32_t started = millis();
        uint32_t lastFrame = started;
        const float reach = max(1.0f, min(RNDR_CX, min(RNDR_CY, RNDR_CZ)));
        const GeometryEngine::Point3 center{RNDR_CX, RNDR_CY, RNDR_CZ};
        TextureState texture(MODE_LINEAR_FLOW, RainbowColors_p, 1280.0f / max(uint32_t(1), settings.colorCycleMs));
        const char *name = study == PrimeStudy::CoprimeWeave ? "Ribbons" : "Pinwheel Arms";
        Serial.printf("%s | cycling Rainbow | target=%lums | color cycle=%lums\n", name,
                      (unsigned long)settings.frameMs, (unsigned long)settings.colorCycleMs);
        if (study == PrimeStudy::CoprimeWeave)
            Serial.printf("Ribbons | motion=%.1fx | pivot=cube center | tumble phase=%.1f deg/s\n",
                          double(settings.ribbonSpeedMultiplier), double(settings.ribbonTumblePhaseRate));
        else Serial.printf("Pinwheel Arms | arms=3/5/7 | arm speed=%.1fx | shared slow tumble\n",
                           double(settings.primeArmSpeedMultiplier));
        while (TestDemo::routineTimeRemaining(uint32_t(millis() - started), durationMs)) {
            const uint32_t now = millis(), elapsed = uint32_t(now - started);
            texture.advance(uint32_t(now - lastFrame));
            lastFrame = now;
            clearAll();
            const float periods[] = {5, 7, 11};
            if (study == PrimeStudy::CoprimeWeave) {
                // Rotate the whole local weave around the cube center. The
                // width vectors rotate with the centerlines, preserving each
                // ribbon's cross section and their relative arrangement.
                const GeometryEngine::TumbleRotation
                    rotation(GeometryEngine::tumbleAngles(float(elapsed) * .001f * settings.ribbonTumblePhaseRate,
                                                          1.0f));
                for (unsigned ribbon = 0; ribbon < 3; ++ribbon) {
                    const uint32_t period =
                        max(uint32_t(1), uint32_t(periods[ribbon] * 1000 / max(.01f, settings.ribbonSpeedMultiplier)));
                    const float phase = TWO_PI * float(elapsed % period) / period;
                    GeometryEngine::Point3 width{0, 0, 0};
                    const float halfWidth = reach * settings.ribbonHalfWidthFraction;
                    if (ribbon == 0)
                        width.z = halfWidth;
                    else if (ribbon == 1)
                        width.x = halfWidth;
                    else
                        width.y = halfWidth;
                    width = rotation.apply(width);
                    GeometryEngine::drawRibbon3D(
                        [&](float t) -> GeometryEngine::Point3 {
                            const float along = (2 * t - 1) * reach;
                            const float bend = reach * .68f * sinf(TWO_PI * t + phase);
                            const float drift = reach * .38f * sinf(PI * t + phase);
                            const auto p = rotation.apply(ribbon == 0   ? GeometryEngine::Point3{along, bend, drift}
                                                          : ribbon == 1 ? GeometryEngine::Point3{drift, along, bend}
                                                                        : GeometryEngine::Point3{bend, drift, along});
                            return {center.x + p.x, center.y + p.y, center.z + p.z};
                        },
                        width, unsigned(ceilf(reach * 8)), texture, uint8_t(ribbon * 85));
                }
            } else {
                // Distinct radial orders occupy three orthogonal planes. Slow
                // shared tumble changes the view without replacing arm motion.
                const GeometryEngine::TumbleRotation
                    rotation(GeometryEngine::tumbleAngles(float(elapsed) * .001f * settings.primeTumblePhaseRate,
                                                          1.0f));
                // Match Pinwheel's circumscribed radius. An inscribed radius
                // leaves diagonal arms buried inside the cube as it tumbles.
                const float outerReach =
                    .5f * sqrtf(float(RNDR_X) * RNDR_X + float(RNDR_Y) * RNDR_Y + float(RNDR_Z) * RNDR_Z);
                const float innerReach = .13f * reach;
                const unsigned arms[] = {3, 5, 7};
                // The arms reach past the faces: a piece this far out lights nothing.
                const auto outside = [](float a, float b, float half) {
                    constexpr float margin = .24f + 1.2f; // drawSdfLine3D's reach.
                    return min(a, b) > half + margin || max(a, b) < -half - margin;
                };
                for (unsigned figure = 0; figure < 3; ++figure) {
                    const uint32_t spinPeriod = max(uint32_t(1), uint32_t(periods[figure] * 2000 /
                                                                          max(.01f, settings.primeArmSpeedMultiplier)));
                    const float phase = TWO_PI * float(elapsed % spinPeriod) / spinPeriod;
                    for (unsigned arm = 0; arm < arms[figure]; ++arm) {
                        const unsigned samples =
                            unsigned(ceilf(outerReach)); // The arms bend so little that one piece a light is enough.
                        GeometryEngine::Point3 previous{0, 0, 0};
                        for (unsigned sample = 0; sample <= samples; ++sample) {
                            const float t = float(sample) / samples;
                            const float angle = phase + TWO_PI * arm / arms[figure] + .45f * t * sinf(phase);
                            const float r = innerReach + (outerReach - innerReach) * t;
                            const float u = r * cosf(angle), v = r * sinf(angle);
                            auto point = rotation.apply(figure == 0   ? GeometryEngine::Point3{u, v, 0}
                                                        : figure == 1 ? GeometryEngine::Point3{0, u, v}
                                                                      : GeometryEngine::Point3{v, 0, u});
                            if (sample && !outside(previous.x, point.x, RNDR_CX) &&
                                !outside(previous.y, point.y, RNDR_CY) && !outside(previous.z, point.z, RNDR_CZ)) {
                                // Full value (as Pinwheel
                                // Arms): lift each Rainbow color so its
                                // brightest channel is 255 (raw Rainbow peaks
                                // at 67% on orange, yellow, teal and purple).
                                const CRGB color =
                                    PaletteUtils::fullValue(texture.getFlowColor(uint8_t(figure * 85 + t * 42)));
                                GeometryEngine::drawSdfLine3D(center.x + previous.x, center.y + previous.y,
                                                              center.z + previous.z, center.x + point.x,
                                                              center.y + point.y, center.z + point.z, .24f, color,
                                                              false, true);
                            }
                            previous = point;
                        }
                    }
                }
            }
            showCube();
            const uint32_t spent = uint32_t(millis() - now);
            if (spent < settings.frameMs)
                delay(settings.frameMs - spent);
            else
                yield();
        }
    }

    static void animateCoprimeWeave(uint32_t durationMs) {
        animatePrimeStudy(durationMs, PrimeStudy::CoprimeWeave, PrimeStudySettings{});
    }
    static void animatePrimeSymmetry(uint32_t durationMs) {
        animatePrimeStudy(durationMs, PrimeStudy::PrimeSymmetry, PrimeStudySettings{});
    }

    // ==========================================
    // Pure overloads (Intent Inference)
    // ==========================================
    
    // --- Hyperbolic Paraboloid ---
    static void animateHyperbolicParaboloid(uint32_t durationMs, float rotX, float rotY, float rotZ, CRGBPalette16 pal,
                                            ShaderMode sMode, float flexRate = 60.0f) {
        animateHyperbolicParaboloidInternal(durationMs, rotX, rotY, rotZ, sMode, pal, flexRate);
    }
    static void animateHyperbolicParaboloid(uint32_t durationMs, float rotX, float rotY, float rotZ,
                                            CRGB::HTMLColorCode colorCode, float flexRate = 60.0f) {
        animateHyperbolicParaboloidInternal(durationMs, rotX, rotY, rotZ, MODE_SOLID, CRGBPalette16(CRGB(colorCode)),
                                            flexRate);
    }
    static void animateHyperbolicParaboloid(uint32_t durationMs, float rotX, float rotY, float rotZ, CRGB color,
                                            float flexRate = 60.0f) {
        animateHyperbolicParaboloidInternal(durationMs, rotX, rotY, rotZ, MODE_SOLID, CRGBPalette16(color), flexRate);
    }
    static void animateHyperbolicParaboloid(uint32_t durationMs, float rotX, float rotY, float rotZ, ShaderMode sMode,
                                            float flexRate = 60.0f) {
        animateHyperbolicParaboloidInternal(durationMs, rotX, rotY, rotZ, sMode, PaletteUtils::getSmartPalette(sMode),
                                            flexRate);
    }

    static void animateHyperbolicParaboloid(uint32_t durationMs, float degreesPerSecond, Orientation axis,
                                            CRGBPalette16 pal, ShaderMode sMode, float flexRate = 60.0f) {
        float sx = (axis == AXIS_X) ? degreesPerSecond : 0.0f;
        float sy = (axis == AXIS_Y) ? degreesPerSecond : 0.0f;
        float sz = (axis == AXIS_Z) ? degreesPerSecond : 0.0f;
        animateHyperbolicParaboloidInternal(durationMs, sx, sy, sz, sMode, pal, flexRate);
    }
    static void animateHyperbolicParaboloid(uint32_t durationMs, float degreesPerSecond, Orientation axis,
                                            CRGB::HTMLColorCode colorCode, float flexRate = 60.0f) {
        float sx = (axis == AXIS_X) ? degreesPerSecond : 0.0f;
        float sy = (axis == AXIS_Y) ? degreesPerSecond : 0.0f;
        float sz = (axis == AXIS_Z) ? degreesPerSecond : 0.0f;
        animateHyperbolicParaboloidInternal(durationMs, sx, sy, sz, MODE_SOLID, CRGBPalette16(CRGB(colorCode)),
                                            flexRate);
    }
    static void animateHyperbolicParaboloid(uint32_t durationMs, float degreesPerSecond, Orientation axis, CRGB color,
                                            float flexRate = 60.0f) {
        float sx = (axis == AXIS_X) ? degreesPerSecond : 0.0f;
        float sy = (axis == AXIS_Y) ? degreesPerSecond : 0.0f;
        float sz = (axis == AXIS_Z) ? degreesPerSecond : 0.0f;
        animateHyperbolicParaboloidInternal(durationMs, sx, sy, sz, MODE_SOLID, CRGBPalette16(color), flexRate);
    }
    static void animateHyperbolicParaboloid(uint32_t durationMs, float degreesPerSecond, Orientation axis,
                                            ShaderMode sMode, float flexRate = 60.0f) {
        float sx = (axis == AXIS_X) ? degreesPerSecond : 0.0f;
        float sy = (axis == AXIS_Y) ? degreesPerSecond : 0.0f;
        float sz = (axis == AXIS_Z) ? degreesPerSecond : 0.0f;
        animateHyperbolicParaboloidInternal(durationMs, sx, sy, sz, sMode, PaletteUtils::getSmartPalette(sMode),
                                            flexRate);
    }

    // --- Sine Waves ---
    // Every wave is on whole lights (Sine Wave Crisp promoted after the
    // BurnCube comparison). The rocking sheet: a radial wave tipped around X
    // (its Y edges rise and fall) or around Y.
    static void drawRockingWave(uint16_t phase, float angle, float amplitude, float angleScale,
                                bool aroundY, const TextureState &tex) {
        const float sine = sinf(angle), cosine = cosf(angle);
        const int crossSize = aroundY ? RNDR_Y : RNDR_X, alongSize = aroundY ? RNDR_X : RNDR_Y;
        const float crossCenter = aroundY ? RNDR_CY : RNDR_CX, alongCenter = aroundY ? RNDR_CX : RNDR_CY;
        for (int cross = 0; cross < crossSize; ++cross) {
            const float u = cross - crossCenter;
            float tipped, wz;
            const auto place = [&](float step) {
                const float along = step - alongCenter;
                const float height =
                    GeometryEngine::sineWaveHeight(sqrtf(u * u + along * along), angleScale, phase, amplitude);
                tipped = alongCenter + along * cosine - height * sine;
                wz = RNDR_CZ + along * sine + height * cosine;
            };
            const auto color = [&]() {
                const int a = constrain(int(lroundf(tipped)), 0, alongSize - 1);
                return tex.getColor(aroundY ? a : cross, aroundY ? cross : a,
                                    constrain(int(lroundf(wz)), 0, RNDR_Z - 1));
            };
            const auto light = [&]() {
                const int a = lroundf(tipped), z = lroundf(wz);
                if (a < 0 || a >= alongSize || z < 0 || z >= RNDR_Z) return;
                setVoxel(aroundY ? a : cross, aroundY ? cross : a, z, color());
            };
            int previous = 0;
            for (int step = 0; step < alongSize; ++step) {
                place(step);
                light();
                // Tipping stretches part of the sheet; fill the row it skips.
                const int row = lroundf(tipped);
                if (step && abs(row - previous) > 1) {
                    place(step - 0.5f);
                    light();
                }
                previous = row;
            }
        }
    }

    static void animateRockingSineWave(uint32_t durationMs, float waveSpeed, const CRGBPalette16 &palette,
                                       ShaderMode shader, bool aroundY = false) {
        constexpr float rockPeriodMs = 8000.0f;
        constexpr float maxTilt = 25.0f * PI / 180.0f;
        const float extent = min(RNDR_X, RNDR_Y);
        const float angleScale = 65536.0f / extent;
        // Leave vertical room for the lifted edge of the rocking sheet.
        const float amplitude = min(RNDR_CZ - 0.5f, extent * 0.28f);
        TextureState tex(shader, palette, 1.0f); // Normal 1x color clock.
        const uint32_t start = millis();
        uint32_t lastFrame = start;
        while (TestDemo::routineTimeRemaining(uint32_t(millis() - start), durationMs)) {
            const uint32_t now = millis();
            const uint32_t elapsed = now - start;
            tex.advance(now - lastFrame);
            lastFrame = now;
            const uint16_t phase = uint16_t(fmodf(waveSpeed * elapsed, 360.0f) * (65536.0f / 360.0f));
            clearAll();
            drawRockingWave(phase, maxTilt * sinf(TWO_PI * elapsed / rockPeriodMs), amplitude, angleScale, aroundY,
                            tex);
            showCube();
            yield();
        }
    }

    static void animateSineWave(uint32_t durationMs, Orientation axis, WaveShape shape, int period, CRGBPalette16 pal, ShaderMode sMode, float waveSpeed = 0.8f) { animateSineWaveInternal(durationMs, axis, shape, period, sMode, pal, waveSpeed); }
    static void animateSineWave(uint32_t durationMs, Orientation axis, WaveShape shape, int period, CRGB::HTMLColorCode colorCode, float waveSpeed = 0.8f) { animateSineWaveInternal(durationMs, axis, shape, period, MODE_SOLID, CRGBPalette16(CRGB(colorCode)), waveSpeed); }
    static void animateSineWave(uint32_t durationMs, Orientation axis, WaveShape shape, int period, CRGB color, float waveSpeed = 0.8f) { animateSineWaveInternal(durationMs, axis, shape, period, MODE_SOLID, CRGBPalette16(color), waveSpeed); }
    static void animateSineWave(uint32_t durationMs, Orientation axis, WaveShape shape, int period, ShaderMode sMode, float waveSpeed = 0.8f) { animateSineWaveInternal(durationMs, axis, shape, period, sMode, PaletteUtils::getSmartPalette(sMode), waveSpeed); }

#ifdef TARGET_2026_CUBOID
    // --- Sine Wave Split (2026 Engine) ---
    static void animateSineWaveSplit2026(uint32_t durationMs, int period, SplitWaveMode2026 mode, CRGBPalette16 pal, ShaderMode sMode, float waveSpeed = 0.8f) { animateSineWaveSplit2026Internal(durationMs, period, mode, sMode, pal, waveSpeed); }
    static void animateSineWaveSplit2026(uint32_t durationMs, int period, SplitWaveMode2026 mode, CRGB::HTMLColorCode colorCode, float waveSpeed = 0.8f) { animateSineWaveSplit2026Internal(durationMs, period, mode, MODE_SOLID, CRGBPalette16(CRGB(colorCode)), waveSpeed); }
    static void animateSineWaveSplit2026(uint32_t durationMs, int period, SplitWaveMode2026 mode, CRGB color, float waveSpeed = 0.8f) { animateSineWaveSplit2026Internal(durationMs, period, mode, MODE_SOLID, CRGBPalette16(color), waveSpeed); }
    static void animateSineWaveSplit2026(uint32_t durationMs, int period, SplitWaveMode2026 mode, ShaderMode sMode, float waveSpeed = 0.8f) { animateSineWaveSplit2026Internal(durationMs, period, mode, sMode, PaletteUtils::getSmartPalette(sMode), waveSpeed); }
#endif

 // Callers for Wobbling Dish
    static void animateWobblingDish(uint32_t durationMs, bool intersectCenter = false, float rpm = 45.0f) { animateWobblingDishInternal(durationMs, rpm, intersectCenter); }
    
};
