#pragma once
#include "ParticleEffectSupport.h"
#include "SoftPoint.h"
#include "TrailFade.h"
#include "StreamerGeometry.h"
#include "TextureEngine.h"
#include "PinwheelLayout.h"

enum BlackHoleOrbit {
    ORBIT_SYNC = 0,    // One majestic Saturn ring (All stars share the exact same 3D plane)
    ORBIT_SPLIT = 1,   // Dual-axis gyroscope (Inner ring and Outer ring tumble independently)
    ORBIT_CHAOTIC = 2  // Quantum swarm (Every single star gets a unique, randomized trajectory)
};

class Swirls {
public:
    struct AttractorSettings {
        uint8_t mass = 100, particles = 195, size = 2, collide = 0, friction = 16;
        bool ageColor = false, move = false, swallow = false;
        float nozzleExclusionRadius = 7.0f; // Voxels from the cube center.
        bool tangentAim = false; // Keep initial shots from entering the exclusion sphere.
    };

    struct GalaxySettings {
        uint8_t speed = 80, intensity = 128, size = 1, color = 4;
        uint8_t arms = 3; // Share the existing particle budget across evenly spaced arms.
        bool starfield = false, trace = false;
        // Tumble in 3D instead of rocking +/-45 degrees.
        // Degrees per second about x, y and z; unequal rates never repeat a pose.
        float tumbleX = 7.0f, tumbleY = 11.0f, tumbleZ = 4.0f;
        float rate = 1.0f; // Turning, tumbling and color together.
        float discParticleFraction = 0.5f; // Leave dark gaps between the visible spiral arms.
    };

    // Inspired by WLED's PS Galaxy (DedeHai).
    static void animatePSGalaxy(uint32_t durationMs) {
        animatePSGalaxy(durationMs, GalaxySettings{});
    }

