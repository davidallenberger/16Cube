#pragma once
#include "ParticleEffectSupport.h"

// Explicit controls and measured scheduling shared by ambient auditions.
namespace AmbientMotion {
    using GeometryEngine::Point3;
    struct Controls {
        float speed = 1, scale = 1, palettePhase = 0, intensity = 1;
        Point3 rotation{0, 0, 0}; // Degrees, using the shared shape rotation.
    };
    inline CRGB color(const CRGBPalette16 &palette, float index, const Controls &c, float fade = 1) {
        return ColorFromPalette(palette, uint8_t(int(index + c.palettePhase) & 255),
                                uint8_t(255 * constrain(c.intensity * fade, 0.0f, 1.0f)));
    }
    // Keep scheduling and measurement outside the reusable motion kernels.
    // Render at <=40 Hz; report actual CPU/show timing rather than claiming an
    // unmeasured target. No frame-dependent fade and no allocations in the loop.
    template <class Step, class Draw>
    void run(const char *name, uint32_t duration, Step step, Draw draw, size_t persistent, size_t scratch,
             bool diagnostics = true) {
        if (diagnostics)
            Serial.printf("%s | persistent=%u scratch=%u bytes | target=40fps | shared arena=%u bytes\n", name,
                          unsigned(persistent), unsigned(scratch), unsigned(SHARED_APP_MEMORY_BYTES));
        const uint32_t start = millis();
        uint32_t last = micros(), report = millis(), frames = 0, cpu = 0, output = 0, worst = 0;
        float time = 0;
        while (TestDemo::routineTimeRemaining(millis() - start, duration)) {
            const uint32_t frame = micros();
            const float dt = min(.1f, (frame - last) * .000001f);
            last = frame;
            time += dt;
            step(time, dt);
            clearAll();
            draw(time);
            const uint32_t rendered = micros();
            showCube();
            const uint32_t shown = micros();
            cpu += rendered - frame;
            output += shown - rendered;
            worst = max(worst, shown - frame);
            ++frames;
            if (diagnostics && millis() - report >= 5000) {
                Serial.printf("%s | %.1ffps cpu/show=%.2f/%.2fms worst=%.2fms\n", name,
                              frames * 1000.0f / (millis() - report), cpu * .001f / frames, output * .001f / frames,
                              worst * .001f);
                report = millis();
                frames = cpu = output = worst = 0;
            }
            const uint32_t elapsed = micros() - frame;
            if (elapsed < 25000) delay((25000 - elapsed) / 1000);
            yield();
        }
    }

}
