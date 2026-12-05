// Audio trial routines (2026-11-29). Seven new cards from the backlog
// (docs/ideas/BACKLOG.md), written fresh from the ideas; render board only,
// no protocol change. Each one is judged on the cube and kept or removed.
// Shared rules: continuous, obvious mappings (louder = bigger, fuller,
// brighter), motion on the beat grid, never fully dark.
#include "Audio.h"
#include "AppMemory.h"
#include "GeometryEngine.h"
#include "PhraseSteps.h"
#include "TestDemo.h"
#include "TextureEngine.h"
#if INCLUDE_WLED_PALETTES
#include "WledPalettes.h"
#endif
#include <math.h>
#include <string.h>
#include <new>

namespace {
    constexpr float TwoPi = 6.283185307f;

    // Whole beats from the shared beat clock (wraps of beatAngle(1)).
    // Beats come from the command board's running beat clock (shared audio
    // state, owner 2026-11-30), not counted from the card's start, so 8-beat
    // cycles carry across card switches. The count wraps every 960 beats
    // (divisible by 2, 3, 4, 8, 16 and 24; about 8 minutes at 120 BPM).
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
        float eased() const { return fraction * fraction * (3.0f - 2.0f * fraction); }
    };

    // Smoothed volume as 0..1 (volumeSm 100 = full, as other routines).
    float volumeLevel(const RemoteInputs::AudioFrame &audio) {
        return fminf(1.0f, float(audio.volumeSm) / 100.0f);
    }

    float elapsedSeconds(uint32_t &lastMs) {
        const uint32_t now = millis();
        const float seconds = fminf(0.1f, float(uint32_t(now - lastMs)) / 1000.0f);
        lastMs = now;
        return seconds;
    }

    float smoothStep(float t) {
        t = fminf(1.0f, fmaxf(0.0f, t));
        return t * t * (3.0f - 2.0f * t);
    }

    CRGB scaled(CRGB color, float amount) {
        color.nscale8(uint8_t(255.0f * fminf(1.0f, fmaxf(0.0f, amount))));
        return color;
    }

    // Color fade from `from` to `to`, `t` 0..1 already eased by the caller
    // (usually smoothStep over part of a beat). FastLED's blend does the mix.
    CRGB crossfade(CRGB from, CRGB to, float t) {
        return blend(from, to, uint8_t(255.0f * fminf(1.0f, fmaxf(0.0f, t))));
    }

    void plot(int x, int y, int z, CRGB color) {
        if (x < 0 || y < 0 || z < 0 || x >= RNDR_X || y >= RNDR_Y || z >= RNDR_Z) return;
        setVoxel(uint8_t(x), uint8_t(y), uint8_t(z), color);
    }

    // Threshold at which the strongest `share` of `count` values begins
    // (from a histogram), so a visible share is exact for any field.
    uint8_t shareThreshold(const uint8_t *values, unsigned count, float share) {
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
    CRGB paletteColor(const CRGBPalette16 &palette, uint8_t index) {
        CRGB color = ColorFromPalette(palette, index, 255, LINEARBLEND);
        const uint8_t peak = max(color.r, max(color.g, color.b));
        if (peak < 40) return CRGB(CHSV(index, 255, 255));
        return PaletteUtils::fullValue(color);
    }

    constexpr unsigned Voxels = unsigned(RNDR_X) * RNDR_Y * RNDR_Z;

    // Name of the palette the picker just chose, for every debug line
    // (owner rule, 2026-12-01: a bad palette must be identifiable).
    struct PaletteName {
        char text[40] = "";
        void note() { snprintf(text, sizeof(text), "%s", PaletteUtils::getPaletteNameBuffer()); }
    };

    // Cube Light's browser audio inputs (simulator/web/audio.js and the
    // firmware BeatDetector, MIT), computed here from our spectrum so a port
    // reacts like the original. Each band is measured against its own moving
    // floor and slowly falling peak, so it reads "how busy is this band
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
                const float target = fminf(1.0f, fmaxf(0.0f, (m - floorLevel[b]) / (peak[b] - floorLevel[b] + 1e-3f))) * gate;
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

    // Shared audio state (owner, 2026-11-30): one Cube Light helper for the
    // whole audio deck, updated every frame by TestDemo::audioRoutineRunning
    // whichever card is showing, so Music Sheet opens already
    // matched to the song. Never stale: it starts over after a gap of more
    // than 1 s in updates (audio mode left), on a change of audio source,
    // and during silence longer than 3 s (the gap between songs).
    CubeLightAudio sharedCubeLight;
    // Song-range loudness (owner, 2026-12-01): volumeSm against the song's
    // own recent quiet and loud levels (each relaxing toward the current
    // level over ~20 s), so quiet passages read small and loud ones big
    // whatever the song's overall level. Shared, so a card opens matched.
    struct SongRange {
        float low = 0.0f, high = 0.0f;
        bool started = false;
        void update(float volume, float dt) {
            if (!started) { low = high = volume; started = true; }
            low = volume < low ? low + (volume - low) * fminf(1.0f, dt * 2.0f) : low + (volume - low) * dt / 20.0f;
            high = volume > high ? high + (volume - high) * fminf(1.0f, dt * 2.0f) : high + (volume - high) * dt / 20.0f;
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
    SongRange sharedSongRange;
    uint32_t sharedLastMs = 0, sharedLoudMs = 0;
    bool sharedStarted = false;
    CubinaWire::Mode sharedSource = CubinaWire::Mode::Animation;
}

// 1. Music Surface (sheet, Pond, Grain Crest looks) was removed after
// audition (2026-11-30); the code is in git.

void Audio::keepAudioState() {
    const uint32_t now = millis();
    if (sharedStarted && uint32_t(now - sharedLastMs) < 5) return; // Once per frame.
    const auto audio = RemoteInputs::audio();
    const CubinaWire::Mode source = RemoteInputs::control().mode;
    if (audio.volumeSm > 0) sharedLoudMs = now;
    const bool stale = !sharedStarted || uint32_t(now - sharedLastMs) > 1000 || source != sharedSource ||
                       uint32_t(now - sharedLoudMs) > 3000;
    if (stale) {
        sharedCubeLight = CubeLightAudio{};
        sharedSongRange = SongRange{};
        sharedLastMs = now;
        sharedLoudMs = now;
    }
    const float dt = fminf(0.1f, float(uint32_t(now - sharedLastMs)) / 1000.0f);
    sharedCubeLight.update(audio, now, dt);
    if (audio.volumeSm > 2) sharedSongRange.update(float(audio.volumeSm), dt);
    sharedLastMs = now;
    sharedSource = source;
    sharedStarted = true;
    debugIfQuiet(); // Every card shows the current BPM.
}

// 1b. Music Sheet card (2026-11-30, Audio::wavyBase): a port of Cube Light's "Wavy base" preset of
// its wavy-sheet pattern (MIT, organisciak/cube-light, pat_wavy_sheet.cpp at
// d813f07; preset in simulator/web/presets.json), the settings the owner sees
// at cube.porg.dev/#wavy-sheet. Two crossing waves flow all the time;
// loudness raises them a little, each bass kick kicks the height and pops a
// dome in the center, bass sends a ripple out from the center, mids lift the
// cross wave, treble adds a fine shimmer; the field slowly spins, faster when
// loud. Thickness is fixed at 1.4 as in the browser (the preset's thickness
// ping-pong is honored only by Cube Light's cube firmware). Sizes are
// scaled from Cube Light's 10^3 to this cube. Colors are Sine Wave's choice
// (a random shader with a full-pool palette, solid 1 in 8) at the normal 1x
// texture speed, not Sine Wave's 4x (owner, 2026-11-30,
// after a one-hue audition); brightness falls off with distance from the
// surface, as in Cube Light.
// Inputs are Cube Light's (CubeLightAudio): per-band busy-ness and its
// bass-onset beat, computed from our spectrum (2026-11-30 side-by-side).
// Cube Light notice: Copyright (c) 2026 Peter Organisciak. MIT License (permission to use,
// copy, modify and distribute with this notice; provided "as is").
void Audio::wavyBase() {
    const TexturePlan plan = random(8) == 0
        ? TexturePlan{MODE_SOLID, PaletteUtils::getSmartPalette(MODE_SOLID, true)}
        : PaletteUtils::getRandomNonSolidTexturePlan(true);
    PaletteUtils::logTexture("Music Sheet", plan);
    PaletteName paletteName;
    paletteName.note();
    TextureState texture(plan.sMode, plan.palette, 1.0f);

    // Cube Light "Wavy base" values, sizes scaled by the cube's width over 10.
    const float scale = float(RNDR_X) / 10.0f;
    const float baseZ = 4.0f / 9.0f * float(RNDR_Z - 1);
    const float amp = 0.7f * scale, speed = 0.6f, wavelength = 8.0f * scale, thickness = 1.4f * scale;
    const float levelGain = 0.5f, bassGain = 0.5f, midGain = 0.5f, trebleGain = 0.6f, beatGain = 1.5f;
    const float rotateSpeed = 0.01f, rotateLevelGain = 1.5f, rotateBeatGain = 2.0f;
    const float k = TwoPi / wavelength;

    uint32_t lastMs = millis();
    float t = 0.0f, rotation = 0.0f;
    const CubeLightAudio &inputs = sharedCubeLight; // Kept warm across cards.
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const uint32_t before = lastMs;
        const float dt = elapsedSeconds(lastMs);
        texture.advance(uint32_t(lastMs - before));
        t += dt;
        const float beat = inputs.beat;
        const float level = volumeLevel(audio);
        const float bass = inputs.out[0], mid = inputs.out[1], treble = inputs.out[2];

        const float wt = t * speed * TwoPi;
        const float lever = fmaxf(0.0f, controls().musicSheetSensitivity);
        const float audioAmp = amp * (1.0f + lever * (level * levelGain + beat * beatGain));
        rotation += (rotateSpeed * (1.0f + level * rotateLevelGain) + rotateSpeed * beat * rotateBeatGain) * TwoPi * dt;
        const float cr = cosf(rotation), sr = sinf(rotation);

        clearAll();
        for (int x = 0; x < RNDR_X; ++x)
            for (int y = 0; y < RNDR_Y; ++y) {
                const float a0 = x - (RNDR_X - 1) * 0.5f, b0 = y - (RNDR_Y - 1) * 0.5f;
                const float da = a0 * cr - b0 * sr, db = a0 * sr + b0 * cr;
                const float r = sqrtf(da * da + db * db);
                const float surface = baseZ + audioAmp *
                    (sinf(k * da + wt) * 0.55f +
                     sinf(k * db - wt * 0.8f) * (0.55f + lever * midGain * mid) +
                     lever * bass * bassGain * cosf(k * r * 0.7f - wt * 1.5f) +
                     lever * beat * beatGain * (4.0f / 3.0f) * expf(-r * 0.3f / scale)) +
                    // Treble shimmer at Cube Light's height in lights (0.7, unscaled),
                    // outside the beat kick and the lever: scaled up, this 3.2-light
                    // ripple read as a jagged sawtooth on hits (replay 2026-11-30;
                    // on Cube Light's 10^3 it is a 2-light checkerboard ~0.2 tall).
                    0.7f * trebleGain * treble * sinf(k * 4.0f * (da + db) + wt * 5.0f);
                const int low = max(0, int(floorf(surface - thickness)));
                const int high = min(RNDR_Z - 1, int(ceilf(surface + thickness)));
                for (int z = low; z <= high; ++z) {
                    const float d = fabsf(z - surface);
                    if (d > thickness) continue;
                    plot(x, y, z, scaled(texture.getColor(x, y, z), 1.0f - d / thickness));
                }
            }
        char detail[160];
        snprintf(detail, sizeof(detail), "Music Sheet palette=%s amp=%.2f beat=%.2f thick=%.2f bass=%.2f mid=%.2f treble=%.2f",
                 paletteName.text, double(audioAmp), double(beat), double(thickness), double(bass), double(mid), double(treble));
        debug(audio, detail);
        showCube();
    }
}

// 3. Beat-pulse wireframes (owner, 2026-11-30). Cube Division uses this
// motion (BeatPulse): on each beat the wireframe
// starts small and expands within ~0.2 beat to a size set by loudness, then
// shrinks back and fades, gone by 3/4 of the beat, so no old wireframes
// linger. A half-bright center light keeps the cube from going dark between
// pulses. Lines are crisp: boxes use GeometryEngine::rasterFastBox in
// wireframe mode.
namespace {
    // Crisp box with whole-light corners, GeometryEngine's rasterFastBox
    // (as Freqwave uses), clamped to the canvas, colored by a shader at each
    // light. `mode`: RENDER_WIREFRAME (edges) or RENDER_SOLID (filled).
    // `fullValue`: lift each palette color to full value (its brightest
    // channel at 255), as Static Cartoons once did (owner, 2026-12-02).
    // Full value: PaletteUtils::fullValue (TextureEngine.h), the one copy.
    void shadedBox(int x0, int y0, int z0, int x1, int y1, int z1, RenderMode mode, const TextureState &texture,
                   float light, bool fullValue = false) {
        x0 = constrain(x0, 0, RNDR_X - 1); x1 = constrain(x1, 0, RNDR_X - 1);
        y0 = constrain(y0, 0, RNDR_Y - 1); y1 = constrain(y1, 0, RNDR_Y - 1);
        z0 = constrain(z0, 0, RNDR_Z - 1); z1 = constrain(z1, 0, RNDR_Z - 1);
        GeometryEngine::rasterFastBox(uint8_t(x0), uint8_t(y0), uint8_t(z0), uint8_t(x1), uint8_t(y1), uint8_t(z1),
                                      mode, [&](uint8_t x, uint8_t y, uint8_t z) {
            const CRGB color = texture.getColor(x, y, z);
            setVoxel(x, y, z, scaled(fullValue ? PaletteUtils::fullValue(color) : color, light));
        });
    }

    void drawCenterSeed(CRGB color) {
        GeometryEngine::rasterFastBox(RNDR_CX - 0.5f, RNDR_CY - 0.5f, RNDR_CZ - 0.5f, RNDR_CX + 0.5f, RNDR_CY + 0.5f,
                                      RNDR_CZ + 0.5f, RENDER_SOLID, [&](uint8_t x, uint8_t y, uint8_t z) {
            setVoxel(x, y, z, scaled(color, 0.5f));
        });
    }

    // One pulse per beat. `size` is a share of the largest size (0..1).
    struct BeatPulse {
        static constexpr float expandEnd = 0.2f; // Beat fraction at the peak.
        static constexpr float fadeEnd = 0.75f;  // Beat fraction when it is gone.
        static constexpr float recedeTo = 0.4f;  // Size at fadeEnd, share of the peak.
        float peak = 0.5f, size = 0.0f, light = 0.0f;
        // `target`: the share loudness asks for now. The kick lands at the
        // beat and loudness rises just after it, so the peak follows the
        // loudest moment of the expansion.
        void update(const BeatCounter &clock, float target, float start) {
            const float f = clock.fraction;
            if (clock.tick) peak = target;
            else if (f < expandEnd) peak = fmaxf(peak, target);
            size = light = 0.0f;
            if (f < expandEnd) {
                const float e = f / expandEnd;
                size = start + (peak - start) * (1.0f - (1.0f - e) * (1.0f - e)); // Fast out, eases in.
                light = 1.0f;
            } else if (f < fadeEnd) {
                const float eased = smoothStep((f - expandEnd) / (fadeEnd - expandEnd));
                size = peak * (1.0f - (1.0f - recedeTo) * eased);
                light = 1.0f - eased;
            }
        }
    };

    // Loudness as a 0..1 share: full at volumeSm 110 (Beat Builder replay,
    // 2026-11-30: edge contact on 1-3% of pulses; at 100 it was 5-30%).
    float pulseLevel(const RemoteInputs::AudioFrame &audio) {
        return fminf(1.0f, float(audio.volumeSm) / 110.0f);
    }
}

// 3a. Beat Builder (one centered box pulsing per beat) was removed after
// audition (2026-11-30); its pulse lives on in Cube Division. In git.

// 3b. Cube Division Beat (owner, 2026-11-30; after Apotheneum's 1 -> 9 -> many
// circles).
// Why it works (owner: "clever expansion and recession on the beat based on
// volume"; reuse BeatPulse for other beat cards): the beat decides WHEN, the
// volume decides HOW FAR. Each beat restarts the pulse small; for the first
// fifth of the beat the box grows fast and eases into a peak that keeps
// rising with the loudest moment (the kick lands at the beat, the loudness
// swells just after it), so loud hits open wide and soft ones stay small.
// It then recedes to 40% of that peak while fading out, gone by 3/4 of the
// beat. The rest before the next beat leaves nothing stale on the cube, so
// every beat reads as one clean breath sized by the music.
// The cube is cut into equal cubic cells and every cell pulses
// one shape on each beat (BeatPulse). Each cut is held for 8 beats: 1 cell,
// 8 (2x2x2), 27 (3x3x3), then 1 again (a 24-beat cycle). The change is a
// pickup: in the second half of the 8th beat the shapes split out of their
// parent cell (or gather into the center before the single one), so the new
// cut lands on beat 1. Loudness sets how much of its cell a shape reaches
// at its peak (30-100%); a dark light always separates neighbors. Dropped
// stages: 2x2x4 "16" (flat slabs) and 4x4x4 "64". The cycle counts beats
// from the card's start (there is no bar detection).
// Colors (owner, 2026-11-30): the static Spatial Gradient shader (it does
// not move), from the TextureEngine helper getSmartPalette (any palette, or
// 1 in 8 a single vibrant color), chosen again only when the number of
// shapes changes. No white flash. Crisp wireframe boxes (rasterFastBox).
// Auditioned and removed 2026-11-30: the single-color card with the white
// flash, and filled-box and filled-sphere versions (in git).
void Audio::cubeDivision() { cubeDivision(false); }

// Alternate (owner, 2026-12-02): `fullValue` lifts the palette colors to
// full value ("Cube Division Beat Full Value" card).
// Elastic (owner, 2026-12-04; the try set's Cube Division Beat Elastic
// replaced the shared-beat-count version, which is in git): the stages run
// on PhraseSteps from the first stage when the card starts, 4-12 beats
// each (repeat pulses are the spare beats; the pickup always takes the
// last beat), so each split lands on beat 1 of the phrase without
// skipping, and a drop restarts at the single shape.
void Audio::cubeDivision(bool fullValue) {
    const char *const name = fullValue ? "Cube Division Beat Full Value" : "Cube Division Beat";
    PhraseSteps steps;
    bool stepsStarted = false;
    const PhraseSteps::Limits limits; // 8 nominal, 4-12.
    TextureState texture(MODE_SPATIAL_GRADIENT, RainbowColors_p); // Never advanced: static.
    int chosenFor = -1; // Cube count the gradient colors were chosen for.
    PaletteName paletteName;
    BeatCounter clock;
    BeatPulse pulse;
    const float dims[3] = {float(RNDR_X), float(RNDR_Y), float(RNDR_Z)};
    const float middle[3] = {RNDR_CX, RNDR_CY, RNDR_CZ};
    constexpr float pickupStart = 0.5f; // Fraction of beat 8 where the split begins.
    constexpr float startSize = 0.15f;  // Each pulse begins at this share of its cell.
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        clock.update(audio);
        pulse.update(clock, 0.3f + 0.7f * pulseLevel(audio), startSize);
        const float f = clock.fraction;
        if (!stepsStarted) steps.start(audio.beatInPhrase(), limits, audio.sectionCount);
        else steps.update(clock.tick, audio.beatInPhrase(), limits, audio.sectionCount);
        stepsStarted = true;
        const int step = steps.beat();
        const int stage = int(steps.cycleStep() % 3); // A drop restarts at the single shape.
        const bool lastBeat = steps.lastBeat();
        const int next = (stage + 1) % 3;
        const bool pickup = lastBeat && f >= pickupStart;
        // During the pickup the shapes move from this cut to the next one,
        // still lit and shrinking from the pulse's receded size to where
        // the next pulse begins.
        const float travel = pickup ? smoothStep((f - pickupStart) / (1.0f - pickupStart)) : 0.0f;
        float size = pulse.size, light = pulse.light;
        if (pickup) {
            const float receded = pulse.peak * BeatPulse::recedeTo;
            size = receded + (startSize - receded) * travel;
            light = 0.6f;
        }
        // Gathering into the single shape: the current shapes move to the
        // center. Otherwise the next cut's shapes move out of their parent.
        const bool gathering = pickup && next == 0;
        const int cells = gathering ? stage + 1 : (pickup ? next + 1 : stage + 1);
        const int parentCells = stage + 1;
        if (cells != chosenFor) {
            texture.palette = PaletteUtils::getSmartPalette(MODE_SPATIAL_GRADIENT, random(8) != 0);
            paletteName.note();
            PaletteUtils::logTexture(name, MODE_SPATIAL_GRADIENT, PaletteUtils::lastPaletteDescription(),
                                     unsigned(cells * cells * cells));
            chosenFor = cells;
        }
        clearAll();
        if (light > 0.0f)
            for (int i = 0; i < cells; ++i)
                for (int j = 0; j < cells; ++j)
                    for (int k = 0; k < cells; ++k) {
                        const int index[3] = {i, j, k};
                        int lo[3], hi[3];
                        for (int a = 0; a < 3; ++a) {
                            const float cell = dims[a] / cells;
                            const float home = (index[a] + 0.5f) * cell - 0.5f;
                            // A dark light between neighbors keeps the shapes separate.
                            const float half = fmaxf(0.5f, (0.5f * cell - (cells > 1 ? 1.0f : 0.5f)) * size);
                            float c = home, h = half;
                            if (gathering) {
                                c = home + (middle[a] - home) * travel;
                            } else if (pickup) {
                                const float parentCell = dims[a] / parentCells;
                                const int p = min(parentCells - 1, int((home + 0.5f) / parentCell));
                                const float fromC = (p + 0.5f) * parentCell - 0.5f;
                                const float fromH = fmaxf(0.5f, (0.5f * parentCell - (parentCells > 1 ? 1.0f : 0.5f)) * size);
                                c = fromC + (home - fromC) * travel;
                                h = fromH + (half - fromH) * travel;
                            }
                            lo[a] = int(lroundf(c - h)); // Crisp: edges on lights.
                            hi[a] = max(lo[a] + 1, int(lroundf(c + h)));
                        }
                        shadedBox(lo[0], lo[1], lo[2], hi[0], hi[1], hi[2], RENDER_WIREFRAME, texture, light, fullValue);
                    }
        // Center seed only while no shape is lit (owner, 2026-12-03): it
        // just shows the cube isn't dead between pulses or before a beat.
        if (light <= 0.0f) {
            const CRGB seed = texture.getColor(uint8_t(RNDR_CX), uint8_t(RNDR_CY), uint8_t(RNDR_CZ));
            drawCenterSeed(fullValue ? PaletteUtils::fullValue(seed) : seed);
        }
        char detail[200];
        snprintf(detail, sizeof(detail),
                 "%s palette=%s beat=%lu shapes=%d size=%.2f light=%.2f pickup=%.2f step=%d/%u stretch=%+d phrase=%u drops=%lu",
                 name, paletteName.text, (unsigned long)clock.beats, (stage + 1) * (stage + 1) * (stage + 1), double(size),
                 double(light), double(travel), step + 1, unsigned(steps.length()), int(steps.stretch()),
                 unsigned(audio.beatInPhrase()), (unsigned long)steps.restartCount());
        debug(audio, detail);
        showCube();
    }
}