    static void animatePSGalaxy(uint32_t durationMs, const GalaxySettings& settings,
                              const CRGBPalette16* selectedPalette = nullptr) {
        using namespace ParticleEffectSupport;
        const CRGBPalette16 palette = selectedPalette ? *selectedPalette : CRGBPalette16(RainbowColors_p);
        const Point3 center{RNDR_CX, RNDR_CY, RNDR_CZ};
        const int colorControl = min(31, int(settings.color));
        const int huePeriod = (33 - colorControl) >> 1;
        const uint8_t size = settings.trace ? uint8_t(settings.size != 0) : settings.size;
        Pool pool(population(settings.starfield ? maxParticles :
                             max(1, int(maxParticles * constrain(settings.discParticleFraction, 0.0f, 1.0f)))));
        if (!settings.starfield) {
            // Persistent normalized spiral seeds. Their coordinates describe the disc,
            // not world positions. No inward force, aging, or center-born replacements:
            // those progressively collapsed the previously full-sized galaxy.
            const int arms = constrain(int(settings.arms), 1, pool.size());
            for (int i = 0; i < pool.size(); ++i) {
                const int arm = i % arms;
                const int armParticles = (pool.size() - 1 - arm) / arms + 1;
                const float fraction = (i / arms + 0.5f) / armParticles;
                const float r = 0.15f + 0.85f * fraction;
                const float angle = arm * (TWO_PI / arms) + 4.5f * fraction + sample(-0.10f, 0.10f);
                pool[i] = {true, uint8_t(i * 256 / pool.size()),
                           {{r * cosf(angle), r * sinf(angle), sample(-0.02f, 0.02f)}, {0, 0, 0}},
                           1.0f, 0.0f, 1.0f, 0.0f, CRGB::Black, 0};
            }
        }
        uint8_t hue = random8();
        float hueFrames = 0.0f;
        float elapsedSeconds = 0.0f;
        run(durationMs, settings.trace ? 250 : 0, [&](uint32_t tick) {
            elapsedSeconds += dt * settings.rate;
            if (effectFrameDue(tick)) {
                hueFrames += settings.rate;
                if (hueFrames >= huePeriod) {
                    hueFrames -= huePeriod;
                    hue += 2;
                }
                if (settings.starfield && random8() < (10 + (settings.intensity >> 1)) * volumeScale) {
                    const Point3 v{sample(-7, 7) * referenceVelocity, sample(-7, 7) * referenceVelocity,
                                   sample(-7, 7) * referenceVelocity};
                    pool.spawn({true, hue, {center, v}, 1.0f, 0.0f, 1.0f,
                                42.0f / sample(800, 4000), CRGB::Black, 0});
                }
            }
            if (!settings.starfield) return;
            for (int i = 0; i < pool.size(); ++i) {
                auto& p = pool[i];
                if (!p.active) continue;
                advance(p, dt);
                auto& pos = p.motion.position;
                const float x = pos.x - center.x, y = pos.y - center.y, z = pos.z - center.z;
                const float distance = sqrtf(x * x + y * y + z * z);
                const float expand = (1 + (1 + (settings.speed >> 1)) * distance * 64.0f) * (42.0f / 400000.0f);
                pos.x += dt * (expand * x + referenceVelocity * y);
                pos.y += dt * (expand * y - referenceVelocity * x);
                pos.z += dt * expand * z;
                p.active = p.active && pos.x > -1 && pos.x < RNDR_X && pos.y > -1 && pos.y < RNDR_Y &&
                           pos.z > -1 && pos.z < RNDR_Z;
            }
        }, [&] {
            // Coherent rotation with bounded shear keeps the arms readable. Unbounded
            // differential rotation would eventually wind them into a filled ellipse.
            const float orbit = elapsedSeconds * (0.12f + settings.speed * 0.0025f);
            const auto discPoint = [&](int i) -> Point3 {
                const auto& seed = pool[i].motion.position;
                const float r = sqrtf(seed.x * seed.x + seed.y * seed.y);
                const float angle = atan2f(seed.y, seed.x) - orbit +
                                    0.18f * sinf(elapsedSeconds * 0.35f + r * 3.0f);
                return {r * cosf(angle), r * sinf(angle), seed.z};
            };
            const GeometryEngine::TumbleRotation rotation({elapsedSeconds * settings.tumbleX,
                                                          elapsedSeconds * settings.tumbleY,
                                                          elapsedSeconds * settings.tumbleZ});
            const Point3 u = rotation.apply({1, 0, 0}), v = rotation.apply({0, 1, 0});
            float extent = 0.001f;
            if (!settings.starfield) {
                for (int i = 0; i < pool.size(); ++i) {
                    const Point3 p = discPoint(i);
                    extent = max(extent, sqrtf(p.x * p.x + p.y * p.y));
                }
            }
            // Largest round disc that fits the cube in this pose: along each axis
            // the disc reaches radius * sqrt(u^2 + v^2). Bounded: 7.5 face-on,
            // about 9.2 with the normal on a body diagonal (16^3).
            const float thickness = 0.02f * min(RNDR_CX, min(RNDR_CY, RNDR_CZ));
            const float half[3] = {RNDR_CX, RNDR_CY, RNDR_CZ};
            const float reachU[3] = {u.x, u.y, u.z}, reachV[3] = {v.x, v.y, v.z};
            float radius = 1e9f;
            for (int axis = 0; axis < 3; ++axis) {
                const float reach = sqrtf(reachU[axis] * reachU[axis] + reachV[axis] * reachV[axis]);
                if (reach > 0.001f) radius = min(radius, (half[axis] - thickness) / reach);
            }
            for (int i = 0; i < pool.size(); ++i) {
                const auto& p = pool[i];
                if (!p.active) continue;
                Point3 display = p.motion.position;
                uint8_t index = p.type;
                if (!settings.starfield) {
                    const Point3 local = discPoint(i);
                    const float normal = local.z * thickness / 0.02f;
                    const Point3 turned = rotation.apply({local.x * radius / extent,
                                                          local.y * radius / extent, normal});
                    display = {center.x + turned.x, center.y + turned.y, center.z + turned.z};
                    index = uint8_t(int((atan2f(local.y, local.x) + PI) * (256.0f / TWO_PI)) + int(hue));
                } else {
                    const float x = display.x - center.x, y = display.y - center.y, z = display.z - center.z;
                    const float distance = sqrtf(x * x + y * y + z * z);
                    if (colorControl == 0)
                        index = uint8_t(min(180.0f, 180.0f * distance / ((RNDR_X + RNDR_Y + RNDR_Z) / 6.0f)));
                    if (colorControl == 31) index = uint8_t(int(p.life * 42.0f / p.decay) >> 2);
                }
                auto color = ColorFromPalette(palette, index);
                if (settings.starfield) color.nscale8(uint8_t(min(255.0f, 84.0f * p.life / p.decay)));
                // Each star's nearest light at full color, as Black Hole.
                if (!settings.starfield)
                    SoftPoint::draw(display.x, display.y, display.z, PaletteUtils::fullValue(color));
                else if (size == 0) drawParticlePoint(display, color);
                else if (settings.trace) drawSmooth(display, color, false);
                else drawBall(display, 0.65f + size / 64.0f, color, false);
            }
        });
    }

