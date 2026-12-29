// What the audio cards share: the beat count, loudness, colors, and the state
// kept warm while the deck plays. The cards themselves are grouped by family:
//   AudioDivisions.cpp  Cube Division, Tetra Division, Lattice
//   AudioMusicBox.cpp   Music Box: Linear Flow, Distance Field, Soap
//   AudioCubeLight.cpp  Music Sheet, Static Cartoons, Audio Rain, Rotating
//                       Planes, Vector Arms
//   AudioForms.cpp      Cymatics, Crystal, Tile Planet
//   AudioPhysics.cpp    Bouncing Balls Wave, Air Dancer
//   AudioVoice.cpp      Voice Fountain, Syllable Sparks
// Audio.cpp and AudioShapes.cpp hold the earlier ones.
//
// Shared rules: continuous, obvious mappings (louder = bigger, fuller,
// brighter), motion on the beat grid, never fully dark.
#pragma once
#include "Audio.h"
#include "CubeCore.h"
#include "Easing.h"
#include "TextureEngine.h"
#include <math.h>
#include <string.h>

namespace AudioCards {
    constexpr float TwoPi = 6.283185307f;

    // Whole beats from the shared beat clock (wraps of beatAngle(1)).
    // Beats come from the command board's running beat clock (shared audio
    // state), not counted from the card's start, so 8-beat cycles carry across
    // card switches. The count wraps every 960 beats (divisible by 2, 3, 4, 8,
    // 16 and 24; about 8 minutes at 120 BPM).
    struct BeatCounter {
        static constexpr uint16_t wrap = 960;
        uint32_t beats = 0;
        float fraction = 0.0f;
        bool tick = false, started = false;
        void update(const RemoteInputs::AudioFrame &audio) {
            const float position = audio.beatAngle(wrap) / TwoPi * float(wrap);
            const uint32_t whole = min(uint32_t(wrap - 1), uint32_t(position));
            tick = started && whole != beats;
            beats = whole;
            fraction = fminf(1.0f, fmaxf(0.0f, position - float(whole)));
            started = true;
        }
        float eased() const { return Easing::smoothStep(fraction); }
    };

    // Smoothed volume as 0..1 (volumeSm 100 = full, as other routines).
    inline float volumeLevel(const RemoteInputs::AudioFrame &audio) {
        return fminf(1.0f, float(audio.volumeSm) / 100.0f);
    }

    inline float elapsedSeconds(uint32_t &lastMs) {
        const uint32_t now = millis();
        const float seconds = fminf(0.1f, float(uint32_t(now - lastMs)) / 1000.0f);
        lastMs = now;
        return seconds;
    }

    using Easing::smoothStep;

    inline CRGB scaled(CRGB color, float amount) {
        color.nscale8(uint8_t(255.0f * fminf(1.0f, fmaxf(0.0f, amount))));
        return color;
    }

    // Color fade from `from` to `to`, `t` 0..1 already eased by the caller
    // (usually smoothStep over part of a beat). FastLED's blend does the mix.
    inline CRGB crossfade(CRGB from, CRGB to, float t) {
        return blend(from, to, uint8_t(255.0f * fminf(1.0f, fmaxf(0.0f, t))));
    }

    inline void plot(int x, int y, int z, CRGB color) {
        if (x < 0 || y < 0 || z < 0 || x >= RNDR_X || y >= RNDR_Y || z >= RNDR_Z) return;
        setVoxel(uint8_t(x), uint8_t(y), uint8_t(z), color);
    }

    // Threshold at which the strongest `share` of `count` values begins
    // (from a histogram), so a visible share is exact for any field.
    inline uint8_t shareThreshold(const uint8_t *values, unsigned count, float share) {
        uint16_t histogram[256] = {};
        for (unsigned i = 0; i < count; ++i) ++histogram[values[i]];
        const unsigned wanted = unsigned(share * float(count));
        unsigned counted = 0;
        int cut = 255;
        while (cut > 0 && counted + histogram[cut] < wanted) counted += histogram[cut--];
        return uint8_t(cut);
    }

    // Palette color at full value. Some palettes have black stretches; as
    // indexes drift with the beat they would leave a routine dark (replay),
    // so a black entry becomes the rainbow color at that index.
    inline CRGB paletteColor(const CRGBPalette16 &palette, uint8_t index) {
        CRGB color = ColorFromPalette(palette, index, 255, LINEARBLEND);
        const uint8_t peak = max(color.r, max(color.g, color.b));
        if (peak < 40) return CRGB(CHSV(index, 255, 255));
        return PaletteUtils::fullValue(color);
    }

    constexpr unsigned Voxels = unsigned(RNDR_X) * RNDR_Y * RNDR_Z;

    // Name of the palette the picker just chose, for every debug line
    // (owner rule: a bad palette must be identifiable).
    struct PaletteName {
        char text[40] = "";
        void note() { snprintf(text, sizeof(text), "%s", PaletteUtils::getPaletteNameBuffer()); }
    };