// 3d. Tetra Division Beat (audition, owner 2026-12-03): Cube Division
// Beat's pulse on the tetrahedron gap-fill idea (the ambient Tetrahedron
// Gap Fill cards). Three stages of 8 beats (a 24-beat cycle; each change
// lands on beat 1), 1 -> 4 -> 8 (owner, 2026-12-03: the corner shapes are
// the interesting part, so the center gets a third of the time, not half):
//   1-8   the center tetrahedron grows from the center,
//   9-16  the 4 corner pyramids it leaves empty grow in from their corners,
//   17-24 all 8 corner pyramids grow in, leaving an octahedral opening.
// Each cycle flips the tetrahedron (the other 4 corners), and the 4 corner
// pyramids follow it.
// Each beat is one BeatPulse breath: fast out to a peak set by loudness
// (30-100%), then back and fading, gone by 3/4 of the beat. Only the
// loudest beats close the gap: at full size the pyramids' bases meet the
// tetrahedron's faces. Crisp one-light wireframe edges at full brightness
// (owner: wireframes, not the soft solids), colored by the static Spatial
// Gradient shader (getSmartPalette, chosen again on each stage change, as
// Cube Division). Edges are computed here; GeometryEngine is unchanged.
// Elastic (owner, 2026-12-04): the stages run on PhraseSteps, as Cube
// Division's: stage 1 at once when the card starts, 4-12 beats a stage so
// each change lands on beat 1 of the phrase without skipping, and a drop
// restarts at the tetrahedron. (Before: stages on the shared beat count,
// which jumps forward when the phrase moves; in git.)
namespace {
    // Crisp one-light line: one light per step along the longest axis.
    void crispLine(GeometryEngine::Point3 a, GeometryEngine::Point3 b, const TextureState &texture, float light) {
        const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
        const int steps = max(1, int(ceilf(fmaxf(fabsf(dx), fmaxf(fabsf(dy), fabsf(dz))))));
        for (int i = 0; i <= steps; ++i) {
            const float t = float(i) / steps;
            const int x = int(lroundf(a.x + dx * t)), y = int(lroundf(a.y + dy * t)), z = int(lroundf(a.z + dz * t));
            if (x < 0 || y < 0 || z < 0 || x >= RNDR_X || y >= RNDR_Y || z >= RNDR_Z) continue;
            // Every line shares one light level and the gradient is fixed per
            // light, so overlapping edges write the same color.
            plot(x, y, z, scaled(texture.getColor(uint8_t(x), uint8_t(y), uint8_t(z)), light));
        }
    }

    // One Tetra Division stage at `size` (0..1) and `light`: 0 the center
    // tetrahedron, 1 its 4 empty corner pyramids, 2 all 8 corner pyramids.
    // `flip` -1 uses the other corner set. Shared by Tetra Division Beat and
    // the Lattice Mix guest.
    void drawTetraStage(int stage, int flip, float size, float light, const TextureState &texture) {
        // Corner signs: set A is the tetrahedron's corners, set B the others.
        static constexpr int8_t setA[4][3] = {{-1, -1, -1}, {-1, 1, 1}, {1, -1, 1}, {1, 1, -1}};
        const float half[3] = {(RNDR_X - 1) * 0.5f, (RNDR_Y - 1) * 0.5f, (RNDR_Z - 1) * 0.5f};
        const auto corner = [&](int sx, int sy, int sz, float scale) {
            return GeometryEngine::Point3{RNDR_CX + sx * half[0] * scale, RNDR_CY + sy * half[1] * scale,
                                          RNDR_CZ + sz * half[2] * scale};
        };
        if (stage == 0) {
            // The tetrahedron, scaled about the center.
            GeometryEngine::Point3 v[4];
            for (int i = 0; i < 4; ++i) v[i] = corner(flip * setA[i][0], setA[i][1], setA[i][2], size);
            for (int i = 0; i < 4; ++i)
                for (int j = i + 1; j < 4; ++j) crispLine(v[i], v[j], texture, light);
            return;
        }
        // Corner pyramids: from cube corner K, its three edges run toward its
        // neighbors (flip one sign each), reaching `size` of the way; the
        // triangle across their ends is the base.
        for (int sx = -1; sx <= 1; sx += 2)
            for (int sy = -1; sy <= 1; sy += 2)
                for (int sz = -1; sz <= 1; sz += 2) {
                    // 4 corners: the corners not in this cycle's tetrahedron.
                    const bool inTetrahedron = flip * sx * sy * sz == -1;
                    if (stage == 1 && inTetrahedron) continue;
                    const GeometryEngine::Point3 k = corner(sx, sy, sz, 1.0f);
                    const GeometryEngine::Point3 n[3] = {corner(-sx, sy, sz, 1.0f), corner(sx, -sy, sz, 1.0f),
                                                         corner(sx, sy, -sz, 1.0f)};
                    GeometryEngine::Point3 b[3];
                    for (int i = 0; i < 3; ++i)
                        b[i] = {k.x + (n[i].x - k.x) * size, k.y + (n[i].y - k.y) * size, k.z + (n[i].z - k.z) * size};
                    for (int i = 0; i < 3; ++i) {
                        crispLine(k, b[i], texture, light);
                        crispLine(b[i], b[(i + 1) % 3], texture, light);
                    }
                }
    }
}

void Audio::tetraDivision() {
    const char *const name = "Tetra Division Beat";
    TextureState texture(MODE_SPATIAL_GRADIENT, RainbowColors_p); // Never advanced: static.
    int chosenFor = -1; // Stage the gradient colors were chosen for.
    PaletteName paletteName;
    BeatCounter clock;
    BeatPulse pulse;
    constexpr float startSize = 0.15f;
    constexpr const char *stageNames[3] = {"tetrahedron", "4 corners", "8 corners"};
    PhraseSteps steps;
    bool stepsStarted = false;
    const PhraseSteps::Limits limits; // 8 nominal, 4-12.
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        clock.update(audio);
        pulse.update(clock, 0.3f + 0.7f * pulseLevel(audio), startSize);
        if (!stepsStarted) steps.start(audio.beatInPhrase(), limits, audio.sectionCount);
        else steps.update(clock.tick, audio.beatInPhrase(), limits, audio.sectionCount);
        stepsStarted = true;
        const int stage = int(steps.cycleStep() % 3); // A drop restarts at the tetrahedron.
        if (stage != chosenFor) {
            texture.palette = PaletteUtils::getSmartPalette(MODE_SPATIAL_GRADIENT, random(8) != 0);
            paletteName.note();
            PaletteUtils::logTexture(name, MODE_SPATIAL_GRADIENT, PaletteUtils::lastPaletteDescription(), unsigned(stage + 1));
            chosenFor = stage;
        }
        const float size = pulse.size, light = pulse.light;
        const int flip = (steps.cycleStep() / 3) % 2 ? -1 : 1; // Every other cycle uses the other corner set.
        clearAll();
        if (light > 0.0f) drawTetraStage(stage, flip, size, light, texture);
        // Center seed only while nothing is lit (owner, 2026-12-03): it just
        // shows the cube isn't dead; always on, it read as a stray core.
        if (light <= 0.0f) drawCenterSeed(texture.getColor(uint8_t(RNDR_CX), uint8_t(RNDR_CY), uint8_t(RNDR_CZ)));
        char detail[200];
        snprintf(detail, sizeof(detail),
                 "%s palette=%s beat=%lu stage=%s%s size=%.2f light=%.2f step=%u/%u stretch=%+d phrase=%u drops=%lu", name,
                 paletteName.text, (unsigned long)clock.beats, stageNames[stage], flip < 0 ? " flipped" : "", double(size),
                 double(light), unsigned(steps.beat() + 1), unsigned(steps.length()), int(steps.stretch()),
                 unsigned(audio.beatInPhrase()), (unsigned long)steps.restartCount());
        debug(audio, detail);
        showCube();
    }
}

// 3c. Beat Shapes (cube -> octahedron -> tetrahedron -> merkaba pulsing per
// beat) was removed after audition (2026-11-30); the code is in git.

// 4. The original Crystal (grew to a volume-set size, held, melted, regrew)
// was replaced 2026-12-01 by the crystal-and-tetrahedra version (16.); in git.

// 5. Rail Ride, Rail Ride Texture and a Rez Tunnel port (Cube Light) were
// removed (owner, 2026-11-30): a tunnel only reads from one side of the
// cube, breaking the rule that the effect must work from any viewpoint.
// Cube Division Beat carries the idea. In git.

// 6. Build and Drop was removed after audition (2026-11-30); the code is in git.

// 7. Singing Cube (standing-wave pools sized by raw loudness, its shape set
// by the spectrum) and the Checker cards (Checker Blocks, Full, Swap, Swap
// Loud, Faces, Faces Fade; Checker Tiles earlier) were removed 2026-12-01.
// Cymatics (14.) carries Singing Cube's idea forward. In git.

// 8. Box Music v2 (owner's direction, 2026-11-29): the full Box textures,
// each with its own musical link; the shaders themselves are not changed
// (their math is repeated here so TextureEngine stays as it is).
//   0 Linear flow: the whole palette is always lit (owner, 2026-11-30);
//     the slabs rock back and forth once per beat for 8 beats, louder
//     swinging wider, then travel forward once per beat for 8. The travel
//     is a lurch (owner, 2026-12-03; it read much smaller than the rock,
//     which covered 1.3-4x the distance and reversed twice a beat, while
//     the old step eased evenly over the whole beat at 1.7 lights): 85% of
//     each step lands in the first 30% of the beat, the rest coasts, and
//     the step is 1.3-3 lights by loudness (the rock's own scaling).
//   1 Distance field: the balls rock back and forth once per beat for 8
//     beats, louder swinging wider, then travel along their orbits for 8;
//     louder also makes them bigger until they merge.
//   Both run a 24-beat cycle (owner, 2026-12-03; elastic 2026-12-04, see
//   BoxStage):
//     rock 8, travel 8, then freeze 8: the picture holds still and each
//     beat every light's color moves 1/8 of the way along the card's own
//     palette (owner, 2026-12-03: flat 8-color bands looked like a
//     different palette from the drawing; dropped). Linear Flow flips
//     half the palette each beat instead (owner, 2026-12-03: on its
//     straight color ramp a 1/8 step only looked like more travel), on
//     all 8 freeze beats (2026-12-04: the first flip looked skipped).
//   Tartan, Tartan Cycle and Hiphotic were removed 2026-12-03 (owner:
//   simplify; focus on palettes that work). In git.
//   Palettes: Linear Flow reads well with any palette and keeps the full
//   random pick; Distance Field uses its shader's block list
//   (PaletteUtils::paletteBlockedFor, owner review 2026-12-03).
namespace {
    // Box Music's cycle (owner, 2026-12-03; was 16, earlier 4 + 4): rock,
    // travel, freeze, 8 beats each (the freeze holds the picture still and
    // only its colors step forward on each beat, see FreezeBands).
    // Elastic (owner, 2026-12-04): the three run on PhraseSteps from the
    // rock when the card starts, and only the rock stretches (4-12 beats)
    // so the travel starts on beat 1 of the phrase; the travel and the
    // freeze stay 8 beats, so the freeze's colors still make exactly one
    // turn. A drop restarts at the rock. (Before: the stages came from the
    // shared beat count, which jumps forward when the phrase moves; in git.)
    enum BoxStage { BoxRock = 0, BoxTravel = 1, BoxFreeze = 2 };
    const char *const boxStageNames[3] = {"rock", "travel", "freeze"};
    PhraseSteps::Limits boxLimits(uint32_t cycleStep) {
        PhraseSteps::Limits limits; // 8 nominal, 4-12: the rock.
        if (cycleStep % 3 != BoxRock) limits.shortest = limits.longest = 8;
        return limits;
    }

    // Position: the rock swings back and forth once per beat around a
    // resting point, the travel moves one `step` per beat (eased), the
    // freeze holds where the travel ended. `travelled` counts the travel
    // beats completed. Continuous across every beat boundary.
    float boxPosition(int stage, uint32_t travelled, float fraction, float eased, float step, float swing) {
        const float flowed = float(travelled);
        if (stage == BoxRock) return step * flowed + swing * sinf(TwoPi * fraction);
        if (stage == BoxTravel) return step * (flowed + eased);
        return step * flowed;
    }