    // ==========================================
    // Black hole (Lissajous Orbits)
    // ==========================================
    // Inspired by WLED's Black Hole (Stepko, Andrew Tuline).
    // The stars glide between lights at full color instead of hopping; the center
    // stays one crisp light.
    static void animateBlackHole(uint32_t durationMs, CRGBPalette16 pal, ShaderMode sMode,
                                 BlackHoleOrbit orbitStyle = ORBIT_SYNC) {
        uint32_t startTime = millis();
        uint32_t lastFrame = millis();

        // Dynamically scale the star count so it looks dense on both 8x8x16 and 16^3
        const int numOuter = (RNDR_X > 8) ? 12 : 6;
        const int numInner = (RNDR_X > 8) ? 6 : 3;

        // Construct the 3D paint brush based on user arguments
        TextureState tex(sMode, pal, 1.0f);

        float tBase = 0.0f;
        TrailFade trail(55, 33); // Tuned at 33 ms a frame.

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            uint32_t now = millis();
            uint32_t deltaMs = now - lastFrame;
            if (deltaMs == 0) { yield(); continue; }
            lastFrame = now;

            tBase += (deltaMs / 1000.0f) * 1.5f; // Global orbit speed scalar

            // 1. Volumetric fade (The Comet Trails)
            trail.fade(deltaMs);

            // 2. The singularity
            // A persistent, crisp white dot at the dead center of the array
            int cx = (int)RNDR_CX;
            int cy = (int)RNDR_CY;
            int cz = (int)RNDR_CZ;
            setVoxel(cx, cy, cz, CRGB::White);

            // 3. Draw orbits
            auto drawOrbit = [&](int count, float radiusMultiplier, int tier) {
                for (int i = 0; i < count; i++) {
                    uint16_t phaseX, phaseY, phaseZ;

                    if (orbitStyle == ORBIT_SYNC) {
                        // All stars share the same frequency multipliers.
                        // The (i * 8192) evenly spaces them around the single ring.
                        phaseX = (uint16_t)(uint32_t)(tBase * 11000) + (i * 8192);
                        phaseY = (uint16_t)(uint32_t)(tBase * 13000) + (i * 8192);
                        phaseZ = (uint16_t)(uint32_t)(tBase * 9000)  + (i * 8192);
                    }
                    else if (orbitStyle == ORBIT_SPLIT) {
                        // Frequencies are aggressively shifted based on the 'tier' (0 or 1).
                        phaseX = (uint16_t)(uint32_t)(tBase * (11000 + tier * 4500)) + (i * 8192);
                        phaseY = (uint16_t)(uint32_t)(tBase * (13000 + tier * 3500)) + (i * 8192);
                        phaseZ = (uint16_t)(uint32_t)(tBase * (9000  + tier * 5500)) + (i * 8192);
                    }
                    else { // ORBIT_CHAOTIC
                        // Generate a globally unique ID for each star to decouple every plane
                        int uniqueId = (tier * 10) + i;
                        phaseX = (uint16_t)(uint32_t)(tBase * (11000 + uniqueId * 1500)) + (i * 8192);
                        phaseY = (uint16_t)(uint32_t)(tBase * (13000 - uniqueId * 1100)) + (i * 8192);
                        phaseZ = (uint16_t)(uint32_t)(tBase * (9000  + uniqueId * 1800)) + (i * 8192);
                    }

                    // Map the sine waves (-32767 to 32767) to the physical rendering limits
                    float xPos = RNDR_CX + (sin16(phaseX) / 32768.0f) * (RNDR_CX * radiusMultiplier);
                    float yPos = RNDR_CY + (sin16(phaseY) / 32768.0f) * (RNDR_CY * radiusMultiplier);
                    float zPos = RNDR_CZ + (sin16(phaseZ) / 32768.0f) * (RNDR_CZ * radiusMultiplier);

                    int px = constrain((int)roundf(xPos), 0, RNDR_X - 1);
                    int py = constrain((int)roundf(yPos), 0, RNDR_Y - 1);
                    int pz = constrain((int)roundf(zPos), 0, RNDR_Z - 1);

                    CRGB starColor = tex.getColor(px, py, pz);
                    SoftPoint::draw(xPos, yPos, zPos, PaletteUtils::fullValue(starColor));
                }
            };

            // Outer stars: Tier 0
            drawOrbit(numOuter, 1.0f, 0);

            // Inner stars: Tier 1
            drawOrbit(numInner, 0.45f, 1);

            showCube();
            tex.advance(deltaMs); // Push the internal texture clock forward
            yield();
        }
    }
    // Overload: Shader Mode + Custom Orbit (Defaults to Rainbow Palette)
    static void animateBlackHole(uint32_t durationMs, ShaderMode sMode, BlackHoleOrbit orbitStyle = ORBIT_SYNC) {
        animateBlackHole(durationMs, RainbowColors_p, sMode, orbitStyle);
    }

    // Overload: The Ultimate Default (Rainbow + Linear Flow + Synchronized)
    static void animateBlackHole(uint32_t durationMs) {
        animateBlackHole(durationMs, RainbowColors_p, MODE_LINEAR_FLOW, ORBIT_SYNC);
    }

    // Inspired by WLED's PS Attractor (DedeHai).
    static void animateAttractor(uint32_t durationMs) {
        animateAttractor(durationMs, AttractorSettings{});
    }

    static void animateAttractor(uint32_t durationMs, const AttractorSettings& settings,
                                 const CRGBPalette16& palette = OceanColors_p) {
        using namespace ParticleEffectSupport;
        const Point3 center{RNDR_CX, RNDR_CY, RNDR_CZ};
        const float faceDistance = min(RNDR_CX, min(RNDR_CY, RNDR_CZ));
        const float colorScale = 36.0f / max(1.0f, 0.94f * faceDistance);
        const float exclusionRadius = constrain(settings.nozzleExclusionRadius, 0.0f, max(0.0f, faceDistance - 1.0f));
        const float exclusionRadiusSq = exclusionRadius * exclusionRadius;
        Motion nozzle{{1.0f, center.y, 1.0f}, {-7 * referenceVelocity, 0, 0}};
        Motion attractor{center, {0, 0, -7 * referenceVelocity}};
        Pool pool(population((25 + 165 * settings.particles / 255) * maxParticles / 256));
        const int frictionPeriod = 33 - min(31, int(settings.friction));
        const float bounce = (120 + 135 * settings.collide / 255.0f) / 255.0f;
        const uint8_t size = settings.size >> 1;
        uint32_t frame = 0;
        uint8_t hue = random8();
        float emission = 0.0f;
        const auto bounceAxis = [](float& position, float& normal, float& tangentA, float& tangentB, int extent) {
            const float incoming = normal;
            resolveSide(position, normal, extent, Side::Bounce, 1.0f, 1.0f);
            if (normal == incoming) return;

            // A rough bounce moves speed along the wall. On a cube,
            // split that transfer between the wall's two tangent directions.
            const float total = fabsf(normal) + fabsf(tangentA) + fabsf(tangentB);
            const float transfer = fabsf(normal) * (200.0f / 255.0f);
            const float split = sample(0.0f, 1.0f);
            tangentA += sample(-transfer, transfer) * split;
            tangentB += sample(-transfer, transfer) * (1.0f - split);
            normal = copysignf(max(0.0f, total - fabsf(tangentA) - fabsf(tangentB)), normal);
        };
        const auto moveEmitter = [&](Motion& emitter) {
            advance(emitter, 1.0f / 42, {}, 1.0f);
            auto& p = emitter.position;
            auto& v = emitter.velocity;
            bounceAxis(p.z, v.z, v.x, v.y, RNDR_Z);
            bounceAxis(p.x, v.x, v.y, v.z, RNDR_X);
            bounceAxis(p.y, v.y, v.x, v.z, RNDR_Y);
        };
        run(durationMs, 0, [&](uint32_t tick) {
            const bool emitFrame = effectFrameDue(tick);
            bool applyFriction = false;
            if (emitFrame) {
                if (settings.move && frame % 3 == 0) moveEmitter(attractor);
                if (frame % 5 == 0) ++hue;
                applyFriction = frame % frictionPeriod == 0;
                // At 16³ try one launch per update while a particle slot is free.
                emission += volumeScale;
                if (emission >= 1.0f) {
                    emission -= 1.0f;
                    // Rotate the aim in XZ and alternate opposing shots from the same nozzle.
                    // A smaller spread along Y gives the spray some depth.
                    const uint16_t angle = uint16_t((frame + 1) * 256u + ((frame & 1) ? 0x7FFFu : 0u));
                    Point3 v{
                        (int32_t(cos16(angle)) * 12 / 32600 + int(random8(8)) - 4) * referenceVelocity,
                        sample(-1.0f, 1.0f) * referenceVelocity,
                        (int32_t(sin16(angle)) * 12 / 32600 + int(random8(8)) - 4) * referenceVelocity
                    };
                    if (settings.tangentAim && exclusionRadius > 0.0f) {
                        // Restrict the final spread-adjusted launch ray, preserving speed.
                        // Outside the sphere, an inward shot may still clear its edge.
                        // Clamp only rays that would enter it to the nearest tangent ray.
                        const Point3 offset{nozzle.position.x - center.x, nozzle.position.y - center.y,
                                            nozzle.position.z - center.z};
                        const float distanceSq = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z;
                        const float speed = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
                        if (distanceSq > 0.0f && speed > 0.0f) {
                            const float distance = sqrtf(distanceSq);
                            const Point3 normal{offset.x / distance, offset.y / distance, offset.z / distance};
                            const float radial = v.x * normal.x + v.y * normal.y + v.z * normal.z;
                            const float tangentRatio = min(1.0f, exclusionRadius / distance);
                            const float minimumRadial = -speed * sqrtf(max(0.0f, 1.0f - tangentRatio * tangentRatio));
                            if (radial < minimumRadial) {
                                Point3 tangent{v.x - radial * normal.x, v.y - radial * normal.y,
                                               v.z - radial * normal.z};
                                float length = sqrtf(tangent.x * tangent.x + tangent.y * tangent.y + tangent.z * tangent.z);
                                if (length < 0.0001f) {
                                    // A directly inward shot has no preferred tangent direction.
                                    tangent = fabsf(normal.x) < 0.9f ? Point3{0, normal.z, -normal.y}
                                                                            : Point3{-normal.z, 0, normal.x};
                                    length = sqrtf(tangent.x * tangent.x + tangent.y * tangent.y + tangent.z * tangent.z);
                                }
                                const float scale = speed * tangentRatio / length;
                                v = {normal.x * minimumRadial + tangent.x * scale,
                                     normal.y * minimumRadial + tangent.y * scale,
                                     normal.z * minimumRadial + tangent.z * scale};
                            }
                        }
                    }
                    pool.spawn({true, hue, {nozzle.position, v}, 1.0f, 0.0f, 1.0f,
                                42.0f / random16(50, 350), CRGB::Black, 0});
                }
                moveEmitter(nozzle);
                // The invisible sphere is a wall for the nozzle only.
                auto& p = nozzle.position;
                auto& v = nozzle.velocity;
                const Point3 offset{p.x - center.x, p.y - center.y, p.z - center.z};
                const float distanceSq = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z;
                if (distanceSq < exclusionRadiusSq) {
                    const float distance = sqrtf(distanceSq);
                    const Point3 normal = distance > 0.0f
                        ? Point3{offset.x / distance, offset.y / distance, offset.z / distance}
                        : Point3{1.0f, 0.0f, 0.0f};
                    p = {center.x + exclusionRadius * normal.x, center.y + exclusionRadius * normal.y,
                         center.z + exclusionRadius * normal.z};
                    const float inward = v.x * normal.x + v.y * normal.y + v.z * normal.z;
                    if (inward < 0.0f) {
                        v.x -= 2.0f * inward * normal.x;
                        v.y -= 2.0f * inward * normal.y;
                        v.z -= 2.0f * inward * normal.z;
                    }
                }
                ++frame;
            }
            for (int i = 0; i < pool.size(); ++i) {
                auto& p = pool[i];
                if (!p.active) continue;
                auto& v = p.motion.velocity;
                const auto& pos = p.motion.position;
                const Point3 delta{attractor.position.x - pos.x, attractor.position.y - pos.y,
                                   attractor.position.z - pos.z};
                const float r2 = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
                // Soften the central pull; age particles quickly in Swallow mode.
                const float force = settings.mass * referenceGravity / max(2.0f, r2);
                constexpr float limit = 120.0f * referenceVelocity;
                const auto updateVelocity = [&](float speed, float offset) {
                    speed = constrain(speed + force * offset * dt, -limit, limit);
                    // Retain fractional velocity so the drag doesn't drain the orbit into the center.
                    return applyFriction ? speed * (253.0f / 255.0f) : speed;
                };
                v = {updateVelocity(v.x, delta.x), updateVelocity(v.y, delta.y), updateVelocity(v.z, delta.z)};
                advance(p.motion, dt, {}, 1.0f);
                p.life -= p.decay * dt * (settings.swallow && r2 < 2.0f ? 9.0f : 1.0f);
                if (p.life <= 0.0f) p.active = false;
            }
            if (settings.collide) collide(pool, bounce, false, [size](const Particle&) {
                return size == 0 ? 0.5f : min(2.0f, 1.0f + size * (52.0f / 4096.0f));
            });
        }, [&] {
            for (int i = 0; i < pool.size(); ++i) {
                const auto& p = pool[i];
                if (!p.active) continue;
                const auto& pos = p.motion.position;
                // A shared rainbow wave gives neighbors similar colors. Age nudges the hue
                // within that wave and fades particles in and out of the cloud.
                const float gradient = (pos.x - center.x + pos.z - center.z) * colorScale;
                const uint8_t index = settings.ageColor ? uint8_t(int(frame / 2) + int(gradient + 18.0f * p.life)) : p.type;
                const float elapsed = (1.0f - p.life) / p.decay;
                const uint8_t brightness = uint8_t(255.0f * min(1.0f, min(elapsed * 3.0f, p.life * 3.0f)));
                const auto color = ColorFromPalette(palette, index, brightness);
                if (size == 0) drawParticlePoint(p.motion.position, color);
                else if (size == 1) drawSmooth(p.motion.position, color, false);
                else drawBall(p.motion.position, 0.5f + size / 64.0f, color, false);
            }
        });
    }

    static void animateCyclone(uint32_t durationMs, int numStreamers, float volumePercent, CRGBPalette16 pal, ShaderMode sMode, float rps= 1.0f) {
        uint32_t startTime = millis();
        uint32_t lastFrame = millis();
        float masterPhase = 0.0f, anglePhase = 0.0f;
        float thickness = StreamerGeometry::getThicknessFromVolume(volumePercent);
        float radius = (RNDR_X / 2.0f) - thickness;

        // If there are more than 3 arms, proportionally slow down the RPMs
        // so the visual frequency (arms per second) remains identical.
        float adjustedRps = rps;
        if (numStreamers > 3) {
            adjustedRps = rps * (3.0f / (float)numStreamers);
        }

        float totalTwist = 140.0f;
        float lagPerLayer = totalTwist / (RNDR_Z - 1);
        float spinSpeed = adjustedRps * 360.0f;

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            uint32_t now = millis(); uint32_t deltaMs = now - lastFrame; lastFrame = now;
            clearAll();
            masterPhase += 0.33f * deltaMs;

            for (uint8_t z = 0; z < RNDR_Z; z++) {
                float zDistance = (RNDR_Z - 1) - z, lagAngle = zDistance * lagPerLayer;
                for (int i = 0; i < numStreamers; i++) {
                    float offsetAngle = (360.0f / numStreamers) * i;
                    uint32_t colorOffset = (512 / numStreamers) * i;

                    TextureState tex(sMode, pal, 1.0f);
                    tex.internalPhase = masterPhase + colorOffset + (z * 5);
                    tex.phase = (uint32_t)tex.internalPhase;
                    tex.initMath();

                    float rad = (anglePhase + offsetAngle - lagAngle) * 0.0174533f;
                    float cx = RNDR_CX + cos(rad) * radius, cy = RNDR_CY + sin(rad) * radius;

                    uint8_t ix0 = max(0, (int)round(cx - thickness - 1)),
                            ix1 = min((int)RNDR_X - 1, (int)round(cx + thickness + 1));
                    uint8_t iy0 = max(0, (int)round(cy - thickness - 1)),
                            iy1 = min((int)RNDR_Y - 1, (int)round(cy + thickness + 1));

                    for (uint8_t x = ix0; x <= ix1; x++) {
                        for (uint8_t y = iy0; y <= iy1; y++) {
                            float dx = cx - (float)x, dy = cy - (float)y, dist = sqrtf(dx * dx + dy * dy);
                            if (dist <= thickness) setVoxel(x, y, z, tex.getColor(x, y, z));
                        }
                    }
                }
            }
            showCube();
            anglePhase += spinSpeed * (deltaMs / 1000.0f);
            if (anglePhase >= 360.0f) anglePhase -= 360.0f;
            yield();
        }
    }
    static void animateCyclone(uint32_t durationMs, int numStreamers, float volumePercent,
                               CRGB::HTMLColorCode colorCode, float rps = 1.0f) {
        animateCyclone(durationMs, numStreamers, volumePercent, CRGBPalette16(CRGB(colorCode)), MODE_SOLID, rps);
    }
    static void animateCyclone(uint32_t durationMs, int numStreamers, float volumePercent, ShaderMode sMode,
                               float rps = 1.0f) {
        animateCyclone(durationMs, numStreamers, volumePercent, RainbowColors_p, sMode, rps);
    }

    // Four arms spiral up a funnel wall. They repeat every quarter turn, so at
    // fewer than about 25 frames a second they flicker instead of turning. The
    // slow math is done once per layer or per column, not for every light.
    static void animateTornado(uint32_t durationMs, CRGBPalette16 pal = CloudColors_p, float startingRevs = 1.0f) {
        const uint32_t startTime = millis();
        uint32_t lastFrame = startTime;
        float globalAngle = 0.0f, colorPhase = 0.0f;
        constexpr int maxDebris = 64;
        const int numDebris = min(int(RNDR_Z) * 3, maxDebris);
        float dZ[maxDebris], dAng[maxDebris], dRadOffset[maxDebris], dSpeed[maxDebris];
        for (int i = 0; i < numDebris; i++) {
            dZ[i] = random16(0, RNDR_Z * 10) / 10.0f;
            dAng[i] = random16(0, TWO_PI * 100) / 100.0f;
            dRadOffset[i] = random16(10, 20) / 10.0f;
            dSpeed[i] = random16(10, 30) / 10.0f;
        }
        const float maxRadius = (RNDR_X - 1) / 2.0f, wallThickness = 1.5f;
        float funnelRadius[RNDR_Z];
        for (int z = 0; z < RNDR_Z; z++)
            funnelRadius[z] = 0.5f + powf(float(z) / (RNDR_Z > 1 ? RNDR_Z - 1 : 1), 1.5f) * (maxRadius - 0.5f);

        while (TestDemo::routineTimeRemaining(uint32_t(millis() - startTime), durationMs)) {
            const uint32_t now = millis();
            const float seconds = (now - lastFrame) / 1000.0f;
            lastFrame = now;
            clearAll();
            const float progress = float(now - startTime) / durationMs,
                        currentRevs = startingRevs * (1.0f + progress * 2.5f);
            globalAngle = fmodf(globalAngle + currentRevs * TWO_PI * seconds, TWO_PI);
            colorPhase = fmodf(colorPhase + 150.0f * seconds, 256.0f);

            // How far each layer's arms are turned, and its color.
            float layerSin[RNDR_Z], layerCos[RNDR_Z];
            CRGB layerColor[RNDR_Z];
            for (int z = 0; z < RNDR_Z; z++) {
                const float turn = z * 0.5f - 4 * globalAngle;
                layerSin[z] = sinf(turn);
                layerCos[z] = cosf(turn);
                layerColor[z] = ColorFromPalette(pal, uint8_t(int(colorPhase) + z * 8), 255, LINEARBLEND);
            }
            for (int x = 0; x < RNDR_X; x++) {
                for (int y = 0; y < RNDR_Y; y++) {
                    const float dx = x - RNDR_CX, dy = y - RNDR_CY, distance = sqrtf(dx * dx + dy * dy);
                    // Sine and cosine of four times this column's angle.
                    const float c1 = distance > 0 ? dx / distance : 1, s1 = distance > 0 ? dy / distance : 0;
                    const float c2 = c1 * c1 - s1 * s1, s2 = 2 * c1 * s1;
                    const float c4 = c2 * c2 - s2 * s2, s4 = 2 * c2 * s2;
                    for (int z = 0; z < RNDR_Z; z++) {
                        const float fromWall = fabsf(distance - funnelRadius[z]);
                        if (fromWall >= wallThickness) continue;
                        const float arms = (s4 * layerCos[z] + c4 * layerSin[z] + 1.0f) * 0.5f;
                        const float intensity = (1.0f - fromWall / wallThickness) * (0.2f + 0.8f * arms);
                        CRGB color = layerColor[z];
                        color.nscale8(uint8_t(constrain(intensity, 0.0f, 1.0f) * 255.0f));
                        setVoxel(x, y, z, color);
                    }
                }
            }
            for (int i = 0; i < numDebris; i++) {
                dZ[i] += dSpeed[i] * seconds;
                if (dZ[i] >= RNDR_Z) {
                    dZ[i] = 0;
                    dAng[i] = random16(0, TWO_PI * 100) / 100.0f;
                }
                const int z = int(dZ[i]);
                const float radius = funnelRadius[z] * dRadOffset[i];
                dAng[i] = fmodf(dAng[i] + currentRevs * TWO_PI * 1.3f * seconds, TWO_PI);
                const float px = RNDR_CX + cosf(dAng[i]) * radius, py = RNDR_CY + sinf(dAng[i]) * radius;
                if (px >= 0 && px < RNDR_X && py >= 0 && py < RNDR_Y) {
                    CRGB color = ColorFromPalette(pal, uint8_t(int(colorPhase) + i * 15), 255, LINEARBLEND);
                    color |= CRGB(100, 100, 100);
                    const CRGB existing = getVoxel(int(px), int(py), z);
                    setVoxel(int(px), int(py), z, existing + color);
                }
            }
            showCube();
            yield();
        }
    }

    static constexpr uint32_t pinwheelArmHoldMs = 7000;
    static constexpr uint32_t pinwheelArmsCycleMs = 4 * pinwheelArmHoldMs;

    // keepRunning (optional) replaces the timer, as for Drift Rose: the
    // audio deck's copy stops on Next.
    static void animatePinwheelArms(uint32_t durationMs, uint8_t effectSpeed, bool comparison = false,
                                    bool (*keepRunning)() = nullptr) {
        using GeometryEngine::Point3;
        constexpr uint32_t transitionMs = 1200;
        const float maxRadius = 0.5f * sqrtf(RNDR_X * RNDR_X + RNDR_Y * RNDR_Y + RNDR_Z * RNDR_Z);
        const uint32_t start = millis();
        uint32_t lastFrame = start;
        uint16_t rotationPhase = 0, spin = 0;
        while (keepRunning ? keepRunning() : TestDemo::routineTimeRemaining(uint32_t(millis() - start), durationMs)) {
            const uint32_t now = millis();
            const uint32_t deltaMs = now - lastFrame;
            if (deltaMs < 15u) {
                yield();
                continue;
            }
            lastFrame = now;
            const uint32_t elapsed = now - start;
            const int layout = (elapsed % pinwheelArmsCycleMs) / pinwheelArmHoldMs;
            const uint8_t hue = comparison ? uint8_t(uint64_t(elapsed) * 256 / TestDemo::ArmComparison::colorCycleMs)
                                           : uint8_t(elapsed * uint64_t(21) / 1000);
            Point3 frameDirections[10];
            CRGB frameColors[10];
            const uint32_t layoutAge = elapsed % pinwheelArmHoldMs;
            const float progress = elapsed >= pinwheelArmHoldMs && layoutAge < transitionMs
                ? float(layoutAge) / transitionMs : 1.0f;
            const int frameArms = PinwheelLayout::frame(layout, progress, hue, frameDirections, frameColors);
            const float pulse = (sin16(uint16_t(elapsed * effectSpeed / 24)) + 32768) / 65536.0f;
            const uint32_t speed = uint32_t((20 + effectSpeed / 3) * (1.0f + 0.10f * pulse) * deltaMs / 15.0f);
            if (comparison)
                spin = uint16_t(uint64_t(elapsed) * 65536 / TestDemo::ArmComparison::spinMs);
            else {
                rotationPhase += speed;
                spin += 20 * speed;
            }
            constexpr float degreesPerStep = 360.0f / 65536.0f;
            const float angle = rotationPhase * degreesPerStep;
            const GeometryEngine::TumbleRotation
                tumble(comparison
                           ? GeometryEngine::tumbleAngles(elapsed * .001f * TestDemo::ArmComparison::tumblePhaseRate,
                                                          1.0f)
                           : Point3{angle, 2 * angle, 3 * angle});
            const float bend = 1000.0f + 29000.0f * pulse * pulse;

            if (comparison)
                clearAll();
            else
                fadeAll(155);
            const float radiusStep = comparison ? .5f : .125f;
            for (float radius = 0; radius <= maxRadius; radius += radiusStep) {
                const uint16_t twist = spin - uint16_t(bend * radius / maxRadius);
                const float sine = sin16(twist) / 32768.0f, cosine = cos16(twist) / 32768.0f;
                const uint8_t brightness = comparison ? 255 : min(255, 64 + int(radius * 30));
                for (int arm = 0; arm < frameArms; ++arm) {
                    const auto& dir = frameDirections[arm];
                    const auto p = tumble.apply({radius * (dir.x * cosine - dir.y * sine),
                                                 radius * (dir.x * sine + dir.y * cosine), radius * dir.z});
                    CRGB color = frameColors[arm];
                    if (brightness < 255) color.nscale8(brightness);
                    if (comparison) {
                        // Match the other audition's full material brightness,
                        // coverage, and whole-hue overlaps. Normal Pinwheel's
                        // Wu accumulation/radial dimming remain available.
                        const float previousRadius = max(0.0f, radius - radiusStep);
                        const uint16_t previousTwist = spin - uint16_t(bend * previousRadius / maxRadius);
                        const float a = sin16(previousTwist) / 32768.0f, b = cos16(previousTwist) / 32768.0f;
                        const auto previous =
                            tumble.apply({previousRadius * (dir.x * b - dir.y * a),
                                          previousRadius * (dir.x * a + dir.y * b), previousRadius * dir.z});
                        GeometryEngine::drawSdfLine3D(RNDR_CX + previous.x, RNDR_CY + previous.y, RNDR_CZ + previous.z,
                                                      RNDR_CX + p.x, RNDR_CY + p.y, RNDR_CZ + p.z, .24f, color, false,
                                                      true);
                    } else GeometryEngine::drawWuVoxel(lroundf(256 * (RNDR_CX + p.x)),
                                                lroundf(256 * (RNDR_CY + p.y)),
                                                lroundf(256 * (RNDR_CZ + p.z)), color);
                }
            }
            showCube();
        }
    }

    static void animateAtomicOrbits(uint32_t durationMs) {
        using GeometryEngine::Point3;
        constexpr uint32_t ringTraceMs = 340, holdMs = 600;
        constexpr unsigned rings = 4;
        const Point3 center{RNDR_CX, RNDR_CY, RNDR_CZ};
        const float radius = min(RNDR_CX, min(RNDR_CY, RNDR_CZ)) * 0.9f;
        // Normals along tetrahedral directions avoid a common line of intersection.
        const Point3 normals[rings] = {{1, 1, 1}, {1, -1, -1}, {-1, 1, -1}, {-1, -1, 1}};
        const CRGBPalette16 rainbow = RainbowColors_p;
        TextureState nucleus(MODE_SOLID);
        const uint32_t started = millis();
        while (TestDemo::routineTimeRemaining(uint32_t(millis() - started), durationMs)) {
            const uint32_t elapsed = uint32_t(millis() - started);
            const uint32_t tumbleStart = rings * ringTraceMs + holdMs;
            const uint32_t movingMs = elapsed > tumbleStart ? elapsed - tumbleStart : 0;
            const GeometryEngine::TumbleRotation rotation(GeometryEngine::tumbleAngles(movingMs * 0.2f, 0.4f));

            clearAll();
            for (unsigned i = 0; i < rings; ++i) {
                const auto &n = normals[i];
                const float reveal = (float(elapsed) - i * ringTraceMs) / ringTraceMs;
                const float a = radius * 0.70710678f, b = radius * 0.40824829f;
                const Point3 u{a * n.y, -a * n.x, 0};
                const Point3 v{b * n.z * n.x, b * n.z * n.y, -2.0f * b};
                GeometryEngine::drawEllipse3D(center, rotation.apply(u), rotation.apply(v), reveal,
                                               rainbow, uint8_t(i * 64 + movingMs / 40));
            }
            nucleus.palette[0] = CHSV(uint8_t(elapsed / 48), 255, 255);
            GeometryEngine::drawSphere(center.x, center.y, center.z, radius * 0.29f,
                                       RENDER_SOLID, nucleus, 0, 0, 0, false);
            showCube();
            yield();
        }
    }
};