    // From Cube Light by Peter Organisciak (credit and license:
    // CubeLightLook.h): its audio inputs (simulator/web/audio.js
    // and the firmware BeatDetector), computed here from our spectrum so its
    // routines react like the originals. Each band is measured against its own
    // moving floor and slowly falling peak, so it reads "how busy is this band
    // compared with its recent normal" (not the true spectral balance). The
    // beat is Cube Light's bass-onset envelope: normalized bass 30% above its
    // recent average and rising fires it; it fades in 0.25 s. Per render frame.
    struct CubeLightAudio {
        float floorLevel[3] = {1e9f, 1e9f, 1e9f}, peak[3] = {1, 1, 1}, out[3] = {};
        float history[90] = {};
        int length = 0, head = 0;
        uint32_t lastBeatMs = 0;
        float beat = 0.0f;
        void update(const RemoteInputs::AudioFrame &audio, uint32_t nowMs, float dt) {
            const uint8_t *f = audio.fftResult;
            const float magnitude[3] = {(f[0] + f[1]) / 2.0f, (f[6] + f[7] + f[8]) / 3.0f,
                                        (f[12] + f[13] + f[14] + f[15]) / 4.0f};
            const float gate = audio.volumeSm > 0 ? 1.0f : 0.0f;
            float bassTarget = 0.0f;
            for (int b = 0; b < 3; ++b) {
                const float m = magnitude[b];
                floorLevel[b] = m < floorLevel[b] ? m : floorLevel[b] * 1.002f + 0.05f;
                peak[b] = fmaxf(m, fmaxf(peak[b] * 0.9995f, floorLevel[b] + 1.0f));
                const float target =
                    fminf(1.0f, fmaxf(0.0f, (m - floorLevel[b]) / (peak[b] - floorLevel[b] + 1e-3f))) * gate;
                if (b == 0) bassTarget = target;
                out[b] += (target - out[b]) * (target > out[b] ? 0.55f : 0.10f);
            }
            // Beat detector (cube_audio.cpp constants).
            const float previous = length > 0 ? history[(head + 89) % 90] : 0.0f;
            history[head] = bassTarget;
            head = (head + 1) % 90;
            if (length < 90) ++length;
            const int window = length - 5;
            beat = fmaxf(0.0f, beat - dt / 0.25f);
            if (window >= 10) {
                const int start = length < 90 ? 0 : head;
                float sum = 0.0f;
                for (int i = 0; i < window; ++i) sum += history[(start + i) % 90];
                const float average = sum / window;
                if (bassTarget > average * 1.3f && bassTarget - previous > 0.04f && bassTarget > 0.10f &&
                    uint32_t(nowMs - lastBeatMs) > 180) {
                    lastBeatMs = nowMs;
                    beat = 1.0f;
                }
            }
        }
    };

    // Song-range loudness: volumeSm against the song's own recent quiet and
    // loud levels (each relaxing toward the current level over ~20 s), so quiet
    // passages read small and loud ones big whatever the song's overall level.
    // Shared, so a card opens matched.
    struct SongRange {
        float low = 0.0f, high = 0.0f;
        bool started = false;
        void update(float volume, float dt) {
            if (!started) {
                low = high = volume;
                started = true;
            }
            low = volume < low ? low + (volume - low) * fminf(1.0f, dt * 2.0f) : low + (volume - low) * dt / 20.0f;
            high =
                volume > high ? high + (volume - high) * fminf(1.0f, dt * 2.0f) : high + (volume - high) * dt / 20.0f;
        }
        // 0 at the recent quiet level, 1 at the recent loud level; a range
        // of at least 20 keeps a steady song from swinging on small changes.
        float level(float volume) const {
            if (!started) return 0.0f;
            const float span = fmaxf(20.0f, high - low);
            const float floorLevel = fminf(low, high - span);
            return fminf(1.0f, fmaxf(0.0f, (volume - floorLevel) / span));
        }
    };

    // Loudness as a 0..1 share: full at volumeSm 110 (Beat Builder replay: edge
    // contact on 1-3% of pulses; at 100 it was 5-30%).
    inline float pulseLevel(const RemoteInputs::AudioFrame &audio) {
        return fminf(1.0f, float(audio.volumeSm) / 110.0f);
    }

    // Shared audio state for the whole audio deck, updated every frame by
    // TestDemo::audioRoutineRunning (through Audio::keepAudioState) whichever
    // card is showing, so a card opens already matched to the song. Never stale:
    // it starts over after a gap of more than 1 s in updates (audio mode left),
    // on a change of audio source, and during silence longer than 3 s (the gap
    // between songs).
    extern CubeLightAudio sharedCubeLight;
    extern SongRange sharedSongRange;
}