    // The freeze (owner, 2026-12-03): the picture holds still and on each
    // beat every light's color moves 1/8 of the way along the card's own
    // palette (its index or hue + 32), with a quick ~0.16-beat crossfade
    // (about 80 ms at 120 BPM) so it snaps without flickering. The first
    // freeze beat shows the picture exactly as drawn; the 8th step (back to
    // the start) lands on the next cycle's first beat, so the colors make
    // one full turn and the rock resumes on the original colors. (First
    // version: flat 8-color bands, which looked like a different palette.)
    // Linear Flow flips instead (owner, 2026-12-03): its colors are a
    // straight ramp, so a 32 shift looked exactly like sliding the pattern
    // ~1.7 lights (another travel step). It jumps half the palette (128)
    // each beat, original and opposite colors in turn, as Cymatics flips.
    struct FreezeBands {
        uint8_t amount = 32; // Palette shift per beat; 128 flips.
        // Linear Flow (owner, 2026-12-04: the first flip looked skipped):
        // step on every freeze beat, the first included, so the 8 steps end
        // back on the drawn colors with the freeze and the rock starts
        // without one. Distance Field keeps its first freeze beat as drawn.
        bool stepOnFirstBeat = false;
        uint8_t from = 0, to = 0; // Palette shift before and after this beat's step.
        uint8_t held = 0; // The freeze's last shift, undone on the next rock's first beat.
        float mix = 1.0f;
        bool active = false;
        // `stage` and `beat` (0-based within it) from the card's PhraseSteps.
        void update(int stage, unsigned beat, float fraction) {
            mix = smoothStep(fraction / 0.16f);
            if (stage == BoxFreeze) {
                active = true;
                const unsigned steps = stepOnFirstBeat ? beat + 1 : beat;
                to = uint8_t(steps * amount);
                from = steps == 0 ? to : uint8_t(to - amount);
                held = to;
                return;
            }
            // The rock's first beat steps back to the drawn colors: from the
            // 8th freeze step, or wherever a drop cut the freeze short.
            from = held;
            to = 0;
            active = beat == 0 && fraction < 0.16f && held != 0;
            if (!active) held = 0;
        }
        uint8_t step() const { return uint8_t(to / amount); }
        CRGB color(const CRGBPalette16 &palette, uint8_t index, uint8_t brightness = 255) const {
            return crossfade(ColorFromPalette(palette, uint8_t(index + from), brightness, LINEARBLEND),
                             ColorFromPalette(palette, uint8_t(index + to), brightness, LINEARBLEND), mix);
        }
    };
}

// Spotlight cards removed (owner, 2026-12-02: they did not work).
// `look` 0 Linear Flow, 1 Distance Field. The fluid versions (MusicClock)
// and Box Music Fluid (a domain-warped noise field) were removed 2026-12-03
// (owner: Soap works better; in git).
void Audio::boxMusic(uint8_t look) {
    look = look % 2;
    static const char *const names[] = {"flow", "distance"};
    const char *const name = names[look];
    // Distance Field draws from its shader's palette pool (dark and
    // Distance Field block lists, owner review 2026-12-03); it replaced the
    // 11-palette list scored the same day. Linear Flow blocks nothing.
    const CRGBPalette16 palette = look == 1 ? PaletteUtils::getSmartPalette(MODE_DISTANCE_FIELD) : PaletteUtils::getRandomPalette(false);
    char logName[48];
    snprintf(logName, sizeof(logName), "Box Music %s", name);
    PaletteUtils::logPalette(logName);
    PaletteName paletteName;
    paletteName.note();
    BeatCounter clock;
    uint32_t lastMs = millis();
    float level = 0.3f;
    // Flow's lurching travel: the settled position, this beat's step (index
    // units; ~18.5 per light along the stripes) and the beat it belongs to.
    float flowBase = 0.0f, flowStep = 0.0f;
    bool flowStarted = false;
    // The freeze. Distance holds its ball size.
    FreezeBands bands;
    PhraseSteps steps;
    bool stepsStarted = false;
    int stage = BoxRock;
    // Travel beats completed (Distance Field's orbit position), wrapped at
    // 8192: 200 x 8192 is a whole number of its 16-bit wave periods.
    uint32_t travelled = 0;
    int flowStage = BoxRock; // The stage Linear Flow's current beat belongs to.
    if (look == 0) {
        bands.amount = 128; // Linear Flow flips ...
        bands.stepOnFirstBeat = true; // ... on every freeze beat.
    }
    float frozenLevel = 0.3f;
    bool wasFrozen = false;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float target = volumeLevel(audio);
        level += (target - level) * fminf(1.0f, seconds * (target > level ? 6.0f : 2.0f));
        const float eased = clock.eased();
        if (!stepsStarted) {
            steps.start(audio.beatInPhrase(), boxLimits(0), audio.sectionCount);
            stepsStarted = true;
        } else {
            if (clock.tick && stage == BoxTravel) travelled = (travelled + 1) % 8192; // A travel beat ended.
            // The range is for the step that may begin now (a drop's restart
            // lands on a phrase line, where every stage runs 8).
            steps.update(clock.tick, audio.beatInPhrase(), boxLimits(steps.cycleStep() + 1), audio.sectionCount);
        }
        stage = int(steps.cycleStep() % 3);
        const bool frozen = stage == BoxFreeze;
        if (frozen && !wasFrozen) frozenLevel = level;
        bands.update(stage, steps.beat(), clock.fraction);
        wasFrozen = frozen;
        clearAll();
        if (look == 0) {
            int position = 0;
            {
                if (!flowStarted || clock.tick) {
                    // A finished travel beat settles; a new one picks its size.
                    // (Only the position mod 256 shows: the palette index is 8-bit.)
                    if (flowStarted && flowStage == BoxTravel) flowBase = fmodf(flowBase + flowStep, 256.0f);
                    flowStep = 24.0f + 32.0f * level;
                    flowStage = stage;
                    flowStarted = true;
                }
                const float f = clock.fraction;
                float offset;
                if (flowStage == BoxRock) {
                    offset = (10.0f + 22.0f * level) * sinf(TwoPi * f); // Rock.
                } else if (frozen) {
                    offset = 0.0f;
                } else {
                    const float t = fminf(1.0f, f / 0.3f);
                    const float lurch = f < 0.3f ? 0.85f * (1.0f - (1.0f - t) * (1.0f - t)) : 0.85f + 0.15f * (f - 0.3f) / 0.7f;
                    offset = flowStep * lurch;
                }
                position = int(lroundf(flowBase + offset));
            }
            for (int z = 0; z < RNDR_Z; ++z)
                for (int y = 0; y < RNDR_Y; ++y)
                    for (int x = 0; x < RNDR_X; ++x) {
                        const uint8_t index = uint8_t(x * 11 + y * 7 + z * 13 + position);
                        plot(x, y, z, bands.active ? bands.color(palette, index) : ColorFromPalette(palette, index, 255, LINEARBLEND));
                    }
        } else {
            const uint32_t p =
                uint32_t(fmaxf(0.0f, 10000.0f + boxPosition(stage, travelled, clock.fraction, eased, 200.0f,
                                                            120.0f + 150.0f * level)));
            // Colors follow the travel only: rocking the color clock too
            // would flash the whole box's palette on every beat.
            const uint32_t colorPhase =
                uint32_t(10000.0f + boxPosition(stage, travelled, clock.fraction, eased, 200.0f, 0.0f));
            const float rx = RNDR_X > 4 ? RNDR_X / 2.0f - 1.0f : 1.0f;
            const float ry = RNDR_Y > 4 ? RNDR_Y / 2.0f - 1.0f : 1.0f;
            const float rz = RNDR_Z > 4 ? RNDR_Z / 2.0f - 1.0f : 1.0f;
            const auto s = [](uint32_t a) { return sin16(uint16_t(a)) / 32768.0f; };
            const auto c = [](uint32_t a) { return cos16(uint16_t(a)) / 32768.0f; };
            const float bx[3] = {RNDR_CX + s(p * 11) * rx, RNDR_CX + c(p * 19) * rx, RNDR_CX + s(p * 31) * rx};
            const float by[3] = {RNDR_CY + c(p * 13) * ry, RNDR_CY + s(p * 23) * ry, RNDR_CY + c(p * 37) * ry};
            const float bz[3] = {RNDR_CZ + s(p * 17) * rz, RNDR_CZ + c(p * 29) * rz, RNDR_CZ + s(p * 41) * rz};
            const float size = 0.4f + 1.2f * (frozen ? frozenLevel : level);
            const float mass = (RNDR_X > 8 ? 48.0f : 12.0f) * size;
            for (int z = 0; z < RNDR_Z; ++z)
                for (int y = 0; y < RNDR_Y; ++y)
                    for (int x = 0; x < RNDR_X; ++x) {
                        float sum = 0.0f;
                        bool core = false;
                        for (int i = 0; i < 3; ++i) {
                            float d = (x - bx[i]) * (x - bx[i]) + (y - by[i]) * (y - by[i]) + (z - bz[i]) * (z - bz[i]);
                            d = fmaxf(0.1f, d);
                            sum += mass / d;
                            core |= d <= size;
                        }
                        const uint8_t index = uint8_t(min(255, int(sum * 64)) + (colorPhase / 2));
                        plot(x, y, z, core ? CRGB::White : bands.active ? bands.color(palette, index) : ColorFromPalette(palette, index, 255, LINEARBLEND));
                    }
        }
        char line[200];
        snprintf(line, sizeof(line),
                 "Box Music look=%s palette=%s level=%.2f beats=%lu stage=%s band=%u step=%u/%u stretch=%+d phrase=%u drops=%lu",
                 name, paletteName.text, double(level), (unsigned long)clock.beats, boxStageNames[stage],
                 unsigned(bands.active ? bands.step() : 0), unsigned(steps.beat() + 1), unsigned(steps.length()),
                 int(steps.stretch()), unsigned(audio.beatInPhrase()), (unsigned long)steps.restartCount());
        debug(audio, line);
        showCube();
    }
}

// 1c. Music Sheet Lurch Smooth Calm (trial, owner 2026-12-04: "Music Sheet was never quite the same as the browser
// version"). Music Sheet's waves (Cube Light's Wavy base, same terms and
// inputs; the original card is unchanged) redrawn with this deck's
// lessons. The motion already matched the browser
// (tools/cube_light_compare); what the browser adds is a camera orbit that
// speeds up on each beat and a glow that hides a soft, thick sheet.
//   Beat: the waves' clock idles at 0.4x and lurches on each beat (+3x on
//     Cube Light's bass-onset envelope, gone in 0.25 s, as Vector Arms), so
//     the sheet flows ~3 lights forward on a kick, then nearly pauses; the
//     field also turns ~13 degrees per kick (the browser's orbit kick).
//   Surface: anti-aliased as the Sine Wave is (Rocking Sine Wave splats
//     each column's height through GeometryEngine::drawWuVoxel). The sheet
//     is a height field, so each column's x and y are whole lights and
//     Wu's split is only vertical: GeometryEngine::drawStrandVoxel shares
//     one light between the two rows the surface falls between by its
//     fraction (6.3 -> 70% row 6, 30% row 7). One light thick, crests move
//     in fractions of a light; steep slopes closed below the blended light.
//   Colors: Music Sheet's own varied choice (a random shader with a
//     full-pool palette, solid 1 in 8, at 1x texture speed).
//   Loudness and brightness: Music Sheet's own (volume 0-100 x 0.5, up to
//     ~1.6x; colors exactly as Music Sheet shows them).
// Kept over Music Sheet Lurch Smooth (owner, 2026-12-04), the jumpier
// version (song-range loudness x 1.2, up to ~2.5x; colors lifted to full
// value), removed the same day; `calm` below keeps its numbers. The crisp versions (Music Sheet Lurch and Lurch Calm, one whole light
// per column) were auditioned and removed the same day: a crisp sine sheet
// looked wrong next to our anti-aliasing (owner).
void Audio::musicSheetLurchSmoothCalm() {
    constexpr bool calm = true; // false: the removed Smooth's loudness and full value.
    const char *const name = "Music Sheet Lurch Smooth Calm";
    const TexturePlan plan = random(8) == 0
        ? TexturePlan{MODE_SOLID, PaletteUtils::getSmartPalette(MODE_SOLID, true)}
        : PaletteUtils::getRandomNonSolidTexturePlan(true);
    PaletteUtils::logTexture(name, plan);
    PaletteName paletteName;
    paletteName.note();
    TextureState texture(plan.sMode, plan.palette, 1.0f);
    const float scale = float(RNDR_X) / 10.0f;
    const float baseZ = 4.0f / 9.0f * float(RNDR_Z - 1);
    const float amp = 0.7f * scale, speed = 0.6f, wavelength = 8.0f * scale;
    const float loudGain = calm ? 0.5f : 1.2f, bassGain = 0.5f, midGain = 0.5f, trebleGain = 0.6f, beatGain = 1.5f;
    constexpr float idleRate = 0.4f, beatKick = 3.0f;           // Waves' clock, as Vector Arms.
    constexpr float turnIdle = 0.01f, turnKick = 0.3f;          // Revolutions a second.
    const float k = TwoPi / wavelength;
    uint32_t lastMs = millis();
    float t = 0.0f, rotation = 0.0f;
    float level = sharedSongRange.level(float(RemoteInputs::audio().volumeSm));
    const CubeLightAudio &inputs = sharedCubeLight;
    static_assert(RNDR_X <= 16 && RNDR_Y <= 16, "height map");
    float heights[16][16];
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const uint32_t before = lastMs;
        const float dt = elapsedSeconds(lastMs);
        texture.advance(uint32_t(lastMs - before));
        // Calm: Music Sheet's own loudness (volume 0-100, as it reads it).
        if (calm) level = volumeLevel(audio);
        else {
            const float target = sharedSongRange.level(float(audio.volumeSm));
            level += (target - level) * fminf(1.0f, dt * (target > level ? 6.0f : 2.0f));
        }
        const bool music = audio.volumeSm > 2;
        const float beat = music ? inputs.beat : 0.0f;
        const float rate = idleRate + beatKick * beat;
        t += rate * dt;
        rotation += (turnIdle + turnKick * beat) * TwoPi * dt;
        const float bass = inputs.out[0], mid = inputs.out[1], treble = inputs.out[2];
        const float wt = t * speed * TwoPi;
        const float lever = fmaxf(0.0f, controls().musicSheetSensitivity);
        const float audioAmp = amp * (1.0f + lever * (level * loudGain + beat * beatGain));
        const float cr = cosf(rotation), sr = sinf(rotation);
        for (int x = 0; x < RNDR_X; ++x)
            for (int y = 0; y < RNDR_Y; ++y) {
                const float a0 = x - (RNDR_X - 1) * 0.5f, b0 = y - (RNDR_Y - 1) * 0.5f;
                const float da = a0 * cr - b0 * sr, db = a0 * sr + b0 * cr;
                const float r = sqrtf(da * da + db * db);
                const float surface = baseZ + audioAmp *
                    (sinf(k * da + wt) * 0.55f +
                     sinf(k * db - wt * 0.8f) * (0.55f + lever * midGain * mid) +
                     lever * bass * bassGain * cosf(k * r * 0.7f - wt * 1.5f) +
                     lever * beat * beatGain * (4.0f / 3.0f) * expf(-r * 0.3f / scale)) +
                    0.7f * trebleGain * treble * sinf(k * 4.0f * (da + db) + wt * 5.0f);
                heights[x][y] = surface;
            }
        clearAll();
        {
            for (int x = 0; x < RNDR_X; ++x)
                for (int y = 0; y < RNDR_Y; ++y) {
                    const float h = heights[x][y];
                    const int lower = int(floorf(h));
                    const CRGB raw =
                        texture.getColor(uint8_t(x), uint8_t(y), uint8_t(constrain(int(lroundf(h)), 0, RNDR_Z - 1)));
                    const CRGB color = calm ? raw : PaletteUtils::fullValue(raw);
                    // Close steep slopes: whole lights from just above the
                    // lowest neighbor's blended pair up to this column's pair.
                    int z0 = lower;
                    if (x > 0) z0 = min(z0, int(floorf(heights[x - 1][y])) + 2);
                    if (x < RNDR_X - 1) z0 = min(z0, int(floorf(heights[x + 1][y])) + 2);
                    if (y > 0) z0 = min(z0, int(floorf(heights[x][y - 1])) + 2);
                    if (y < RNDR_Y - 1) z0 = min(z0, int(floorf(heights[x][y + 1])) + 2);
                    for (int z = max(0, z0); z < min(int(RNDR_Z), lower); ++z) plot(x, y, z, color);
                    GeometryEngine::drawStrandVoxel(x, y, h, color);
                }
        }
        char detail[224];
        snprintf(detail, sizeof(detail), "%s shader=%s palette=%s%s amp=%.2f beat=%.2f rate=%.2fx level=%.2f bass=%.2f mid=%.2f treble=%.2f",
                 name, PaletteUtils::shaderName(plan.sMode), paletteName.text, calm ? "" : " (full value)", double(audioAmp),
                 double(beat), double(rate), double(level), double(bass), double(mid),
                 double(treble));
        debug(audio, detail);
        showCube();
    }
}

// Music Sheet Voice (trial, 2026-12-04: each sung syllable stepped the
// palette) removed the same day (owner: too much going on to notice). In git.

