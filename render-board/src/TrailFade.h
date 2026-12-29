#pragma once
#include "CubeCore.h"
#include <math.h>

// A trail that fades by the clock, so its length does not depend on the frame
// rate. Give it a fadeAll() amount and the frame time it was tuned at; frames
// of any length then fade as much per second as that pair did.
struct TrailFade {
    TrailFade(uint8_t amount, float frameMs)
        : tunedMs(frameMs), smallest(min(int(amount), 16)), perMs(-logf(1.0f - amount / 256.0f) / frameMs) {}

    void fade(uint32_t deltaMs) {
        owed += perMs * deltaMs;
        // fadeAll() takes whole steps and rounds down, so many tiny fades would
        // shorten a trail. Save them up; what is left carries over.
        const int step = min(255, int(256.0f * (1.0f - expf(-owed))));
        if (step < smallest) return;
        fadeAll(uint8_t(step));
        owed = max(0.0f, owed + logf(1.0f - step / 256.0f));
    }

    // For points that add their color to the trail: the part of the color to
    // add in a frame this long. More frames then do not add up to more light.
    uint8_t share(uint32_t deltaMs) const {
        return uint8_t(min(255.0f, 255.0f * deltaMs / tunedMs));
    }

private:
    const float tunedMs;
    const int smallest;
    const float perMs;
    float owed = 0.0f;
};

// For cards that move one whole light at a time and have nothing to draw in
// between: waits for what is left of the step, so drawing time does not slow it.
struct StepPacer {
    void wait(uint32_t stepMs) {
        const uint32_t spent = millis() - last;
        if (spent < stepMs)
            delay(stepMs - spent);
        else
            yield();
        // Catch up after a slightly late step, not after a long stop.
        last = spent < 2 * stepMs ? last + stepMs : millis();
    }

private:
    uint32_t last = millis();
};
