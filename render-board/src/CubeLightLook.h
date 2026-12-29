// Cube Light routines
//
// Static Cartoons, Audio Rain, Rotating Planes and Music Sheet Lurch Smooth
// Calm come from Cube Light, the 10x10x10 LED cube by Peter Organisciak, and
// use its code: https://github.com/organisciak/cube-light
//
//   Copyright (c) 2026 Peter Organisciak
//   MIT License; the full text is in docs/licenses/CUBE-LIGHT-MIT.txt
//
// Cube Light runs on a 10^3 cube at ~60 fps; the ports keep its look on our
// canvas: lengths and speeds scale with the cube's size (16/10), counts with
// its floor area (rain, one drop per column) or volume (static), and per-frame
// fades become per-second fades. Its beat is a bass-onset envelope (1 on a
// beat, falling to 0 over 0.25 s); ours comes from the shared beat clock.
//
// The cards are in AudioCubeLight.cpp. What they share, and the Rotating
// Planes look that Lattice also shows, is here.
#pragma once
#include "AudioCards.h"

namespace AudioCards {
    // Brighter-channel merge, as Cube Light's maxAt.
    inline void maxVoxel(int x, int y, int z, CRGB c) {
        if (x < 0 || x >= RNDR_X || y < 0 || y >= RNDR_Y || z < 0 || z >= RNDR_Z) return;
        CRGB o = getVoxel(uint8_t(x), uint8_t(y), uint8_t(z));
        o.r = max(o.r, c.r);
        o.g = max(o.g, c.g);
        o.b = max(o.b, c.b);
        setVoxel(uint8_t(x), uint8_t(y), uint8_t(z), o);
    }

    constexpr float clScale = RNDR_Z / 10.0f; // Lights per Cube Light light, vertically.

    // Rotating Planes' look, stepped once a frame: shared by the card and
    // the Lattice guest (which keeps one, so its planes carry on).
    struct RotatingPlanesLook {
        static constexpr int planes = 4;
        static constexpr float speed = 0.05f, sweepSpeed = 0.12f, baseThickness = 0.4f, audioGain = 1.5f;
        static constexpr float levelSpeedGain = 2.4f, beatSpeedGain = 5.9f, levelSweepGain = 2.5f, beatSweepGain = 6.0f;
        CRGB colors[planes];
        float rotPhase = 0.0f, sweepPhase = 0.0f;
        float thickness = 0.0f, rotRate = 0.0f, sweepRate = 0.0f, beat = 0.0f;
        RotatingPlanesLook() {
            for (int i = 0; i < planes; ++i)
                colors[i] = ColorFromPalette(RainbowColors_p, uint8_t(255.0f * (i + 0.5f) / planes), 255, LINEARBLEND);
        }
        void step(const RemoteInputs::AudioFrame &audio, float dt) {
            const float level = pulseLevel(audio);
            beat = sharedCubeLight.beat;
            thickness = fmaxf(0.1f, baseThickness) * clScale * (1.0f + level * audioGain);
            rotRate = speed * (1.0f + level * levelSpeedGain) + speed * beat * beatSpeedGain; // Rev/s.
            sweepRate = sweepSpeed * (1.0f + level * levelSweepGain) + sweepSpeed * beat * beatSweepGain;
            rotPhase += rotRate * TwoPi * dt;
            sweepPhase += sweepRate * 3.14159265f * 0.7f * dt;
        }
        void draw() const {
            for (int pi = 0; pi < planes; ++pi) {
                const float phase = rotPhase + pi * 3.14159265f / planes;
                const float nx = cosf(phase), ny = sinf(phase), nz = sinf(phase * 0.6f + pi * 0.3f);
                const float length = sqrtf(nx * nx + ny * ny + nz * nz);
                const float ux = nx / length, uy = ny / length, uz = nz / length;
                const float offset = sinf(sweepPhase + pi * 3.14159265f / planes) * 3.5f * clScale;
                for (int z = 0; z < RNDR_Z; ++z)
                    for (int y = 0; y < RNDR_Y; ++y)
                        for (int x = 0; x < RNDR_X; ++x) {
                            const float d =
                                fabsf(ux * (x - RNDR_CX) + uy * (y - RNDR_CY) + uz * (z - RNDR_CZ) - offset);
                            if (d > thickness) continue;
                            maxVoxel(x, y, z, scaled(colors[pi], 1.0f - d / thickness));
                        }
            }
        }
    };
}
