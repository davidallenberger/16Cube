#pragma once

// Box Scatter Review (owner, 2026-12-17; animation deck, plays right after
// Box). Every palette Box: Scatter may pick (all 49, dark-listed ones
// included, since Box allows dark) on the Scatter shader, full box, 4 s
// each, brightest first by average value (the mean of each color's highest
// channel over the palette ramp, WLED gamma included). Watch until it gets
// "too dark" and note the time: the cut-off becomes Scatter's pool. A dim
// white blink opens palettes 11, 21, 31 and 41 to help counting. One pass,
// 196 s, whatever the deck's card length. Each step is printed (desktop).
// The order and times are in docs/SCATTER_REVIEW.md.

#include "CubeCore.h"
#include "TestDemo.h"
#include "TextureEngine.h"
#include "WledPalettes.h"
#include <stdio.h>

namespace ScatterReview {
    // Palette IDs, brightest average first (computed from WledPalettes.cpp).
    constexpr uint8_t order[] = {27, 43, 18, 49, 61, 11, 69, 47, 71, 40, 28, 42, 6, 59, 19, 56, 54,
                                 9, 41, 10, 8, 34, 55, 30, 25, 13, 63, 58, 38, 62, 44, 45, 51, 50,
                                 17, 68, 57, 64, 66, 12, 67, 52, 31, 29, 39, 32, 16, 48, 46};
    constexpr unsigned count = sizeof(order) / sizeof(order[0]);
    constexpr uint32_t holdMs = 4000, blinkMs = 400;
    constexpr uint32_t totalMs = count * holdMs;

    inline void animate() {
#if INCLUDE_WLED_PALETTES
        static_assert(count == WledPalettes::count, "Every Scatter palette appears once");
        const uint32_t started = millis();
        const auto running = [started] {
            return TestDemo::routineTimeRemaining(uint32_t(millis() - started), totalMs);
        };
        for (unsigned step = 0; step < count && running(); ++step) {
            const WledPalettes::Entry *entry = nullptr;
            for (const auto &candidate : WledPalettes::entries)
                if (candidate.id == order[step]) entry = &candidate;
            if (!entry) continue;
            char line[128];
            snprintf(line, sizeof(line), "Box Scatter Review [%02u/%02u] %u:%02u ID %02u %s%s",
                     step + 1, count, unsigned(step * holdMs / 60000), unsigned(step * holdMs / 1000 % 60),
                     unsigned(entry->id), entry->name, entry->isDarkPalette ? " (dark-listed)" : "");
            PaletteUtils::logColor("Scatter Review", line);
#if CUBINA_WEB_REMOTE
            snprintf(line, sizeof(line), "%s (%u of %u)", entry->name, step + 1, count);
            WebRemote::publishMaterial("Scatter", line);
#endif
            TextureState texture(MODE_SCATTER, WledPalettes::load(*entry));
            const uint32_t stepStart = millis();
            uint32_t last = stepStart;
            while (running() && uint32_t(millis() - stepStart) < holdMs) {
                const uint32_t now = millis();
                texture.advance(min(uint32_t(100), uint32_t(now - last)));
                last = now;
                const bool blink = step % 10 == 0 && step > 0 && uint32_t(now - stepStart) < blinkMs;
                for (int z = 0; z < RNDR_Z; ++z)
                    for (int y = 0; y < RNDR_Y; ++y)
                        for (int x = 0; x < RNDR_X; ++x)
                            setVoxel(uint8_t(x), uint8_t(y), uint8_t(z),
                                     blink ? CRGB(64, 64, 64) : texture.getColor(uint8_t(x), uint8_t(y), uint8_t(z)));
                showCube();
            }
        }
#else
        // Builds without the catalog have nothing to review.
#endif
    }
}