// 8b. Box Music Soap (audition, owner 2026-12-03): Soap's carried dye
// (TextureEngine's SoapTextureState, unchanged) on a musical clock. Box
// Music Fluid's noise re-forms in place ("boils") and is finer than 16
// lights can show, so speeding it up reads as churning; Soap's colors keep
// their shape while they travel, so a faster clock reads as the dye
// racing. Soap's time runs at 0.5x (quiet) to 1x (loud, song range) of the
// ambient card's rate, and each beat shoves it +3x on Cube Light's
// bass-onset envelope (gone in 0.25 s), as Vector Arms' lurch. Silence
// drifts at 0.3x. Palette (owner, 2026-12-03: some random picks were
// illegible): Rainbow lifted to full value (rule 19) for both versions;
// neighboring dye colors always differ in hue and nothing is dark.
// Soap Extreme (0.15-1.2x exponential, +8x beat shove) was auditioned and
// removed the same day (owner, 2026-12-03); in git.
void Audio::boxSoap() {
    static_assert(SoapTextureState::ScratchBytes <= SHARED_APP_MEMORY_BYTES, "The Soap field must fit the animation arena");
    CRGBPalette16 palette = RainbowColors_p;
    for (int i = 0; i < 16; ++i) palette[i] = paletteColor(RainbowColors_p, uint8_t(i * 16));
    PaletteUtils::describePalette("Rainbow full value", -1);
    PaletteUtils::logTexture("Box Music Soap", MODE_SOAP, PaletteUtils::lastPaletteDescription());
    PaletteName paletteName;
    paletteName.note();
    SoapTextureState soap(palette, SharedAppMemory, uint32_t(random(65536)) << 12);
    uint32_t lastMs = millis();
    float carry = 0.0f; // Musical milliseconds not yet handed to Soap (it takes whole ms).
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        const bool music = audio.volumeSm > 2;
        const float level = music ? sharedSongRange.level(float(audio.volumeSm)) : 0.0f;
        const float beat = music ? sharedCubeLight.beat : 0.0f;
        const float rate = music ? 0.5f + 0.5f * level + 3.0f * beat : 0.3f;
        carry += 1000.0f * seconds * rate;
        const uint32_t ms = uint32_t(carry);
        carry -= float(ms);
        soap.advance(ms);
        for (int z = 0; z < RNDR_Z; ++z)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int x = 0; x < RNDR_X; ++x) plot(x, y, z, soap.getColor(uint8_t(x), uint8_t(y), uint8_t(z)));
        char line[128];
        snprintf(line, sizeof(line), "Box Music Soap palette=%s rate=%.2f level=%.2f beat=%.2f", paletteName.text,
                 double(rate), double(level), double(beat));
        debug(audio, line);
        showCube();
    }
}

// 8d. Palette Audition (2026-12-03), a review card, removed the same day
// once the owner finished (docs/PALETTE_REVIEW.md). Never committed.

// 8c. Shader comparison cards (Soap, Distortion Waves, Box Music Fluid's
// field; Rainbow, no audio) removed 2026-12-03 (owner: they view alike;
// Soap and Distortion Waves stay in the ambient deck). In git.

// 9. Cube Light ports (owner, 2026-12-01; Cube Light is MIT, Peter
// Organisciak, github.com/organisciak/cube-light @1489fb0). Cube Light runs
// on a 10^3 cube at ~60 fps; the ports keep its look on our canvas: lengths
// and speeds scale with the cube's size (16/10), counts with its floor area
// (rain, one drop per column) or volume (static), and per-frame fades
// become per-second fades. Its beat is a bass-onset envelope (1 on a beat,
// falling to 0 over 0.25 s); ours comes from the shared beat clock.
namespace {
    float unitRandom() { return float(random(65536)) / 65536.0f; }

    // Brighter-channel merge, as Cube Light's maxAt.
    void maxVoxel(int x, int y, int z, CRGB c) {
        if (x < 0 || x >= RNDR_X || y < 0 || y >= RNDR_Y || z < 0 || z >= RNDR_Z) return;
        CRGB o = getVoxel(uint8_t(x), uint8_t(y), uint8_t(z));
        o.r = max(o.r, c.r);
        o.g = max(o.g, c.g);
        o.b = max(o.b, c.b);
        setVoxel(uint8_t(x), uint8_t(y), uint8_t(z), o);
    }

    constexpr float clScale = RNDR_Z / 10.0f; // Lights per Cube Light light, vertically.
}

