#pragma once
#include "ParticleEngine.h"
#include "TestDemo.h"

namespace ParticleEffectSupport {
    using namespace ParticleEngine;

    constexpr float verticalScale = RNDR_Z / 16.0f;
    constexpr float volumeScale = RNDR_X * RNDR_Y * RNDR_Z / 4096.0f;
    constexpr float dt = 0.016667f;
    // The PS effects use the speed units of the WLED particle effects that
    // inspired them (DedeHai): 1/64 light per step, 42 steps a second.
    constexpr float referenceVelocity = 42.0f / 64.0f;
    constexpr float referenceGravity = referenceVelocity * 42.0f / 16.0f;

    // A random number from low up to high.
    inline float sample(float low, float high) {
        return low + (high - low) * (random16() / 65536.0f);
    }

    // Scale emit rates and populations from the 16³ reference cube.
    inline int population(int reference, int capacity = maxParticles) {
        return constrain(int(lroundf(reference * volumeScale)), 1, capacity);
    }

    template <typename Step, typename Draw>
    inline void run(uint32_t durationMs, uint8_t blur, Step step, Draw draw,
                    bool (*continueDrawing)() = nullptr) {
        constexpr uint32_t stepUs = 16667;
        const uint32_t start = millis();
        uint32_t lastFrame = micros();
        uint32_t accrued = stepUs;
        uint32_t tick = 0;
        clearAll();
        while (continueDrawing ? continueDrawing() :
               TestDemo::routineTimeRemaining(millis() - start, durationMs)) {
            const uint32_t now = micros();
            accrued += min(uint32_t(now - lastFrame), 3 * stepUs);
            lastFrame = now;
            while (accrued >= stepUs) {
                accrued -= stepUs;
                step(tick++);
            }
            if (blur) fadeAll(255 - blur);
            else clearAll();
            draw();
            showCube();
        }
    }

    // True on seven evenly spaced steps in ten: 42 a second at 60 Hz.
    inline bool effectFrameDue(uint32_t tick) { return ((tick % 10) * 7) % 10 < 7; }

    inline void stepSpray(Pool& pool, Side xSide, Side ySide, bool ground,
                          float bounce, float roughness, bool collisions, float step = dt) {
        for (int i = 0; i < pool.size(); ++i) {
            auto& p = pool[i];
            if (p.active) advance(p, step);
        }
        if (collisions) collide(pool, bounce, xSide == Side::Wrap,
                               [](const Particle&) { return 0.40f; });
        for (int i = 0; i < pool.size(); ++i) {
            auto& particle = pool[i];
            if (!particle.active) continue;
            auto& motion = particle.motion;
            auto& p = motion.position;
            auto& v = motion.velocity;
            if (!resolveSide(p.x, v.x, RNDR_X, xSide, bounce) ||
                !resolveSide(p.y, v.y, RNDR_Y, ySide, bounce) ||
                (!ground && p.z <= -1.0f)) {
                particle.active = false;
            } else if (ground) {
                if (p.z <= 0.0f) particle.flags |= HitFloor;
                bounceFloor(motion, bounce, roughness);
            }
        }
    }


}
