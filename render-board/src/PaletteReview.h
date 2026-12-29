#pragma once

// Current Automated Palette Review (animation deck, off;
// watch only). A full box showing every palette the random pickers may
// choose (non-dark) on each of Linear Flow, Noise Field,
// Distance Field, Distortion Waves and Soap that does not block it (the
// per-shader block lists), 3 s each, palette by palette: 164 steps, about
// 8 minutes. Each step is printed. Holds until Next; after the last step it
// starts over.

#include "AppMemory.h"
#include "CubeCore.h"
#include "TestDemo.h"
#include "TextureEngine.h"
#include "CuratedPalettes.h"
#include <new>
#include <stdio.h>

namespace PaletteReview {
    // The deck holds this card (no timer); Next ends it.
    inline bool keepRunning() { return TestDemo::routineTimeRemaining(0, 0); }

    inline void fillBox(const TextureState *texture, const SoapTextureState *soap) {
        for (int z = 0; z < RNDR_Z; ++z)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int x = 0; x < RNDR_X; ++x)
                    setVoxel(uint8_t(x), uint8_t(y), uint8_t(z),
                             soap ? soap->getColor(uint8_t(x), uint8_t(y), uint8_t(z))
                                  : texture->getColor(uint8_t(x), uint8_t(y), uint8_t(z)));
    }

    inline void animate() {
#if INCLUDE_CURATED_PALETTES
        static const ShaderMode shaders[] = {MODE_LINEAR_FLOW, MODE_NOISE_FIELD, MODE_DISTANCE_FIELD,
                                             MODE_DISTORTION_WAVES, MODE_SOAP};
        static const char *const shaderNames[] = {"Linear Flow", "Noise Field", "Distance Field",
                                                  "Distortion Waves", "Soap"};
        constexpr unsigned shaderCount = sizeof(shaders) / sizeof(shaders[0]);
        constexpr uint32_t holdMs = 3000;
        static_assert(SoapTextureState::ScratchBytes <= SHARED_APP_MEMORY_BYTES,
                      "The Soap field must fit the animation arena");
        alignas(SoapTextureState) static uint8_t soapSpace[sizeof(SoapTextureState)];
        const auto allowed = [](const CuratedPalettes::Entry &entry, ShaderMode shader) {
            return !entry.isDarkPalette && !PaletteUtils::paletteBlockedFor(shader, entry.id);
        };
        unsigned total = 0;
        for (const auto &entry : CuratedPalettes::entries)
            for (unsigned s = 0; s < shaderCount; ++s)
                if (allowed(entry, shaders[s])) ++total;
        while (keepRunning()) {
            unsigned step = 0;
            for (const auto &entry : CuratedPalettes::entries) {
                if (!keepRunning()) break;
                const CRGBPalette16 palette = CuratedPalettes::load(entry);
                for (unsigned s = 0; s < shaderCount && keepRunning(); ++s) {
                    if (!allowed(entry, shaders[s])) continue;
                    ++step;
                    char line[128];
                    snprintf(line, sizeof(line), "Current Automated Palette Review [%03u/%03u] ID %02u %s | %s",
                             step, total, unsigned(entry.id), entry.name, shaderNames[s]);
                    PaletteUtils::logColor("Palette Review", line);
                    SoapTextureState *soap = shaders[s] == MODE_SOAP ?
                        new (soapSpace) SoapTextureState(palette, SharedAppMemory, uint32_t(random(65536)) << 12) :
                        nullptr;
                    TextureState texture(shaders[s], palette);
                    const uint32_t startMs = millis();
                    uint32_t lastMs = startMs;
                    while (keepRunning() && uint32_t(millis() - startMs) < holdMs) {
                        const uint32_t now = millis();
                        const uint32_t deltaMs = min(uint32_t(100), uint32_t(now - lastMs));
                        lastMs = now;
                        if (soap) soap->advance(deltaMs);
                        else texture.advance(deltaMs);
                        fillBox(&texture, soap);
                        showCube();
                    }
                }
            }
        }
#else
        // Builds without the catalog: Rainbow on Linear Flow.
        TextureState texture(MODE_LINEAR_FLOW, RainbowColors_p);
        uint32_t lastMs = millis();
        while (keepRunning()) {
            const uint32_t now = millis();
            texture.advance(min(uint32_t(100), uint32_t(now - lastMs)));
            lastMs = now;
            fillBox(&texture, nullptr);
            showCube();
        }
#endif
    }
}