// 9a. Static Cartoons: Cube Light's tv-static pattern with its "static
// cartoons" preset. A black cube; on every beat a burst of glitches (17 on
// 10^3) flashes at random lights, each a white center with pure red, green
// and blue arms shooting out along three different axis directions. A
// glitch snaps on in 15% of its life (0.3 s, +-40%) and fades out; the beat
// stretches the arms (armLen 1 + beatArm x beat envelope); beatArm itself
// sweeps 0 -> 4 -> 0 over 8 s (the preset's pingpong mod, 0.25 steps).
// No ambient glitches, no gray background. Arms are 0.8 of the center and
// taper outward as in Cube Light, but end on whole lights (no anti-aliased
// tip; owner, 2026-12-01). Palettes are shown as designed.
// Colors (owner, 2026-12-01): every 16 beats a new choice, each equally
// likely: one of our non-dark random palettes (getRandomPalette(false)),
// shown through the static Spatial Gradient shader (never moves) so each lit
// light, center and arms alike, takes the field's color where it is and the
// beats reveal parts of one hidden colored field; or Cube Light's classic
// look (white centers, pure red/green/blue arms), which is just one more
// choice and so comes up rarely. Every choice is logged and named in the
// debug line, so a bad-looking palette can be identified.
void Audio::staticCartoons() {
    struct Glitch { int8_t x, y, z; uint8_t dir[3]; uint32_t bornMs; float lifeMs; };
    static constexpr int8_t step[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    constexpr float volumeScale = float(Voxels) / 1000.0f;
    constexpr int maxGlitches = int(24 * volumeScale + 0.5f);
    static Glitch glitches[maxGlitches];
    int count = 0;
    const int beatSpawn = int(lroundf(17.0f * volumeScale));
    TextureState texture(MODE_SPATIAL_GRADIENT, RainbowColors_p); // Never advanced: static.
    // Choices the palette picker can make, plus one for the classic look.
#if INCLUDE_WLED_PALETTES
    unsigned palettes = 0;
    for (const auto &entry : WledPalettes::entries)
        if (!entry.isDarkPalette) ++palettes;
#else
    const unsigned palettes = 5; // Rainbow and the four organic palettes.
#endif
    bool gradient = true;
    PaletteName paletteName;
    uint32_t chosenFor = ~0u;
    const auto choose = [&]() {
        gradient = random(long(palettes) + 1) != 0;
        if (gradient) {
            texture.palette = PaletteUtils::getRandomPalette(false);
            paletteName.note();
            PaletteUtils::logTexture("Static Cartoons", MODE_SPATIAL_GRADIENT, PaletteUtils::lastPaletteDescription());
        } else {
            snprintf(paletteName.text, sizeof(paletteName.text), "Classic white/RGB");
            PaletteUtils::logColor("Static Cartoons", "Classic: white centers, pure RGB arms (Cube Light tv-static)");
        }
    };
    // Gradient look: the field's color at a light, scaled; classic: as given.
    const auto tint = [&](int x, int y, int z, CRGB classic, float level) {
        if (!gradient || x < 0 || x >= RNDR_X || y < 0 || y >= RNDR_Y || z < 0 || z >= RNDR_Z) return classic;
        // The palette as designed (owner, 2026-12-01: no full-value lift).
        return scaled(texture.getColor(uint8_t(x), uint8_t(y), uint8_t(z)), level);
    };
    BeatCounter clock;
    uint32_t lastMs = millis(), beatMs = 0;
    float sweep = 3.5f / 4.0f; // Pingpong phase 0..2 seeded at beatArm 3.5.
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const uint32_t now = millis();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        if (clock.beats / 16 != chosenFor) { // Between beats: almost nothing is lit.
            chosenFor = clock.beats / 16;
            choose();
        }
        if (clock.tick) {
            beatMs = now;
            for (int s = 0; s < beatSpawn && count < maxGlitches; ++s) {
                Glitch &g = glitches[count++];
                g.x = int8_t(random(RNDR_X));
                g.y = int8_t(random(RNDR_Y));
                g.z = int8_t(random(RNDR_Z));
                g.dir[0] = uint8_t(random(6));
                do g.dir[1] = uint8_t(random(6)); while (g.dir[1] == g.dir[0]);
                do g.dir[2] = uint8_t(random(6)); while (g.dir[2] == g.dir[0] || g.dir[2] == g.dir[1]);
                g.bornMs = now;
                g.lifeMs = 300.0f * (0.6f + unitRandom() * 0.8f);
            }
        }
        sweep = fmodf(sweep + seconds / 4.0f, 2.0f);
        const float beatArm = roundf(4.0f * (sweep <= 1.0f ? sweep : 2.0f - sweep) / 0.25f) * 0.25f;
        const float envelope = beatMs ? fmaxf(0.0f, 1.0f - float(uint32_t(now - beatMs)) / 250.0f) : 0.0f;
        const float arm = (1.0f + beatArm * envelope) * clScale; // In our lights.
        clearAll();
        int alive = 0;
        for (int i = 0; i < count; ++i) {
            Glitch g = glitches[i];
            const float u = float(uint32_t(now - g.bornMs)) / g.lifeMs;
            if (u >= 1.0f) continue;
            const float env = u < 0.15f ? u / 0.15f : 1.0f - (u - 0.15f) / 0.85f;
            const uint8_t center = uint8_t(lroundf(255.0f * env));
            maxVoxel(g.x, g.y, g.z, tint(g.x, g.y, g.z, CRGB(center, center, center), env));
            for (int ch = 0; ch < 3; ++ch) {
                const int8_t *st = step[g.dir[ch]];
                // Arms at 0.8 of the center, tapering outward (Cube Light's
                // aberration and falloff): in a see-through cube the bright
                // center marks where each glitch is and the taper keeps near
                // tips from hiding glitches behind. Whole lights only, no
                // fractional tip (owner, 2026-12-01).
                const int cells = int(lroundf(arm));
                for (int k = 1; k <= cells; ++k) {
                    const float v = env * 0.8f * (1.0f - 0.15f * k / clScale);
                    if (v * 255.0f <= 1.0f) break;
                    const uint8_t level = uint8_t(lroundf(255.0f * v));
                    const int ax = g.x + st[0] * k, ay = g.y + st[1] * k, az = g.z + st[2] * k;
                    maxVoxel(ax, ay, az, tint(ax, ay, az, CRGB(ch == 0 ? level : 0, ch == 1 ? level : 0, ch == 2 ? level : 0),
                                              fminf(1.0f, v)));
                }
            }
            glitches[alive++] = g;
        }
        count = alive;
        char detail[112];
        snprintf(detail, sizeof(detail), "Static Cartoons palette=%s glitches=%d beatArm=%.2f arm=%.1f beats=%lu", paletteName.text, count, double(beatArm), double(arm), (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

// 9b. Audio Rain: the owner's Rain base (Patterns::animateRain: a pool of
// drops falling down random columns, each drawn as a head plus a dimmer
// tail light above it, falling through the floor) driven by Cube Light's
// rain pattern with the owner's settings (its "Space elevator" preset):
// spawn 1 drop/s ambient plus a burst of 20 on every beat (per 10x10 floor;
// no loudness boost); fall speed 12.5 layers/s +-60% per drop, sped up by
// the tempo (x 1 + bpm/120: double at 120 BPM); trail fade 0.52 per 60 fps
// frame; 85-100% brightness per drop. Colors are ours, not Cube Light's
// (owner, 2026-12-01): a new random palette from our pool every 16 beats,
// each drop keeping its own random spot in it.
// Rain Sheet (the ambient Rain driven by these triggers through a control
// hook) was auditioned and removed the same day: Audio Rain won. Merging the
// two into one routine would not be natural (fading frame vs cleared frame,
// per-drop speed and color vs texture color, time vs per-frame steps).
void Audio::audioRain() {
    struct Drop { uint8_t x, y; float z, vz; uint8_t index; float brightness; };
    constexpr float areaScale = float(RNDR_X * RNDR_Y) / 100.0f;
    constexpr int maxDrops = int(320 * areaScale + 0.5f);
    static Drop drops[maxDrops];
    int count = 0;
    const int beatSpawn = int(lroundf(20.0f * areaScale));
    const float ambientRate = 1.0f * areaScale, fallSpeed = 12.5f * clScale;
    CRGBPalette16 palette = RainbowColors_p;
    uint32_t paletteFor = ~0u;
    PaletteName paletteName;
    BeatCounter clock;
    uint32_t lastMs = millis();
    float pending = 0.0f;
    clearAll();
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        if (clock.beats / 16 != paletteFor) {
            paletteFor = clock.beats / 16;
            palette = PaletteUtils::getRandomPalette(false);
            paletteName.note();
            PaletteUtils::logPalette("Audio Rain");
        }
        // Trail: every light keeps 0.52 per 60 fps frame of its brightness.
        const uint8_t keep = uint8_t(lroundf(255.0f * powf(0.52f, 60.0f * seconds)));
        for (uint8_t x = 0; x < RNDR_X; ++x)
            for (uint8_t y = 0; y < RNDR_Y; ++y)
                for (uint8_t z = 0; z < RNDR_Z; ++z) {
                    CRGB c = getVoxel(x, y, z);
                    if (c.r | c.g | c.b) setVoxel(x, y, z, scaled(c, keep / 255.0f));
                }
        pending += ambientRate * seconds;
        int spawn = int(pending);
        pending -= float(spawn);
        if (clock.tick) spawn += beatSpawn;
        for (int s = 0; s < spawn && count < maxDrops; ++s) {
            Drop &d = drops[count++];
            d.x = uint8_t(random(RNDR_X));
            d.y = uint8_t(random(RNDR_Y));
            d.z = RNDR_Z - 0.5f + unitRandom() * 0.5f;
            d.vz = -fallSpeed * (1.0f + (unitRandom() - 0.5f) * 2.0f * 0.6f);
            d.index = uint8_t(random(256));
            d.brightness = 0.85f + unitRandom() * 0.15f;
        }
        const float speed = audio.bpm > 0.0f ? 1.0f + audio.bpm / 120.0f : 1.0f;
        int alive = 0;
        for (int i = 0; i < count; ++i) {
            Drop d = drops[i];
            d.z += d.vz * speed * seconds;
            if (d.z < -1.5f) continue; // Fall through the floor so the tail lands too.
            const CRGB color = scaled(ColorFromPalette(palette, d.index, 255, LINEARBLEND), d.brightness);
            const int head = int(lroundf(d.z));
            maxVoxel(d.x, d.y, head, color);
            maxVoxel(d.x, d.y, head + 1, scaled(color, 80.0f / 255.0f));
            drops[alive++] = d;
        }
        count = alive;
        char detail[128];
        snprintf(detail, sizeof(detail), "Audio Rain palette=%s drops=%d speed=%.2fx beats=%lu", paletteName.text, count, double(speed),
                 (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

// 10. Bouncing Balls Wave (owner, 2026-12-01; complete; was "Bouncing
// Wave"; plays just before Bouncing Balls Audio). One
// ball per floor column. Every 2 beats each ball resting on the floor is
// kicked upward at once, by a strength read from Music Sheet-style waves at
// its floor position: two crossing sine waves that keep flowing and slowly
// turn between kicks, so each kick throws a new but related slice. After the
// kick only gravity acts and nothing bounces: the airborne balls form the
// wave's shape, which grows, peaks and falls apart (troughs land first,
// peaks last). Gravity follows the tempo: a ball kicked to the average
// height lands exactly 2 beats later, on the next kick; higher balls are
// still up then and wait for the kick after. Loudness at the kick sets the
// average height (taller when louder); the highest balls reach the ceiling
// only on the loudest kicks. Colors (owner, 2026-12-01): a random non-solid
// palette from our pool per visit, laid on the floor by the static Spatial
// Gradient shader; each ball keeps its floor spot's color for good, never
// changing with height or time (changing colors in flight would be a mess);
// resting balls stay dim on the floor. Energy (owner,
// 2026-12-01): Controls::bouncingWaveGain (1.5) multiplies every kick's
// height, so the tallest balls may fly out of the top and fall back in, and
// each ball flashes white for 90 ms as it leaves the floor. Flash (owner,
// 2026-12-03): the dim flash won, starting at white 64 of 255 instead of
// full white (Bouncing Balls Audio keeps 255); it replaced the full-flash card.
void Audio::bouncingWave() {
    constexpr uint8_t flashPeak = 64; // Launch flash white at its start.
    struct Ball { float z, v, g; bool flying; uint32_t launchMs; };
    static Ball balls[RNDR_X * RNDR_Y];
    for (auto &b : balls) b = {0.0f, 0.0f, 0.0f, false, 0};
    constexpr uint32_t flashMs = 90; // White launch accent, as Bouncing Balls Audio.
    TextureState texture(MODE_SPATIAL_GRADIENT, PaletteUtils::getRandomPalette(false)); // Never advanced: static.
    PaletteUtils::logTexture("Bouncing Balls Wave", MODE_SPATIAL_GRADIENT, PaletteUtils::lastPaletteDescription());
    PaletteName paletteName;
    paletteName.note();
    static CRGB ballColor[RNDR_X * RNDR_Y]; // Fixed per ball: its floor spot's color.
    for (int y = 0; y < RNDR_Y; ++y)
        for (int x = 0; x < RNDR_X; ++x) ballColor[x + RNDR_X * y] = texture.getColor(uint8_t(x), uint8_t(y), 0);
    constexpr float kickBeats = 2.0f, waveSpread = 0.5f;
    const float ceiling = RNDR_Z - 1.0f;
    // Kick factor is 1 +- waveSpread, height goes with its square.
    const float maxAverage = ceiling / ((1.0f + waveSpread) * (1.0f + waveSpread));
    constexpr float wavelength = 12.0f; // Lights; Music Sheet's 8 on a 10^3 cube, scaled.
    BeatCounter clock;
    uint32_t lastMs = millis();
    float turn = random(628) / 100.0f, flowA = 0.0f, flowB = 0.0f, average = 0.0f;
    uint32_t kicks = 0;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        turn += 0.15f * seconds;
        flowA += 1.6f * seconds;
        flowB += 1.1f * seconds;
        const uint32_t now = millis();
        const float gain = fmaxf(0.0f, controls().bouncingWaveGain);
        if (clock.tick && clock.beats % uint32_t(kickBeats) == 0 && audio.volumeSm > 2) {
            ++kicks;
            const float bpm = audio.bpm > 0.0f ? fminf(200.0f, fmaxf(60.0f, audio.bpm)) : 120.0f;
            const float period = kickBeats * 60.0f / bpm; // Seconds between kicks.
            // Gain (owner, 2026-12-01: more energetic hits) multiplies the
            // height; the tallest balls may leave the top and fall back in.
            average = gain * (1.0f + (maxAverage - 1.0f) * pulseLevel(audio));
            // Peak height h = v^2 / 2g, flight 2v / g = period: g = 8h / T^2.
            const float g = 8.0f * average / (period * period);
            const float vAverage = 0.5f * g * period;
            const float ax = cosf(turn), ay = sinf(turn);
            const float bx = cosf(turn + 1.2f), by = sinf(turn + 1.2f);
            const float k = TwoPi / wavelength;
            for (int y = 0; y < RNDR_Y; ++y)
                for (int x = 0; x < RNDR_X; ++x) {
                    Ball &b = balls[x + RNDR_X * y];
                    if (b.flying) continue;
                    const float u = x - RNDR_CX, w = y - RNDR_CY;
                    const float wave = 0.5f * sinf(k * (u * ax + w * ay) + flowA) +
                                       0.5f * sinf(k * 0.8f * (u * bx + w * by) + flowB);
                    b = {0.0f, vAverage * (1.0f + waveSpread * wave), g, true, now};
                }
        }
        clearAll();
        int flying = 0;
        for (int y = 0; y < RNDR_Y; ++y)
            for (int x = 0; x < RNDR_X; ++x) {
                Ball &b = balls[x + RNDR_X * y];
                if (b.flying) {
                    b.z += b.v * seconds;
                    b.v -= b.g * seconds;
                    if (b.z <= 0.0f && b.v < 0.0f) b = {0.0f, 0.0f, 0.0f, false, 0}; // Land and rest.
                }
                const int z = b.flying ? int(lroundf(b.z)) : 0;
                if (z > int(ceiling)) { ++flying; continue; } // Above the top: out of view.
                CRGB color = ballColor[x + RNDR_X * y];
                if (b.flying) {
                    ++flying;
                    const uint32_t age = now - b.launchMs;
                    if (age < flashMs) { // Launch flash: from white back to the color.
                        const uint8_t white = uint8_t(unsigned(flashPeak) * (flashMs - age) / flashMs);
                        color.nscale8(255 - white);
                        color += CRGB(white, white, white);
                    }
                    setVoxel(uint8_t(x), uint8_t(y), uint8_t(z), color);
                } else {
                    setVoxel(uint8_t(x), uint8_t(y), 0, scaled(color, 0.15f));
                }
            }
        char detail[128];
        snprintf(detail, sizeof(detail), "Bouncing Balls Wave palette=%s flash=%u gain=%.2f kicks=%lu average=%.1f flying=%d beats=%lu",
                 paletteName.text, unsigned(flashPeak), double(gain), (unsigned long)kicks, double(average), flying, (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

// 11. Plasmoid Beat and 12. Plasmoid Beat Share (Plasmoid's field flashed,
// or its lit share set, by the beat) were removed 2026-12-01: Plasmoid's
// continuous volume response already follows the beat and looks less jerky.
// In git.

// 13. Audio Ripple (Cube Light's audio-ripple, compared with Freqwave) was
// removed 2026-12-01: Freqwave won. In git.

// 14. Cymatics (owner, 2026-12-01; was "Singing Cube 2", named for the
// study of visible sound patterns: Chladni figures, standing waves). Grew
// out of Singing Cube; keeps what worked there: pools of light from a 3D
// standing wave, the two signs in two palette colors that swap on every
// beat. Its winning part is the evolution: every 8 beats the standing wave
// moves to the next mode, so the picture keeps changing. Fixes over
// Singing Cube:
//   1. Growth uses song-range loudness (SongRange): the shown share runs
//      from ~4% of the cube in the song's quiet parts to ~65% in its loud
//      parts (rises in ~1/6 s, settles over ~1.5 s), instead of following
//      raw loudness, which barely moves within a song.
//   2. The pool pattern steps every 8 beats through 1x1x1, 2x2x1, 2x2x2,
//      3x3x2 lobes (as Cube Division steps), blending into the next over the
//      first beat, instead of a spectrum-set shape that was the same every
//      song.
//   3. The color swap is a quick crossfade (~0.1 beat), not a hard flip.
// Elastic (owner, 2026-12-04): the modes run on PhraseSteps: the first mode
// at once when the card starts, 4-12 beats a mode so each change lands on
// beat 1 of the phrase without skipping, and a drop restarts at 1x1x1
// (blending from the mode on show). The color swap and hue step count the
// card's own beats, so a phrase correction never flips colors mid-beat.
// (Before: modes on the shared beat count; in git.)
// Cymatics Ripple (Synesthesia Pop's bass ring every 2 beats, pushing the
// pools outward) was auditioned and removed 2026-12-03: it overworked a
// finished card (owner). In git.
void Audio::cymatics() {
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    PaletteUtils::logPalette("Cymatics");
    PaletteName paletteName;
    paletteName.note();
    static uint8_t strength[Voxels];
    static int8_t sign[Voxels];
    static constexpr uint8_t modes[4][3] = {{1, 1, 1}, {2, 2, 1}, {2, 2, 2}, {3, 3, 2}};
    BeatCounter clock;
    uint32_t lastMs = millis();
    // Curved (level^1.5) so the song's middle reads mid-size, not near full.
    const auto share = [](float level) { return 0.04f + 0.61f * level * sqrtf(level); };
    float visible = share(sharedSongRange.level(float(RemoteInputs::audio().volumeSm)));
    const auto table = [](float *out, int n, int k) {
        for (int i = 0; i < n; ++i) out[i] = cosf(3.14159265f * k * (i + 0.5f) / n);
    };
    PhraseSteps steps;
    bool stepsStarted = false;
    const PhraseSteps::Limits limits; // 8 nominal, 4-12.
    int stage = 0, previous = 0; // The mode shown and the one it blends from.
    uint32_t ownBeats = 0;       // This card's beats: the color swap and hue.
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float wanted = share(sharedSongRange.level(float(audio.volumeSm)));
        visible += (wanted - visible) * fminf(1.0f, seconds * (wanted > visible ? 6.0f : 0.7f));
        if (clock.tick) ++ownBeats;
        if (!stepsStarted) {
            steps.start(audio.beatInPhrase(), limits, audio.sectionCount);
            stepsStarted = true;
        } else if (steps.update(clock.tick, audio.beatInPhrase(), limits, audio.sectionCount)) {
            previous = stage;
            stage = int(steps.cycleStep() % 4); // A drop restarts at 1x1x1.
        }
        const float blendIn = steps.beat() == 0 ? smoothStep(clock.fraction) : 1.0f;
        float nx[RNDR_X], ny[RNDR_Y], nz[RNDR_Z], px[RNDR_X], py[RNDR_Y], pz[RNDR_Z];
        table(nx, RNDR_X, modes[stage][0]); table(ny, RNDR_Y, modes[stage][1]); table(nz, RNDR_Z, modes[stage][2]);
        table(px, RNDR_X, modes[previous][0]); table(py, RNDR_Y, modes[previous][1]); table(pz, RNDR_Z, modes[previous][2]);
        unsigned i = 0;
        for (int z = 0; z < RNDR_Z; ++z)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int x = 0; x < RNDR_X; ++x, ++i) {
                    const float v = blendIn * nx[x] * ny[y] * nz[z] + (1.0f - blendIn) * px[x] * py[y] * pz[z];
                    strength[i] = uint8_t(fminf(255.0f, fabsf(v) * 255.0f));
                    sign[i] = v >= 0.0f ? 1 : -1;
                }
        const uint8_t cut = shareThreshold(strength, Voxels, visible);
        const uint8_t hue = uint8_t(ownBeats * 3);
        const CRGB a = paletteColor(palette, hue), b = paletteColor(palette, uint8_t(hue + 128));
        // Positive lobes take A on even beats, B on odd, crossfading in ~0.1 beat.
        const float swap = smoothStep(clock.fraction / 0.1f);
        const bool odd = (ownBeats & 1) != 0;
        const CRGB positive = crossfade(odd ? a : b, odd ? b : a, swap);
        const CRGB negative = crossfade(odd ? b : a, odd ? a : b, swap);
        clearAll();
        i = 0;
        for (int z = 0; z < RNDR_Z; ++z)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int x = 0; x < RNDR_X; ++x, ++i) {
                    if (strength[i] <= cut) continue;
                    const float above = (strength[i] - cut) / fmaxf(1.0f, 255.0f - cut);
                    plot(x, y, z, scaled(sign[i] > 0 ? positive : negative, above * (2.0f - above)));
                }
        char detail[200];
        snprintf(detail, sizeof(detail),
                 "Cymatics palette=%s visible=%.2f stage=%d beats=%lu step=%u/%u stretch=%+d phrase=%u drops=%lu",
                 paletteName.text, double(visible), stage, (unsigned long)clock.beats, unsigned(steps.beat() + 1),
                 unsigned(steps.length()), int(steps.stretch()), unsigned(audio.beatInPhrase()),
                 (unsigned long)steps.restartCount());
        debug(audio, detail);
        showCube();
    }
}

// 15. Checker Bloom (a hollow checkerboard ball sized by song-range
// loudness) was removed 2026-12-01 in favor of the planet cards (17.); in git.

// 16. Crystal (owner, 2026-12-01; replaced the original Crystal; head of the
// deck). A crystal and its negative space, made and unmade every 32 beats,
// four phases of 8 beats, one layer per beat; the second half mirrors the
// first (owner, 2026-12-01, final):
//   1-8   The crystal (an octahedron in 1.5-light layers) grows from its
//         seed until its points reach the outer faces (1-6), rests (7-8).
//   9-16  The 8 corner tetrahedra it leaves empty grow in from the corners
//         all the way to the crystal, no gap (9-14), rest full (15-16).
//   17-24 Rest full (17-18; with 15-16, four beats of the inner pulse
//         around beat 16), then the tetrahedra melt back (19-24).
//   25-32 The crystal rests (25-26), then is unmade (27-32); the seed
//         shows on beat 32 only.
// One white pulse on every beat, rests included.
// White pulses on every beat, rests included (owner: a beat with nothing
// happening reads as dead): the crystal's outer surface, the tetrahedra's
// inner surface and, when both are gone, the seed. At full size the
// tetrahedra's inner surface lies against the crystal's faces, so the
// crystal seems to pulse white deep inside the cube (owner's favorite).
// Colors: bands by layer, each layer keeping its color for the whole cycle;
// the next cycle starts from a new place in the palette; one random palette
// per visit; the tetrahedra use the other half of it. Volume plays no part. Idea from hex-wall's
// snowflake pattern (concept only). Earlier versions (volume-sized crystal;
// crystal kept while the corners cycle; a dark gap between them) are in git.
// Elastic (owner, 2026-12-04; the try set's Crystal Elastic replaced the
// shared-beat-count version, which is in git): the four phases run on
// PhraseSteps from "crystal grows" when the card starts. Growth and melting
// stay one layer per beat; only the rests stretch or shrink (0-6 beats), so
// each phase lands on beat 1 of the phrase without skipping, and a drop
// restarts at "crystal grows".
void Audio::crystal() {
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    PaletteUtils::logPalette("Crystal");
    PaletteName paletteName;
    paletteName.note();
    BeatCounter clock;
    uint32_t lastMs = millis();
    // Geometry in L1 distance from the center (sum of |axis offset|), lights.
    const float minHalf = fminf(RNDR_CX, fminf(RNDR_CY, RNDR_CZ));
    const float cornerFar = RNDR_CX + RNDR_CY + RNDR_CZ;    // L1 of a corner light.
    const float maxEdge = minHalf + 1.0f + 0.01f;            // Points on the face lights.
    const int full = max(1, int(ceilf(maxEdge / 1.5f - 0.5f - 0.01f)));
    const float cornerStep = (cornerFar - maxEdge) / full;   // Same beat count as the crystal.
    // Nominally a 32-beat cycle (owner, 2026-12-01: multi-step cycles total
    // a multiple of 8, phases on 8-beat lines): four phases of 8 beats, each
    // 6 steps (one layer per beat) then 2 beats of rest.
    static const char *const phases[] = {"crystal grows", "corners grow", "corners melt", "crystal unmade"};
    int phase = 0, crystal = 0, corners = 0;
    PhraseSteps steps;
    bool stepsStarted = false;
    PhraseSteps::Limits limits;
    limits.shortest = uint8_t(full);      // Growth or melt alone, no rest ...
    limits.longest = uint8_t(full + 6);   // ... up to 6 rest beats.
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        elapsedSeconds(lastMs);
        clock.update(audio);
        if (!stepsStarted) steps.start(audio.beatInPhrase(), limits, audio.sectionCount);
        else steps.update(clock.tick, audio.beatInPhrase(), limits, audio.sectionCount);
        stepsStarted = true;
        phase = int(steps.cycleStep() % 4); // A drop restarts with "crystal grows".
        const int step = steps.beat() + 1;   // 1.. within the phase.
        // New colors per cycle and per drop.
        const uint8_t cycleShift = uint8_t((steps.cycleStep() / 4 + steps.restartCount()) * 40);
        const int restBefore = int(steps.length()) - full; // Melting phases rest first.
        // Mirrored (owner, 2026-12-01): building rests after each growth,
        // unbuilding rests before each melt, so the second half is the first
        // played backwards and the seed shows on beat 32 only.
        switch (phase) {
        case 0: crystal = min(step, full); corners = 0; break;
        case 1: crystal = full; corners = min(step, full); break;
        case 2: crystal = full; corners = max(0, min(full, full - (step - restBefore))); break;
        default: crystal = max(0, min(full, full - (step - restBefore))); corners = 0; break;
        }
        const bool resting = (phase < 2) ? step > full : step <= restBefore;
        const float newest = fmaxf(0.0f, 1.0f - clock.fraction * 2.0f); // One white pulse per beat.
        const float crystalEdge = fminf((crystal + 0.5f) * 1.5f, maxEdge);
        clearAll();
        for (int x = 0; x < RNDR_X; ++x)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int z = 0; z < RNDR_Z; ++z) {
                    const float l1 = fabsf(x - RNDR_CX) + fabsf(y - RNDR_CY) + fabsf(z - RNDR_CZ);
                    float layer, size;
                    uint8_t offset = 0;
                    bool surface;
                    if (crystal > 0 && l1 <= crystalEdge) {
                        layer = l1 / 1.5f;
                        size = float(crystal);
                        // Every beat, rests included (owner: no dead beats).
                        surface = layer > size - 0.6f;
                    } else {
                        if (corners == 0 || l1 <= maxEdge) continue;
                        // Distance from the nearest corner, in corner layers.
                        const float c = float(min(x, RNDR_X - 1 - x) + min(y, RNDR_Y - 1 - y) + min(z, RNDR_Z - 1 - z));
                        layer = c / cornerStep;
                        size = float(corners);
                        if (layer >= size) continue;
                        offset = 128; // The other half of the palette.
                        surface = layer > size - 1.0f; // Every beat: the inner pulse.
                    }
                    // Fixed for the whole cycle: a layer keeps its color from
                    // birth to unmaking (owner, 2026-12-01: colors drifting in
                    // parts that were not changing were a distraction). Each
                    // new 32-beat cycle starts from a new place in the palette.
                    CRGB color = paletteColor(palette, uint8_t(uint8_t(layer * 24 + cycleShift) + offset));
                    if (surface) color += scaled(CRGB(255, 255, 255), 0.6f * newest);
                    plot(x, y, z, scaled(color, 0.45f + 0.55f * fminf(1.0f, layer / fmaxf(1.0f, size))));
                }
        if (crystal == 0 && corners == 0) {
            // The seed pulses white on the beat too, so the rest is never dead.
            CRGB seed = scaled(paletteColor(palette, uint8_t(0)), 0.5f);
            seed += scaled(CRGB(255, 255, 255), 0.6f * newest);
            GeometryEngine::rasterFastBox(RNDR_CX - 0.5f, RNDR_CY - 0.5f, RNDR_CZ - 0.5f, RNDR_CX + 0.5f, RNDR_CY + 0.5f,
                                          RNDR_CZ + 0.5f, RENDER_SOLID, [&](uint8_t x, uint8_t y, uint8_t z) {
                setVoxel(x, y, z, seed);
            });
        }
        char detail[200];
        snprintf(detail, sizeof(detail),
                 "Crystal palette=%s phase=%s%s crystal=%d corners=%d/%d beats=%lu step=%d/%u stretch=%+d phrase=%u drops=%lu",
                 paletteName.text, phases[phase], resting ? " (rest)" : "", crystal, corners, full,
                 (unsigned long)clock.beats, step, unsigned(steps.length()), int(steps.stretch()),
                 unsigned(audio.beatInPhrase()), (unsigned long)steps.restartCount());
        debug(audio, detail);
        showCube();
    }
}

// 17. Tile Planet (owner, 2026-12-01; idea from Synesthesia's HEXOplanet by
// Aiekick, concept only, its code is CC BY-NC-SA). A ball of radius 6 that
// spins steadily about an axis tilted 35 degrees from vertical, the axis
// itself circling slowly, so every side passes every viewer and the turning
// is plain to see: the surface moves about 4 lights a second when quiet, up
// to about 8 when loud, and rising columns sweep sideways as they go out.
// It always tumbles, rising tiles included. Its surface is tiled 4x4 on
// each of the six cube-sphere faces into four groups. On each beat one
// group's tiles rise outward as columns: up in the first 0.2 beat, back
// down by 0.8 beat, the groups taking turns (4 beats a round). Song-range
// loudness sets how far the columns reach (1 to 3.5 lights).
// Colors (owner, 2026-12-04: Tile Planet Palette Rainbow won and took the
// name): a texture painted on the ball in the planet's own frame, so it
// tumbles with it, each column carrying the color of the surface spot it
// rises from. Shader, one of four at random (owner's list): Uniform Cycle
// (one color shifting over time), Spatial Gradient (a frozen 3D map),
// Linear Flow (moving waves of the palette) or Hiphotic (its own HSV math);
// the palette from the full pool (Hiphotic: native HSV). A rising tile
// turns one solid color, the hue of a rainbow that cycles all the time (a
// turn in ~2.6 s), taken as it starts to rise and held until it lands. All
// colors lifted to full value (rule 19); shader, palette and the lift
// color are named in the debug line.
// History: began (2026-12-01) as a 3x3, radius-5 ball with a white flash on
// the columns, then the wider Hexoplanet; at radius 6 the 3x3 tiles
// flattened against the walls as comically big slabs, so 4x4 tiles won.
// The slow three-axis tumble read as no movement (2026-12-02), so it spins
// about the tilted axis. Until 2026-12-04 the groups wore four Rainbow or
// Party colors, handing off every 8 beats (in git); the same day's trials
// Palette Raise (the texture itself rising) and the still-ball Flow and
// Cycle were removed.
void Audio::tilePlanet() {
    const char *const name = "Tile Planet";
    static const ShaderMode shaders[] = {MODE_UNIFORM_CYCLE, MODE_SPATIAL_GRADIENT, MODE_LINEAR_FLOW, MODE_HIPHOTIC};
    const ShaderMode shader = shaders[random(4)];
    const CRGBPalette16 palette = PaletteUtils::getSmartPalette(shader, true);
    PaletteUtils::logTexture(name, shader, PaletteUtils::lastPaletteDescription());
    PaletteName paletteName;
    paletteName.note();
    TextureState texture(shader, palette, 1.0f);
    BeatCounter clock;
    uint32_t lastMs = millis();
    constexpr int tiles = 4;            // Per cube-sphere face edge.
    constexpr float surface = 6.0f;     // Ball radius in lights.
    constexpr float tilt = 35.0f * PI / 180.0f;
    constexpr float spinQuiet = 40.0f, spinLoud = 80.0f; // Degrees a second.
    constexpr float axisTurn = 8.0f;                     // Degrees a second.
    constexpr float rainbowTurn = 100.0f;                // Palette steps a second (~2.6 s a turn).
    float spin = 0.0f, axisAngle = 0.0f, rainbow = 0.0f;
    CRGB lifted = CRGB::White;                           // Rainbow: the rising tile's held color.
    float level = sharedSongRange.level(float(RemoteInputs::audio().volumeSm));
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const uint32_t before = lastMs;
        const float seconds = elapsedSeconds(lastMs);
        texture.advance(uint32_t(lastMs - before));
        clock.update(audio);
        const float target = sharedSongRange.level(float(audio.volumeSm));
        level += (target - level) * fminf(1.0f, seconds * (target > level ? 6.0f : 2.0f));
        const float spinRate = spinQuiet + (spinLoud - spinQuiet) * level;
        spin = fmodf(spin + spinRate * seconds, 360.0f);
        axisAngle = fmodf(axisAngle + axisTurn * seconds, 360.0f);
        rainbow = fmodf(rainbow + rainbowTurn * seconds, 256.0f);
        if (clock.tick || !clock.started)
            lifted = PaletteUtils::fullValue(ColorFromPalette(RainbowColors_p, uint8_t(rainbow), 255, LINEARBLEND));
        const float phi = axisAngle * (PI / 180.0f), theta = -spin * (PI / 180.0f);
        const float kx = sinf(tilt) * cosf(phi), ky = sinf(tilt) * sinf(phi), kz = cosf(tilt);
        const float ct = cosf(theta), st = sinf(theta);
        const auto toPlanet = [&](float x, float y, float z) {
            const float dot = kx * x + ky * y + kz * z;
            return GeometryEngine::Point3{x * ct + (ky * z - kz * y) * st + kx * dot * (1.0f - ct),
                                          y * ct + (kz * x - kx * z) * st + ky * dot * (1.0f - ct),
                                          z * ct + (kx * y - ky * x) * st + kz * dot * (1.0f - ct)};
        };
        const auto texel = [](float c, float center, int size) {
            return uint8_t(constrain(int(lroundf(c + center)), 0, size - 1));
        };
        const int active = int(clock.beats % 4);
        const float f = clock.fraction;
        const float rise = audio.volumeSm > 2 ? (f < 0.2f ? smoothStep(f / 0.2f) : 1.0f - smoothStep((f - 0.2f) / 0.6f)) : 0.0f;
        const float height = (1.0f + 2.5f * level) * rise;
        clearAll();
        for (int z = 0; z < RNDR_Z; ++z)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int x = 0; x < RNDR_X; ++x) {
                    const GeometryEngine::Point3 p = toPlanet(x - RNDR_CX, y - RNDR_CY, z - RNDR_CZ);
                    const float r = sqrtf(p.x * p.x + p.y * p.y + p.z * p.z);
                    if (r < surface - 1.0f || r > surface + 3.6f) continue;
                    const float ax = fabsf(p.x), ay = fabsf(p.y), az = fabsf(p.z);
                    float u, v;
                    int face;
                    if (ax >= ay && ax >= az) { face = p.x > 0 ? 0 : 1; u = p.y / ax; v = p.z / ax; }
                    else if (ay >= az) { face = p.y > 0 ? 2 : 3; u = p.x / ay; v = p.z / ay; }
                    else { face = p.z > 0 ? 4 : 5; u = p.x / az; v = p.y / az; }
                    const int iu = min(tiles - 1, int((u + 1.0f) * 0.5f * tiles));
                    const int iv = min(tiles - 1, int((v + 1.0f) * 0.5f * tiles));
                    const int group = ((iu + face) & 1) + 2 * ((iv + (face >> 1)) & 1);
                    const bool rising = group == active && height > 0.0f;
                    if (r > surface + (rising ? height : 0.0f)) continue;
                    if (rising) {
                        plot(x, y, z, lifted);
                        continue;
                    }
                    // The surface spot under this light, in the planet's frame.
                    const float s = surface / fmaxf(r, 0.01f);
                    const CRGB color = texture.getColor(texel(p.x * s, RNDR_CX, RNDR_X), texel(p.y * s, RNDR_CY, RNDR_Y),
                                                        texel(p.z * s, RNDR_CZ, RNDR_Z));
                    plot(x, y, z, PaletteUtils::fullValue(color));
                }
        char detail[200];
        snprintf(detail, sizeof(detail), "%s shader=%s palette=%s (full value) lift=%s group=%d height=%.1f spin=%.0f/s level=%.2f beats=%lu",
                 name, PaletteUtils::shaderName(shader), paletteName.text,
                 "solid Rainbow cycle", active, double(height), double(spinRate), double(level),
                 (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

// 18. Rotating Planes (owner, 2026-12-01; trial at the head of the deck): a
// port of Cube Light's rotating-planes pattern (pat_rotating_planes.cpp;
// MIT, see 9.) with the owner's settings: 4 planes, rotation 0.05 rev/s,
// sweep 0.12, thickness 0.4, audio thickness gain 1.5, level -> speed 2.4,
// beat -> speed kick 5.9, level -> sweep 2.5, beat -> sweep kick 6.0,
// rainbow colors (our RainbowColors_p; each plane its own eighth-way hue).
// Each plane's normal turns around the vertical axis while tilting, the
// planes offset a quarter turn apart, and each slides back and forth through
// the cube. Loudness speeds the turning and sliding and fattens the planes;
// each beat kicks both (Cube Light's own bass-onset beat from the shared
// CubeLightAudio, decaying over 0.25 s). Sizes scaled from Cube Light's
// 10^3 (x1.6). Where planes cross, the brighter color wins. The planes fade
// across their thickness, as in Cube Light: a good reason for the soft edge,
// since a moving plane with a hard edge would pop lights on and off.
namespace {
    // Rotating Planes' look, stepped once a frame: shared by the card and
    // the Lattice Mix guest (which keeps one, so its planes carry on).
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
                            const float d = fabsf(ux * (x - RNDR_CX) + uy * (y - RNDR_CY) + uz * (z - RNDR_CZ) - offset);
                            if (d > thickness) continue;
                            maxVoxel(x, y, z, scaled(colors[pi], 1.0f - d / thickness));
                        }
            }
        }
    };
}

void Audio::rotatingPlanes() {
    PaletteUtils::logColor("Rotating Planes", "Rainbow, one hue per plane");
    RotatingPlanesLook look;
    uint32_t lastMs = millis();
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float dt = elapsedSeconds(lastMs);
        look.step(audio, dt);
        clearAll();
        look.draw();
        char detail[112];
        snprintf(detail, sizeof(detail), "Rotating Planes palette=Rainbow thick=%.1f rot=%.2f sweep=%.2f beat=%.2f",
                 double(look.thickness), double(look.rotRate), double(look.sweepRate), double(look.beat));
        debug(audio, detail);
        showCube();
    }
}

// Arms card (owner, 2026-12-01): Rotating Planes' audio scheme applied to
// Vector Arms (19. below). The original (Streamers::animateVectorArms) looks
// as before. Pinwheel Arms Audio was removed 2026-12-03; its layout table
// stays in PinwheelLayout.h for Swirls.

// 19. Vector Arms Audio (owner, 2026-12-01; trial): Vector Arms (Streamers)
// with the music on its own path. 8 rainbow rays run from an origin
// wandering near the middle (+-2 lights across, the full height) to tips
// wandering the whole cube, as the original at the animation deck's effect
// speed 132, with its trails.
// Beat (owner, 2026-12-03, after Rotating Planes): the wander runs on a
// musical clock that idles at 0.4x the original speed and lurches on each
// beat (+3x on Cube Light's bass-onset envelope, gone in 0.25 s), so the
// rays step a couple of lights forward along the path they already follow,
// then nearly pause; the average stays close to the original's speed. At
// 16 lights a smooth speed change moves things less than a light and the
// beat vanishes, so the motion is concentrated into the beat.
// Each ray is GeometryEngine's anti-aliased line (a solid core with a
// one-light soft edge; owner, 2026-12-03: use the AA line, not a halo) at a
// fixed 0.2-light core radius. Loudness no longer thickens the rays (owner,
// 2026-12-03, final regression; it was 0.2-0.75 by song-range loudness,
// first 0.4-1.5, too blurry). History: x2.4 loud / x5.9 beat on the wander swept too far; a
// music-driven loop at each tip with loudness-driven crisp thickness
// jittered ("spazzy", owner, 2026-12-03); a gentle 1-1.6x clock lost the
// beat entirely. Hues drift around the rainbow on the musical clock.
void Audio::vectorArms() {
    PaletteUtils::logColor("Vector Arms Audio", "Rainbow, one hue per ray, drifting");
    const int rays = max(1, int(sqrtf(float(RNDR_X * RNDR_Y * RNDR_Z)) / 8.0f));
    // Original beatsin16 rates (BPM) at the animation deck's effect speed
    // 132, as cycles per second.
    constexpr float originHz[3] = {9 / 60.0f, 10 / 60.0f, 10 / 60.0f}, tipHz[3] = {13 / 60.0f, 12 / 60.0f, 11 / 60.0f};
    constexpr float idleRate = 0.4f, beatKick = 3.0f;
    const auto wave = [](float t, float hz, float phase, float low, float high) {
        return low + (high - low) * 0.5f * (1.0f + sinf(TwoPi * (hz * t + phase)));
    };
    uint32_t lastMs = millis();
    float t = 0.0f;     // Musical seconds: the original's clock, idling and lurching.
    clearAll();
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float dt = elapsedSeconds(lastMs);
        const float beat = sharedCubeLight.beat;
        const float rate = audio.volumeSm > 2 ? idleRate + beatKick * beat : idleRate;
        t += rate * dt;
        // Fixed thickness (owner, 2026-12-03): volume no longer thickens the
        // arms; the beat lurch is the card's music response.
        constexpr float radius = 0.2f; // AA line core radius, lights.
        fadeAll(55);
        const GeometryEngine::Point3 origin{wave(t, originHz[0], 0.0f, RNDR_CX - 2.0f, RNDR_CX + 2.0f),
                                            wave(t, originHz[1], 0.0f, RNDR_CY - 2.0f, RNDR_CY + 2.0f),
                                            wave(t, originHz[2], 0.0f, 0.0f, RNDR_Z - 1.0f)};
        const uint8_t drift = uint8_t(uint32_t(t * 40.0f));
        for (int i = 0; i < rays; ++i) {
            // The original's per-ray phases (fractions of a cycle).
            const float px = i * 0.09375f, py = i * 0.140625f, pz = i * 0.1875f + 0.25f;
            const GeometryEngine::Point3 tip{wave(t, tipHz[0], px, 0.0f, RNDR_X - 1.0f),
                                             wave(t, tipHz[1], py, 0.0f, RNDR_Y - 1.0f),
                                             wave(t, tipHz[2], pz, 0.0f, RNDR_Z - 1.0f)};
            GeometryEngine::drawSdfLine3D(origin.x, origin.y, origin.z, tip.x, tip.y, tip.z, radius,
                ColorFromPalette(RainbowColors_p, uint8_t(i * 256 / rays + drift), 255, LINEARBLEND), false, true);
        }
        char detail[128];
        snprintf(detail, sizeof(detail), "Vector Arms Audio palette=Rainbow rays=%d thick=%.1f rate=%.2f beat=%.2f",
                 rays, double(2.0f * radius), double(rate), double(beat));
        debug(audio, detail);
        showCube();
    }
}

// 20. Pinwheel Arms Audio was removed 2026-12-03 with Pinwheel Arms from
// the audio deck (the original motion is already outstanding); in git.

// 21. Air Dancers (owner idea, 2026-12-03): the car-lot inflatable tube men,
// after Bouncing Balls Wave's appeal: the motion comes from physics, the
// music only feeds it energy on a tempo-tuned schedule. Each tube is a chain
// of light masses (Verlet) pinned at its blower: gravity pulls it down, air
// pressure inside pushes each joint toward the line of the segment below it
// (straightening) and out of the top. A sharp fold chokes the air above it,
// so the top falls limp while pressure builds below (the tube's own vent is
// shut), then the fold pops open and the top whips back up: the flail is
// emergent, not scripted. The blower: song-range loudness keeps a steady
// share of air, and every 2 beats a puff (sized by loudness, varied across
// the tubes by a slowly turning wave, as Bouncing Balls Wave's kicks) stands
// them up; between puffs they sag and fold. Gravity follows the tempo, so a
// tube flops over in about the 2 beats between puffs. A slow turning breeze
// gives the folds a common lean. Silence: the blower stops and the tubes lie
// flopped where they fell (still lit: the cube isn't dead).
// One card, "Air Dancer" (owner, 2026-12-03): 6 full-height tubes standing
// in a ring on the floor, with Pinwheel Arms' color rule and thickness:
// each dancer one solid rainbow hue, evenly spaced and drifting together at
// Pinwheel's 21 hue steps a second; each segment GeometryEngine's
// anti-aliased line at Pinwheel Arms' radius 0.24 (soft edge by request).
// Auditioned and removed 2026-12-03 (in git): "Air Dancers" (tubes rooted at
// the center along +-X, +-Y, +-Z, Pinwheel's 6-arm layout) and the crisp,
// random-palette floor ring ("Air Dancer Lot").
namespace {
    struct AirTube {
        static constexpr int MaxNodes = 12;
        using P = GeometryEngine::Point3;
        int nodes = 0;
        float seg = 1.0f;
        P p[MaxNodes], prev[MaxNodes];
        float pressure = 0.0f, open = 1.0f;
        void reset(P base, P dir, int count, float length) {
            nodes = count < MaxNodes ? count : MaxNodes;
            seg = length;
            for (int i = 0; i < nodes; ++i) p[i] = prev[i] = {base.x + dir.x * seg * i, base.y + dir.y * seg * i, base.z + dir.z * seg * i};
            pressure = 0.0f;
        }
        static P unit(P a, P b) {
            const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
            const float l = sqrtf(dx * dx + dy * dy + dz * dz);
            return l > 1e-4f ? P{dx / l, dy / l, dz / l} : P{0, 0, 1};
        }
        // One physics step. `blower` 0..~1.5 is the air pushed in; `wind` an
        // acceleration (lights/s^2); `gravity` lights/s^2.
        void step(float dt, float blower, P wind, float gravity) {
            constexpr float fill = 12.0f, vent = 6.0f;    // Per second: air in, air out of an open top.
            constexpr float stiffness = 2000.0f, fabric = 10.0f; // Straightening per unit pressure; limp fabric's own.
            constexpr float thrust = 30.0f, damping = 4.0f;
            pressure += ((blower - pressure) * fill - vent * open * pressure) * dt;
            pressure = fmaxf(0.0f, pressure);
            // Air reaching each joint: a fold sharper than ~55 degrees starts
            // to choke it, past ~110 degrees it is shut.
            float q[MaxNodes];
            q[0] = q[1] = pressure;
            P u[MaxNodes];
            for (int i = 1; i < nodes; ++i) u[i] = unit(p[i - 1], p[i]);
            for (int i = 2; i < nodes; ++i) {
                const float c = u[i - 1].x * u[i].x + u[i - 1].y * u[i].y + u[i - 1].z * u[i].z;
                q[i] = q[i - 1] * smoothStep((c + 0.35f) / 0.9f);
            }
            open = pressure > 1e-3f ? q[nodes - 1] / pressure : 1.0f;
            const float keep = fmaxf(0.0f, 1.0f - damping * dt);
            for (int i = 2; i < nodes; ++i) {
                const P &d = u[i - 1];
                const P target{p[i - 1].x + d.x * seg, p[i - 1].y + d.y * seg, p[i - 1].z + d.z * seg};
                const float k = fabric + stiffness * q[i - 1]; // The air below a fold pushes it open.
                P a{wind.x + k * (target.x - p[i].x), wind.y + k * (target.y - p[i].y), -gravity + wind.z + k * (target.z - p[i].z)};
                if (i == nodes - 1) { a.x += thrust * q[i] * u[i].x; a.y += thrust * q[i] * u[i].y; a.z += thrust * q[i] * u[i].z; }
                const P v{(p[i].x - prev[i].x) * keep, (p[i].y - prev[i].y) * keep, (p[i].z - prev[i].z) * keep};
                prev[i] = p[i];
                p[i] = {p[i].x + v.x + a.x * dt * dt, p[i].y + v.y + a.y * dt * dt, p[i].z + v.z + a.z * dt * dt};
            }
            // Segment lengths (nodes 0 and 1 are the fixed nozzle), then the cube's walls.
            for (int pass = 0; pass < 6; ++pass)
                for (int i = 2; i < nodes; ++i) {
                    const P d = unit(p[i - 1], p[i]);
                    const P want{p[i - 1].x + d.x * seg, p[i - 1].y + d.y * seg, p[i - 1].z + d.z * seg};
                    if (i == 2) { p[i] = want; continue; }
                    const P mid{(p[i].x - want.x) * 0.5f, (p[i].y - want.y) * 0.5f, (p[i].z - want.z) * 0.5f};
                    p[i] = {want.x + mid.x, want.y + mid.y, want.z + mid.z};
                    p[i - 1] = {p[i - 1].x + mid.x, p[i - 1].y + mid.y, p[i - 1].z + mid.z};
                }
            for (int i = 2; i < nodes; ++i) {
                p[i].x = fminf(RNDR_X - 1.0f, fmaxf(0.0f, p[i].x));
                p[i].y = fminf(RNDR_Y - 1.0f, fmaxf(0.0f, p[i].y));
                p[i].z = fminf(RNDR_Z - 1.0f, fmaxf(0.0f, p[i].z));
            }
        }
    };

}

// Complete (owner, 2026-12-03): the Bright audition won and took the name.
// As tall and bright as the cube allows: colors lifted to full value
// (paletteColor; the raw Rainbow palette peaks at 67% on orange, yellow,
// teal and purple, "very obvious" on the dancers), the AA core 0.24 (a 0.5
// core was tried and removed), tubes 15 lights long (to the top row; was
// 14.5), puffs 1.0 + 2.0 x loudness^2 (was 0.9 + 0.9 x loudness), so loud
// beats reach the top (sim: ~14.6 of 15) while typical ones stay near
// 12-13. The plain version is in git.
// Air Dancer No Audio (a constant blower and gusty wind; the same physics
// flails on its own) was removed 2026-12-03: "the chaos isn't entertaining
// without the music" (owner). In git.
void Audio::airDancer() {
    using P = GeometryEngine::Point3;
    const char *const name = "Air Dancer";
    constexpr int tubes = 6;
    const CRGBPalette16 palette = RainbowColors_p;
    PaletteUtils::logColor(name, "Rainbow, one hue per dancer, drifting (Pinwheel Arms' rule)");
    const uint32_t startMs = millis();
    AirTube tube[tubes];
    float angle[tubes];
    const float span = float(min(RNDR_X, min(RNDR_Y, RNDR_Z)));
    for (int i = 0; i < tubes; ++i) {
        angle[i] = TwoPi * i / tubes;
        const float r = 0.28f * span;
        tube[i].reset({RNDR_CX + r * cosf(angle[i]), RNDR_CY + r * sinf(angle[i]), 0.0f}, {0, 0, 1}, 10,
                      (span - 1.0f) / 9.0f);
    }
    constexpr float radius = 0.24f; // Pinwheel Arms' core.
    BeatCounter clock;
    uint32_t lastMs = millis();
    float turn = random(628) / 100.0f, puff[tubes] = {}, steady = 0.0f;
    uint32_t puffs = 0;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        turn += 0.12f * seconds;
        const bool playing = audio.volumeSm > 2;
        const float bpm = audio.bpm > 0.0f ? fminf(200.0f, fmaxf(60.0f, audio.bpm)) : 120.0f;
        const float period = 2.0f * 60.0f / bpm; // Seconds between puffs.
        // Gravity on the tempo: a tube's length falls in about one puff period.
        const float gravity = 4.0f * span / (period * period);
        const float level = playing ? sharedSongRange.level(float(audio.volumeSm)) : 0.0f;
        steady += ((playing ? 0.05f + 0.15f * level : 0.0f) - steady) * fminf(1.0f, seconds / 0.5f);
        if (playing && clock.tick && clock.beats % 2 == 0) {
            ++puffs;
            const float loud = pulseLevel(audio);
            const float strength = 1.0f + 2.0f * loud * loud;
            for (int i = 0; i < tubes; ++i) puff[i] = strength * (1.0f + 0.45f * sinf(angle[i] * 2.0f + turn * 3.0f));
        }
        const float puffFade = expf(-seconds / (0.15f * period));
        const P wind{0.12f * gravity * cosf(turn), 0.12f * gravity * sinf(turn), 0.0f};
        const int sub = max(1, int(ceilf(seconds * 240.0f)));
        float tipSum = 0.0f, blowSum = 0.0f;
        int folded = 0;
        for (int i = 0; i < tubes; ++i) {
            const float blower = steady + puff[i];
            for (int s = 0; s < sub; ++s) tube[i].step(seconds / sub, blower, wind, gravity);
            puff[i] *= puffFade;
            blowSum += blower;
            tipSum += tube[i].p[tube[i].nodes - 1].z;
            if (tube[i].open < 0.5f) ++folded;
        }
        clearAll();
        const uint8_t hue = uint8_t(uint32_t(millis() - startMs) * uint64_t(21) / 1000); // Pinwheel's drift.
        for (int i = 0; i < tubes; ++i)
            for (int n = 1; n < tube[i].nodes; ++n) {
                const P &a = tube[i].p[n - 1], &b = tube[i].p[n];
                const uint8_t index = uint8_t(hue + i * 256 / tubes);
                GeometryEngine::drawSdfLine3D(a.x, a.y, a.z, b.x, b.y, b.z, radius,
                    paletteColor(palette, index), false, true);
            }
        char detail[144];
        snprintf(detail, sizeof(detail), "%s palette=Rainbow per dancer full value hue=%u puffs=%lu blower=%.2f tip=%.1f folded=%d level=%.2f beats=%lu",
                 name, unsigned(hue), (unsigned long)puffs, double(blowSum / tubes), double(tipSum / tubes), folded,
                 double(level), (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

// Try set (owner, 2026-12-04; protocol v8): voice cards. Both need the
// command board's voice level and syllable count; with "voice off" (or the
// OLD path) the voice parts stay at rest and only the beat parts play.
namespace {
    // New syllables since the last frame (the count wraps at 256).
    struct SyllableCounter {
        bool seen = false;
        uint8_t last = 0;
        uint32_t total = 0;
        unsigned update(const RemoteInputs::AudioFrame &audio) {
            if (!seen) {
                last = audio.syllableCount;
                seen = true;
            }
            const unsigned fresh = uint8_t(audio.syllableCount - last);
            last = audio.syllableCount;
            total += fresh;
            return fresh;
        }
    };
    float tempoBeatSeconds(const RemoteInputs::AudioFrame &audio) {
        const float bpm = audio.bpm > 0.0f ? fminf(200.0f, fmaxf(60.0f, audio.bpm)) : 120.0f;
        return 60.0f / bpm;
    }
}

// Voice Fountain: two performers. The beat sends a crisp ring across the
// floor pool (one palette color); the voice raises a fountain in the middle
// (a 2x2 column of the opposite color whose height springs to 1 + 13 x
// voice in ~0.3 s); each syllable throws two droplets from its top that arc
// out and fall back on the tempo's gravity (about a beat), splashing a light
// where they land. No voice: a stub of a fountain and the beat's rings.
void Audio::voiceFountain() {
    const char *const name = "Voice Fountain";
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    PaletteUtils::logPalette(name);
    PaletteName paletteName;
    paletteName.note();
    const uint8_t base = uint8_t(random(256));
    const CRGB pool = paletteColor(palette, base);
    const CRGB water = paletteColor(palette, uint8_t(base + 128));
    const CRGB spray = crossfade(water, CRGB(255, 255, 255), 0.4f);
    struct Droplet {
        float x, y, z, vx, vy, vz;
        bool live;
    };
    struct Splash {
        int x, y;
        float age;
        bool live;
    };
    constexpr int MaxDrops = 24;
    Droplet drops[MaxDrops] = {};
    Splash splashes[MaxDrops] = {};
    BeatCounter clock;
    SyllableCounter syllables;
    uint32_t lastMs = millis();
    float height = 1.0f, heightSpeed = 0.0f, ring = -1.0f;
    uint32_t rings = 0;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const bool playing = audio.volumeSm > 2;
        const float beatSeconds = tempoBeatSeconds(audio);
        if (clock.tick && playing) {
            ring = 0.0f;
            ++rings;
        }
        if (ring >= 0.0f) {
            ring += seconds / beatSeconds;
            if (ring > 0.9f) ring = -1.0f;
        }
        // Critically damped spring toward the voice's height.
        const float voice = playing ? audio.voiceLevel() : 0.0f;
        const float target = 1.0f + 13.0f * smoothStep((voice - 0.25f) / 0.6f);
        constexpr float omega = 12.0f;
        heightSpeed += (omega * omega * (target - height) - 2.0f * omega * heightSpeed) * seconds;
        height = constrain(height + heightSpeed * seconds, 0.5f, float(RNDR_Z - 1));
        // Syllables throw droplets from the top of the fountain.
        const float gravity = 16.0f / (beatSeconds * beatSeconds);
        const unsigned fresh = min(3u, syllables.update(audio));
        for (unsigned s = 0; s < fresh * 2; ++s) {
            for (Droplet &d : drops) {
                if (d.live) continue;
                const float heading = random(628) / 100.0f, speed = 6.0f + random(60) / 10.0f;
                d = {RNDR_CX, RNDR_CY, height, speed * cosf(heading), speed * sinf(heading),
                     2.0f + random(40) / 10.0f, true};
                break;
            }
        }
        int flying = 0;
        for (Droplet &d : drops) {
            if (!d.live) continue;
            d.vz -= gravity * seconds;
            d.x += d.vx * seconds;
            d.y += d.vy * seconds;
            d.z += d.vz * seconds;
            if (d.x < 0.0f || d.x > RNDR_X - 1.0f) { d.x = constrain(d.x, 0.0f, RNDR_X - 1.0f); d.vx = 0.0f; }
            if (d.y < 0.0f || d.y > RNDR_Y - 1.0f) { d.y = constrain(d.y, 0.0f, RNDR_Y - 1.0f); d.vy = 0.0f; }
            if (d.z <= 0.0f) {
                d.live = false;
                for (Splash &s : splashes) {
                    if (s.live) continue;
                    s = {int(lroundf(d.x)), int(lroundf(d.y)), 0.0f, true};
                    break;
                }
            } else {
                ++flying;
            }
        }
        clearAll();
        if (ring >= 0.0f) {
            const float radius = ring / 0.9f * 11.0f;
            const float light = 1.0f - 0.6f * ring / 0.9f;
            for (int x = 0; x < RNDR_X; ++x)
                for (int y = 0; y < RNDR_Y; ++y) {
                    const float d = hypotf(x - RNDR_CX, y - RNDR_CY);
                    if (fabsf(d - radius) < 0.5f) plot(x, y, 0, scaled(pool, light));
                }
        }
        for (Splash &s : splashes) {
            if (!s.live) continue;
            s.age += seconds;
            if (s.age >= 0.25f) s.live = false;
            else plot(s.x, s.y, 0, scaled(spray, 1.0f - s.age / 0.25f));
        }
        const int top = int(lroundf(height));
        for (int z = 0; z <= top; ++z)
            for (int dx = 0; dx < 2; ++dx)
                for (int dy = 0; dy < 2; ++dy) plot(RNDR_X / 2 - 1 + dx, RNDR_Y / 2 - 1 + dy, z, water);
        for (const Droplet &d : drops)
            if (d.live) plot(int(lroundf(d.x)), int(lroundf(d.y)), int(lroundf(d.z)), spray);
        char detail[176];
        snprintf(detail, sizeof(detail),
                 "%s palette=%s pool=%u water=%u voice=%.0f%% height=%.1f syllables=%lu drops=%d rings=%lu",
                 name, paletteName.text, unsigned(base), unsigned(uint8_t(base + 128)), double(voice * 100.0f),
                 double(height), (unsigned long)syllables.total, flying, (unsigned long)rings);
        debug(audio, detail);
        showCube();
    }
}

// Syllable Sparks: a ring at mid height (the mouth) turns slowly, swells
// with the voice (radius 2.5 -> 5.5) and kicks out 1.5 lights on every beat
// (no dead beats). Each syllable fires a spark (two when the voice is
// strong) from the ring, outward and a little up, slowing with drag, a
// 3-light trail behind it, gone in ~0.9 s or at a wall. Each syllable moves
// the spark color 9 steps along the palette, so a sung line paints a run
// of colors.
void Audio::syllableSparks() {
    const char *const name = "Syllable Sparks";
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    PaletteUtils::logPalette(name);
    PaletteName paletteName;
    paletteName.note();
    const uint8_t base = uint8_t(random(256));
    const CRGB mouth = paletteColor(palette, base);
    struct Spark {
        float x, y, z, vx, vy, vz, age;
        CRGB color;
        bool live;
    };
    constexpr int MaxSparks = 32;
    Spark sparks[MaxSparks] = {};
    BeatCounter clock;
    SyllableCounter syllables;
    uint32_t lastMs = millis();
    float turn = random(628) / 100.0f, kick = 0.0f, swell = 0.0f;
    const int ringZ = RNDR_Z / 2 - 1;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const bool playing = audio.volumeSm > 2;
        const float voice = playing ? audio.voiceLevel() : 0.0f;
        turn += 0.25f * seconds;
        kick *= expf(-seconds / 0.12f);
        if (clock.tick && playing) kick = 1.0f;
        swell += (smoothStep((voice - 0.25f) / 0.6f) - swell) * fminf(1.0f, seconds / 0.2f);
        const float radius = 2.5f + 3.0f * swell + 1.5f * kick;
        const unsigned fresh = min(3u, syllables.update(audio));
        for (unsigned s = 0; s < fresh; ++s) {
            const int count = voice > 0.75f ? 2 : 1;
            const uint8_t index = uint8_t(base + 128 + 9 * (syllables.total - fresh + s));
            for (int c = 0; c < count; ++c) {
                for (Spark &k : sparks) {
                    if (k.live) continue;
                    const float a = random(628) / 100.0f;
                    const float speed = 9.0f + random(40) / 10.0f;
                    k = {RNDR_CX + radius * cosf(a), RNDR_CY + radius * sinf(a), float(ringZ), speed * cosf(a),
                         speed * sinf(a), 1.5f + random(30) / 10.0f, 0.0f, paletteColor(palette, index), true};
                    break;
                }
            }
        }
        clearAll();
        // The ring: one light per step around it, crisp.
        const int steps = max(12, int(TwoPi * radius * 1.5f));
        for (int i = 0; i < steps; ++i) {
            const float a = turn + TwoPi * i / steps;
            plot(int(lroundf(RNDR_CX + radius * cosf(a))), int(lroundf(RNDR_CY + radius * sinf(a))), ringZ, mouth);
        }
        int live = 0;
        const float drag = expf(-seconds / 0.35f);
        for (Spark &k : sparks) {
            if (!k.live) continue;
            k.age += seconds;
            k.vx *= drag;
            k.vy *= drag;
            k.vz *= drag;
            k.x += k.vx * seconds;
            k.y += k.vy * seconds;
            k.z += k.vz * seconds;
            if (k.age > 0.9f || k.x < -0.5f || k.y < -0.5f || k.z < -0.5f || k.x > RNDR_X - 0.5f ||
                k.y > RNDR_Y - 0.5f || k.z > RNDR_Z - 0.5f) {
                k.live = false;
                continue;
            }
            ++live;
            const float fade = 1.0f - k.age / 0.9f;
            const float speed = sqrtf(k.vx * k.vx + k.vy * k.vy + k.vz * k.vz);
            const float ux = speed > 0.01f ? k.vx / speed : 0.0f, uy = speed > 0.01f ? k.vy / speed : 0.0f,
                        uz = speed > 0.01f ? k.vz / speed : 0.0f;
            static const float trail[4] = {1.0f, 0.6f, 0.35f, 0.2f};
            for (int t = 3; t >= 0; --t)
                plot(int(lroundf(k.x - ux * t)), int(lroundf(k.y - uy * t)), int(lroundf(k.z - uz * t)),
                     scaled(k.color, fade * trail[t]));
        }
        char detail[176];
        snprintf(detail, sizeof(detail), "%s palette=%s mouth=%u sparks from %u by 9 voice=%.0f%% radius=%.1f syllables=%lu live=%d",
                 name, paletteName.text, unsigned(base), unsigned(uint8_t(base + 128)), double(voice * 100.0f),
                 double(radius), (unsigned long)syllables.total, live);
        debug(audio, detail);
        showCube();
    }
}

// Lattice pictures (owner, 2026-12-04, after the Apotheneum video at
// 1:10-1:20, where every hit cuts to a NEW picture: the cut is the beat).
// Its cross hatch is lines on a surface; Tartan's crossing planes failed
// here because a plane in a 16^3 volume is a wall (256 lights) that hides
// everything behind it, lit 23-89% of the cube and drifting. So the cross
// hatch here is made of rods, not planes: a sparse lattice of crisp
// one-light rods along two of the three axes (three read as chaos, owner),
// spacing 3-5, see-through from every side, each rod its own full-value
// Rainbow hue. Used by the Lattice card below.
//   Motions alternate (owner, 2026-12-04, after an 8-beat audition of each;
//     Orbit, the lattice circling, was dropped): slide or scissor (a coin
//     flip), then sway, then slide or scissor ... All on the beat clock:
//       Slide: the whole lattice glides one spacing per 2 beats in a random
//         direction: along one axis or a diagonal of two, either way, never
//         along a rod set's own length (it would not move).
//       Scissor: the two rod sets glide opposite ways, each across a random
//         one of its cross axes, one spacing per 2 beats.
//       Sway: each rod sways sideways in a sine (1.5 lights), neighbors out
//         of phase, one swing per 2 beats.
//     Rods always stay straight (a Snake motion that bent them was
//     dropped): every motion moves a whole rod sideways. Positions round to
//     whole lights (crisp) and wrap around the cube. The serial log names
//     each picture's motion and direction.
namespace {
    // One lattice picture: new rods and a motion, drawn at `t` beats since
    // it was rolled.
    struct LatticePicture {
        enum Motion { Slide, Scissor, Sway };
        int spacing = 4, motion = Sway, off = 2, offset[3] = {0, 0, 0};
        bool axisOn[3] = {true, true, false};
        int8_t glideDir[3][3] = {}; // Per rod axis: world direction it glides (Slide, Scissor).
        char directionText[32] = "";
        uint8_t hueStart = 0, hueStep = 32;
        static char axisName(int a) { return a == 0 ? 'x' : (a == 1 ? 'y' : 'z'); }
        static const char *motionName(int m) {
            static const char *const names[] = {"slide", "scissor", "sway"};
            return names[m];
        }
        void roll(int nextMotion) {
            // New rods: a new spacing (never the same twice running).
            const int oldSpacing = spacing;
            do spacing = 3 + int(random(3));
            while (spacing == oldSpacing);
            off = int(random(3)); // The axis with no rods.
            for (int a = 0; a < 3; ++a) {
                axisOn[a] = a != off;
                offset[a] = int(random(spacing));
            }
            hueStart = uint8_t(random(256));
            hueStep = uint8_t(24 + random(40));
            motion = nextMotion;
            memset(glideDir, 0, sizeof(glideDir));
            directionText[0] = 0;
            if (motion == Slide) {
                // One world direction for the whole lattice: an axis or a
                // diagonal of two, never along a rod set's own length.
                int8_t d[3];
                for (;;) {
                    for (int k = 0; k < 3; ++k) d[k] = int8_t(int(random(3)) - 1);
                    if (d[0] == 0 && d[1] == 0 && d[2] == 0) continue;
                    if (d[0] && d[1] && d[2]) continue; // Axis or two-axis diagonal only.
                    bool movesAll = true;
                    for (int a = 0; a < 3; ++a) {
                        if (!axisOn[a]) continue;
                        const int b = (a + 1) % 3, c = (a + 2) % 3;
                        if (!d[b] && !d[c]) movesAll = false;
                    }
                    if (movesAll) break;
                }
                for (int a = 0; a < 3; ++a)
                    for (int k = 0; k < 3; ++k) glideDir[a][k] = d[k];
                int n = 0;
                for (int k = 0; k < 3; ++k)
                    if (d[k]) n += snprintf(directionText + n, sizeof(directionText) - n, "%c%c", d[k] > 0 ? '+' : '-', axisName(k));
            } else if (motion == Scissor) {
                // Each rod set across a random one of its cross axes; the
                // second set the opposite way.
                const int8_t sense = random(2) ? 1 : -1;
                int n = 0, set = 0;
                for (int a = 0; a < 3; ++a) {
                    if (!axisOn[a]) continue;
                    const int across = (a + 1 + int(random(2))) % 3;
                    const int8_t sign = set == 0 ? sense : int8_t(-sense);
                    glideDir[a][across] = sign;
                    n += snprintf(directionText + n, sizeof(directionText) - n, "%s%c-rods %c%c", set ? " " : "",
                                  axisName(a), sign > 0 ? '+' : '-', axisName(across));
                    ++set;
                }
            }
        }
        void log(const char *name, unsigned long picture) const {
            Serial.printf("%s | picture %lu | motion %s %s | spacing %d | rods %c %c | hue %u+%u\n", name, picture,
                          motionName(motion), directionText, spacing, axisName(off == 0 ? 1 : 0), axisName(off == 2 ? 1 : 2),
                          unsigned(hueStart), unsigned(hueStep));
        }
        // Draws at `t` beats since the roll; returns the lights drawn.
        unsigned draw(float t) const {
            const int size[3] = {RNDR_X, RNDR_Y, RNDR_Z};
            const float phase = TwoPi * t / 2.0f; // One turn per 2 beats.
            const float glide = float(spacing) * t / 2.0f;
            unsigned count = 0;
            for (int a = 0; a < 3; ++a) {
                if (!axisOn[a]) continue;
                const int b = (a + 1) % 3, c = (a + 2) % 3;
                for (int u = offset[b], ui = 0; u < size[b]; u += spacing, ++ui)
                    for (int v = offset[c], vi = 0; v < size[c]; v += spacing, ++vi) {
                        const uint8_t hue = uint8_t(hueStart + hueStep * ui + (hueStep / 2) * vi + 85 * a);
                        const CRGB color = PaletteUtils::fullValue(ColorFromPalette(RainbowColors_p, hue, 255, LINEARBLEND));
                        // Each motion moves the whole rod sideways: it stays straight.
                        float du = 0.0f, dv = 0.0f;
                        if (motion == Sway) du = 1.5f * sinf(phase + 1.3f * float(ui + vi));
                        else {
                            du = glide * float(glideDir[a][b]);
                            dv = glide * float(glideDir[a][c]);
                        }
                        int p[3];
                        p[b] = ((int(lroundf(float(u) + du)) % size[b]) + size[b]) % size[b];
                        p[c] = ((int(lroundf(float(v) + dv)) % size[c]) + size[c]) % size[c];
                        for (int w = 0; w < size[a]; ++w) {
                            p[a] = w;
                            plot(p[0], p[1], p[2], color);
                            ++count;
                        }
                    }
            }
            return count;
        }
    };

    // Beats since `fromBeat` on `clock` (its counter wraps at BeatCounter::wrap).
    float beatsSince(const BeatCounter &clock, uint32_t fromBeat) {
        return float((clock.beats + BeatCounter::wrap - fromBeat) % BeatCounter::wrap) + clock.fraction;
    }
}

// Lattice (trial, owner 2026-12-04/05): Lattice Flip and Lattice Mix merged
// into one card that follows the tempo (owner: the cuts are right above
// ~100 BPM; below it they feel frenetic).
//   Calm (the start, and below the tempo gate): one lattice moving
//     continuously, no black, new rods every 8 beats (on the phrase's
//     beat 1), the motion alternating slide or scissor, then sway.
//   Frenetic: each 8 beats, 4 of lattice flips (pictures on beats 1 and 3:
//     slide or scissor, then sway; each 1.75 beats on, then a quarter beat
//     of black, a clean cut) and 4 of a guest card's look, from a shuffled
//     bag (no repeat until each has played, never twice running). Guests
//     show a moment, not their build-up (no lone center shape):
//       Cube Division: 8 or 27 cells pulsing per beat (BeatPulse), crisp
//         wireframe boxes on the static Spatial Gradient, a new palette each visit.
//       Tetra Division: its 4 or 8 corner pyramids (either corner set),
//         pulsing per beat the same way, a new palette each visit.
//       Rotating Planes: the card's own look (RotatingPlanesLook), its
//         planes carrying on from the last visit.
//     The guests draw through the same code as their cards.
//   Tempo gate, with hysteresis so a ~100 BPM song does not flip-flop:
//     frenetic after the command board's tempo stays locked and above 104
//     for 4 beats, calm after it stays below 96 or unlocked for 8 beats.
//     Lock (owner, 2026-12-05): unlocked, the BPM is the tracker's guess;
//     on Enya it was locked 1-6% of the time and read 133-166 for 66-85. Either change waits for the
//     next bar line (beat 1 or 5 of the phrase) and starts with a lattice.
//     Tempo detection can read half or double time; the BPM is in the
//     debug line and the serial log to spot such songs.
// Phrase position from the command board when known, else the beat count.
// Earlier the same days: Lattice Flip alone (a new lattice each weak beat,
// 0.2 s then 1.75 beats on, random then alternating motions; Orbit and a
// rod-bending Snake dropped) and Lattice Mix (frenetic mode only).
namespace {
    // Cube Division's look without its pickup: `cells` per side, each a
    // crisp wireframe box at `size` (0..1) of its cell, `light` bright.
    void drawDivisionCells(int cells, float size, float light, const TextureState &texture) {
        const float dims[3] = {float(RNDR_X), float(RNDR_Y), float(RNDR_Z)};
        for (int i = 0; i < cells; ++i)
            for (int j = 0; j < cells; ++j)
                for (int k = 0; k < cells; ++k) {
                    const int index[3] = {i, j, k};
                    int lo[3], hi[3];
                    for (int a = 0; a < 3; ++a) {
                        const float cell = dims[a] / cells;
                        const float home = (index[a] + 0.5f) * cell - 0.5f;
                        // A dark light between neighbors keeps the shapes separate.
                        const float half = fmaxf(0.5f, (0.5f * cell - (cells > 1 ? 1.0f : 0.5f)) * size);
                        lo[a] = int(lroundf(home - half)); // Crisp: edges on lights.
                        hi[a] = max(lo[a] + 1, int(lroundf(home + half)));
                    }
                    shadedBox(lo[0], lo[1], lo[2], hi[0], hi[1], hi[2], RENDER_WIREFRAME, texture, light, false);
                }
    }
}

void Audio::lattice() {
    const char *const name = "Lattice";
    enum Guest { CubeGuest, TetraGuest, PlanesGuest, GuestCount };
    static const char *const guestNames[GuestCount] = {"Cube Division", "Tetra Division", "Rotating Planes"};
    constexpr float fastBpm = 104.0f, slowBpm = 96.0f;
    constexpr uint32_t fastBeats = 4, slowBeats = 8;
    PaletteUtils::describePalette("Rainbow full value", -1);
    PaletteUtils::logPalette(name);
    BeatCounter clock;
    BeatPulse pulse;
    constexpr float onBeats = 1.75f, startSize = 0.15f;
    LatticePicture picture;
    TextureState texture(MODE_SPATIAL_GRADIENT, RainbowColors_p); // Never advanced: static.
    PaletteName paletteName;
    RotatingPlanesLook planes;
    uint32_t lastMs = millis(), pictures = 0, visits = 0, pictureBeat = 0, fastFor = 0, slowFor = 0;
    bool started = false, frenetic = false, inGuest = false;
    int offset = 0; // Phrase position where the current mode started (0 or 4).
    int guest = PlanesGuest, cells = 2, tetraStage = 1, tetraFlip = 1;
    int bag[GuestCount] = {0, 1, 2}, bagLeft = 0;
    const auto nextMotion = [&]() {
        return picture.motion == LatticePicture::Sway ? (random(2) ? LatticePicture::Slide : LatticePicture::Scissor)
                                                      : LatticePicture::Sway;
    };
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float dt = elapsedSeconds(lastMs);
        clock.update(audio);
        pulse.update(clock, 0.3f + 0.7f * pulseLevel(audio), startSize);
        planes.step(audio, dt); // Kept running, so the planes carry on between visits.
        const uint8_t inPhrase = audio.beatInPhrase();
        const int position = inPhrase == 255 ? int(clock.beats % 8u) : int(inPhrase);
        // Tempo gate: whole beats held above or below. Only a locked tempo
        // counts as fast (owner, 2026-12-05: unlocked, the BPM is a guess,
        // often double on beatless music such as Enya).
        if (clock.tick) {
            fastFor = audio.tempoLocked && audio.bpm > fastBpm ? fastFor + 1 : 0;
            slowFor = !audio.tempoLocked || audio.bpm < slowBpm ? slowFor + 1 : 0;
        }
        const bool wantFrenetic = frenetic ? slowFor < slowBeats : fastFor >= fastBeats;
        const bool barLine = position == 0 || position == 4;
        bool fresh = !started;
        if (started && wantFrenetic != frenetic && clock.tick && barLine) {
            frenetic = wantFrenetic;
            Serial.printf("%s | mode %s | bpm %.1f %s\n", name, frenetic ? "frenetic" : "calm", double(audio.bpm),
                          audio.tempoLocked ? "locked" : "unlocked");
            fresh = true;
        }
        if (fresh) offset = barLine ? position : 0;
        // Beat within the mode's own 8-beat cycle (0 = where it started).
        const int cycle = (position + 8 - offset) % 8;
        const bool guestHalf = frenetic && cycle >= 4;
        if (fresh) inGuest = false;
        if (!guestHalf) {
            // Lattice: calm rolls on cycle beat 1 (8 beats a picture); frenetic
            // on beats 1 and 3, slide or scissor first, then sway. Starting
            // or coming back mid-way rolls at once.
            const bool due = fresh || inGuest ||
                             (clock.tick && (frenetic ? (cycle == 0 || cycle == 2) : cycle == 0));
            if (due) {
                const int motion = frenetic ? (cycle < 2 ? (random(2) ? LatticePicture::Slide : LatticePicture::Scissor)
                                                         : LatticePicture::Sway)
                                            : nextMotion();
                picture.roll(motion);
                const bool onTime = fresh || (frenetic ? (cycle == 0 || cycle == 2) : cycle == 0);
                // Back mid-half: the picture is a beat old.
                pictureBeat = onTime ? clock.beats : (clock.beats + BeatCounter::wrap - 1) % BeatCounter::wrap;
                ++pictures;
                picture.log(name, pictures);
                inGuest = false;
            }
        } else if (!inGuest) {
            // The next guest from the shuffled bag (never the same twice running).
            if (bagLeft == 0) {
                for (int i = GuestCount - 1; i > 0; --i) {
                    const int j = int(random(i + 1));
                    const int swap = bag[i];
                    bag[i] = bag[j];
                    bag[j] = swap;
                }
                if (bag[GuestCount - 1] == guest) {
                    const int swap = bag[0];
                    bag[0] = bag[GuestCount - 1];
                    bag[GuestCount - 1] = swap;
                }
                bagLeft = GuestCount;
            }
            guest = bag[--bagLeft];
            ++visits;
            if (guest == CubeGuest || guest == TetraGuest) {
                cells = 2 + int(random(2));
                tetraStage = 1 + int(random(2));
                tetraFlip = random(2) ? 1 : -1;
                texture.palette = PaletteUtils::getSmartPalette(MODE_SPATIAL_GRADIENT, random(8) != 0);
                paletteName.note();
                PaletteUtils::logTexture(name, MODE_SPATIAL_GRADIENT, PaletteUtils::lastPaletteDescription(),
                                         unsigned(guest == CubeGuest ? cells * cells * cells : tetraStage * 4));
            } else {
                PaletteUtils::logColor(name, "Rainbow, one hue per plane");
                snprintf(paletteName.text, sizeof(paletteName.text), "Rainbow");
            }
            Serial.printf("%s | guest %lu | %s%s\n", name, (unsigned long)visits, guestNames[guest],
                          guest == CubeGuest ? (cells == 2 ? " 8 cells" : " 27 cells")
                                             : (guest == TetraGuest ? (tetraStage == 1 ? " 4 corners" : " 8 corners") : ""));
            inGuest = true;
        }
        started = true;
        clearAll();
        unsigned count = 0;
        float t = 0.0f;
        if (!inGuest) {
            t = beatsSince(clock, pictureBeat);
            if (!frenetic || t < onBeats) count = picture.draw(t); // Calm: no black.
        } else if (guest == PlanesGuest) {
            planes.draw();
        } else if (pulse.light > 0.0f) {
            if (guest == CubeGuest) drawDivisionCells(cells, pulse.size, pulse.light, texture);
            else drawTetraStage(tetraStage, tetraFlip, pulse.size, pulse.light, texture);
        } else {
            // As the Division cards: a center seed only while nothing is lit.
            drawCenterSeed(texture.getColor(uint8_t(RNDR_CX), uint8_t(RNDR_CY), uint8_t(RNDR_CZ)));
        }
        char gate[48];
        snprintf(gate, sizeof(gate), "bpm=%.0f%s %s=%lu", double(audio.bpm), audio.tempoLocked ? " locked" : " unlocked",
                 frenetic ? "slow" : "fast",
                 (unsigned long)(frenetic ? slowFor : fastFor));
        char detail[240];
        if (!inGuest)
            snprintf(detail, sizeof(detail),
                     "%s mode=%s %s beat %d/8 lattice motion=%s %s picture=%lu t=%.2f palette=Rainbow full value spacing=%d lights=%u",
                     name, frenetic ? "frenetic" : "calm", gate, cycle + 1, LatticePicture::motionName(picture.motion),
                     picture.directionText, (unsigned long)pictures, double(t), picture.spacing, count);
        else
            snprintf(detail, sizeof(detail), "%s mode=frenetic %s beat %d/8 guest=%s%s palette=%s size=%.2f light=%.2f visit=%lu",
                     name, gate, cycle + 1, guestNames[guest],
                     guest == CubeGuest ? (cells == 2 ? " 8 cells" : " 27 cells")
                                        : (guest == TetraGuest ? (tetraStage == 1 ? " 4 corners" : " 8 corners") : ""),
                     paletteName.text, double(pulse.size), double(pulse.light), (unsigned long)visits);
        debug(audio, detail);
        showCube();
    }
}
