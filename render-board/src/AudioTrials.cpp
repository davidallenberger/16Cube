// Audio trial routines (2026-11-29). Seven new cards from the backlog
// (docs/ideas/BACKLOG.md), written fresh from the ideas; render board only,
// no protocol change. Each one is judged on the cube and kept or removed.
// Shared rules: continuous, obvious mappings (louder = bigger, fuller,
// brighter), motion on the beat grid, never fully dark.
#include "Audio.h"
#include "GeometryEngine.h"
#include "PinwheelLayout.h"
#include "TestDemo.h"
#include "TextureEngine.h"
#if INCLUDE_WLED_PALETTES
#include "WledPalettes.h"
#endif
#include <math.h>
#include <string.h>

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

    // Pastel: full brightness, keeping 110 of 255 of the color's saturation
    // (as Hiphotic looked when quiet before 2026-12-01).
    CRGB pastel(CRGB color) {
        constexpr unsigned keep = 110;
        const uint8_t peak = max(color.r, max(color.g, color.b));
        const auto lift = [&](uint8_t c) { return uint8_t(peak - (unsigned(peak - c) * keep) / 255); };
        return CRGB(lift(color.r), lift(color.g), lift(color.b));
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
        color.r = uint8_t(unsigned(color.r) * 255 / peak);
        color.g = uint8_t(unsigned(color.g) * 255 / peak);
        color.b = uint8_t(unsigned(color.b) * 255 / peak);
        return color;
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
    void shadedBox(int x0, int y0, int z0, int x1, int y1, int z1, RenderMode mode, const TextureState &texture,
                   float light) {
        x0 = constrain(x0, 0, RNDR_X - 1); x1 = constrain(x1, 0, RNDR_X - 1);
        y0 = constrain(y0, 0, RNDR_Y - 1); y1 = constrain(y1, 0, RNDR_Y - 1);
        z0 = constrain(z0, 0, RNDR_Z - 1); z1 = constrain(z1, 0, RNDR_Z - 1);
        GeometryEngine::rasterFastBox(uint8_t(x0), uint8_t(y0), uint8_t(z0), uint8_t(x1), uint8_t(y1), uint8_t(z1),
                                      mode, [&](uint8_t x, uint8_t y, uint8_t z) {
            setVoxel(x, y, z, scaled(texture.getColor(x, y, z), light));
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
void Audio::cubeDivision() {
    const char *const name = "Cube Division Beat";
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
        const int step = int(clock.beats % 8);
        const int stage = int((clock.beats / 8) % 3);
        const int next = (stage + 1) % 3;
        const bool pickup = step == 7 && f >= pickupStart;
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
                        shadedBox(lo[0], lo[1], lo[2], hi[0], hi[1], hi[2], RENDER_WIREFRAME, texture, light);
                    }
        drawCenterSeed(texture.getColor(uint8_t(RNDR_CX), uint8_t(RNDR_CY), uint8_t(RNDR_CZ)));
        char detail[144];
        snprintf(detail, sizeof(detail), "%s palette=%s beat=%lu shapes=%d size=%.2f light=%.2f pickup=%.2f",
                 name, paletteName.text, (unsigned long)clock.beats, (stage + 1) * (stage + 1) * (stage + 1), double(size), double(light),
                 double(travel));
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
//     swinging wider, then travel one color band per beat for 8.
//   1 Distance field: the balls rock back and forth once per beat for 8
//     beats, louder swinging wider, then travel along their orbits for 8;
//     louder also makes them bigger until they merge.
//   2 Tartan: the planes drift in steps on the beat; louder lights more of
//     the planes around each main plane (quiet: thin skeleton).
//   3 Hiphotic (Noise field removed, owner 2026-12-01; in git): the lattice tightens on each beat and relaxes ("breathes");
//     its colors rock back and forth once per beat for 8 beats (louder
//     swinging wider), then step forward once per beat for 8; full saturation always
//     (owner, 2026-12-01: no loudness-driven color intensity; was 110-255).
namespace {
    // Position on a rock-then-flow cycle of 16 beats (owner, 2026-11-30;
    // was 4 + 4): beats 0-7 swing back and forth once per beat around a
    // resting point, beats 8-15 travel one `step` per beat (eased).
    // Continuous across every beat boundary.
    float rockThenFlow(uint32_t beats, float fraction, float eased, float step, float swing) {
        const uint32_t cycle = beats % 16;
        const float flowed = float((beats / 16) * 8 + (cycle > 8 ? cycle - 8 : 0));
        if (cycle < 8) return step * flowed + swing * sinf(TwoPi * fraction);
        return step * (flowed + eased);
    }
}

// Spotlight (owner, 2026-12-01 trial; Flow, Distance and Hiphotic, each a
// card just before its original; replaced the earlier let-go cards, whose
// free half and white flash did not work): the same motion as the original
// (rock 8 beats, step 8). During the 8 stepping beats the palette is cut
// into slices, about one per visible color (4 for Flow and Distance, 8 for
// Hiphotic's hues), alternating bright and pastel (as Hiphotic looked when
// quiet); on every beat the two sets swap, crossfading in ~0.1 beat, as
// Cymatics swaps its two colors (owner, 2026-12-01; was one 1/8 slice in full
// color, jumping every 2 beats).
void Audio::boxMusic(uint8_t look, bool spotlight) {
    look %= 4;
    if (look == 2) spotlight = false; // Tartan has no spotlight card.
    static const char *const names[] = {"flow", "distance", "tartan", "hiphotic"};
    const CRGBPalette16 palette = look == 2 ? CRGBPalette16(RainbowColors_p) : PaletteUtils::getRandomPalette(false);
    char logName[40];
    snprintf(logName, sizeof(logName), "Box Music %s%s", names[look], spotlight ? " spotlight" : "");
    if (look == 2) PaletteUtils::logColor("Box Music tartan", "Palette only | Rainbow");
    else PaletteUtils::logPalette(logName);
    PaletteName paletteName;
    if (look == 2) snprintf(paletteName.text, sizeof(paletteName.text), "Rainbow");
    else paletteName.note();
    BeatCounter clock;
    uint32_t lastMs = millis();
    float level = 0.3f;
    const uint8_t spotBase = uint8_t(random(256)); // Where the slices start.
    const unsigned slices = look == 3 ? 8 : 4;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float target = volumeLevel(audio);
        level += (target - level) * fminf(1.0f, seconds * (target > level ? 6.0f : 2.0f));
        const float eased = clock.eased();
        // Spotlight: during the stepping half, alternate palette slices are
        // bright and pastel, swapping on every beat. Each slice fades from
        // its state on the previous beat, so entering and leaving the
        // stepping half fade too.
        const bool lit = spotlight && (clock.beats % 16) >= 8;
        const auto pastelOn = [&](uint32_t beats, unsigned slice) {
            return spotlight && (beats % 16) >= 8 && ((slice + beats) & 1) != 0;
        };
        const float swap = smoothStep(clock.fraction / 0.1f);
        const auto spot = [&](CRGB color, uint8_t index) {
            if (!spotlight) return color;
            const unsigned slice = uint8_t(index - spotBase) * slices / 256;
            const float was = pastelOn(clock.beats - 1, slice) ? 1.0f : 0.0f;
            const float now = pastelOn(clock.beats, slice) ? 1.0f : 0.0f;
            const float amount = was + (now - was) * swap;
            return amount <= 0.0f ? color : crossfade(color, pastel(color), amount);
        };
        clearAll();
        if (look == 0) {
            const int position = int(lroundf(rockThenFlow(clock.beats, clock.fraction, eased, 32.0f, 10.0f + 22.0f * level)));
            for (int z = 0; z < RNDR_Z; ++z)
                for (int y = 0; y < RNDR_Y; ++y)
                    for (int x = 0; x < RNDR_X; ++x) {
                        const uint8_t index = uint8_t(x * 11 + y * 7 + z * 13 + position);
                        plot(x, y, z, spot(ColorFromPalette(palette, index, 255, LINEARBLEND), index));
                    }
        } else if (look == 1) {
            const uint32_t p = uint32_t(fmaxf(0.0f, 10000.0f + rockThenFlow(clock.beats, clock.fraction, eased, 200.0f,
                                                                           120.0f + 150.0f * level)));
            // Colors follow the travel only: rocking the color clock too
            // would flash the whole box's palette on every beat.
            const uint32_t colorPhase = uint32_t(10000.0f + rockThenFlow(clock.beats, clock.fraction, eased, 200.0f, 0.0f));
            const float rx = RNDR_X > 4 ? RNDR_X / 2.0f - 1.0f : 1.0f;
            const float ry = RNDR_Y > 4 ? RNDR_Y / 2.0f - 1.0f : 1.0f;
            const float rz = RNDR_Z > 4 ? RNDR_Z / 2.0f - 1.0f : 1.0f;
            const auto s = [](uint32_t a) { return sin16(uint16_t(a)) / 32768.0f; };
            const auto c = [](uint32_t a) { return cos16(uint16_t(a)) / 32768.0f; };
            const float bx[3] = {RNDR_CX + s(p * 11) * rx, RNDR_CX + c(p * 19) * rx, RNDR_CX + s(p * 31) * rx};
            const float by[3] = {RNDR_CY + c(p * 13) * ry, RNDR_CY + s(p * 23) * ry, RNDR_CY + c(p * 37) * ry};
            const float bz[3] = {RNDR_CZ + s(p * 17) * rz, RNDR_CZ + c(p * 29) * rz, RNDR_CZ + s(p * 41) * rz};
            const float size = 0.4f + 1.2f * level;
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
                        plot(x, y, z, core ? CRGB::White : spot(ColorFromPalette(palette, index, 255, LINEARBLEND), index));
                    }
        } else if (look == 2) {
            const float cutoff = 0.75f - 0.6f * level;
            const float t = 500.0f * (float(clock.beats) + eased); // Musical milliseconds: a surge on each beat.
            const auto oscillate = [t](float periodMs, float phase) { return sinf(TwoPi * fmodf(t, periodMs) / periodMs + phase); };
            const float driftX = 360.0f * oscillate(20000, 0.0f);
            const float driftY = 360.0f * oscillate(30000, PI / 2.0f);
            const float driftZ = 360.0f * oscillate(15000, PI);
            const float hueSpread = 5.5f + 2.5f * oscillate(6000, 0.0f);
            const auto stripe = [&](int position, int span, float phaseSpan, float drift, float hueOffset, float hueStep) {
                const float phase = position * phaseSpan / span + drift;
                const float wave = sinf(phase * (TwoPi / 256.0f));
                const float crest = fmaxf(0.0f, (wave - cutoff) / (1.0f - cutoff));
                const uint8_t brightness = uint8_t(144.0f * crest * crest * (2.0f - crest));
                return ColorFromPalette(palette, uint8_t(lroundf(hueOffset + position * (16.0f * hueStep) / span)), brightness, LINEARBLEND);
            };
            CRGB across[RNDR_X], depth[RNDR_Y], height[RNDR_Z];
            for (int x = 0; x < RNDR_X; ++x) across[x] = stripe(x, RNDR_X, 512, driftX, driftY / 3.0f, hueSpread);
            for (int y = 0; y < RNDR_Y; ++y) depth[y] = stripe(y, RNDR_Y, 640, driftY, driftZ / 3.0f + 85, 3);
            for (int z = 0; z < RNDR_Z; ++z) height[z] = stripe(z, RNDR_Z, 384, driftZ, driftX / 3.0f + 171, 7);
            for (int z = 0; z < RNDR_Z; ++z)
                for (int y = 0; y < RNDR_Y; ++y) {
                    CRGB yz = depth[y];
                    yz += height[z];
                    for (int x = 0; x < RNDR_X; ++x) {
                        CRGB color = across[x];
                        color += yz;
                        plot(x, y, z, color);
                    }
                }
        } else {
            // Owner, 2026-12-01: rock 8 beats (louder swings
            // wider), then step once per beat for 8, as Flow and Distance.
            // The rock swings 25% less than at first (owner, 2026-12-02):
            // Hiphotic shows more bands, so the same swing read as faster.
            const uint32_t phase = uint32_t(fmaxf(0.0f, 10000.0f + rockThenFlow(clock.beats, clock.fraction, eased, 85.0f,
                                                                                22.5f + 45.0f * level)));
            const float relax = 1.0f - clock.fraction;
            const uint8_t scale = uint8_t(64.0f + 22.0f * relax * relax * relax); // Tightest on the beat.
            const uint32_t slow = phase / 2;
            const uint8_t p3 = uint8_t(slow / 3), p4 = uint8_t(slow / 4), p5 = uint8_t(slow / 5);
            uint8_t hx[16], hy[16], hz[16];
            for (int i = 0; i < 16; ++i) {
                hx[i] = cos8(uint8_t((i * scale >> 4) + p3));
                hy[i] = sin8(uint8_t((i * scale >> 4) + p4));
                hz[i] = cos8(uint8_t((i * scale >> 4) + p5));
            }
            constexpr uint8_t saturation = 255;
            for (int z = 0; z < RNDR_Z; ++z)
                for (int y = 0; y < RNDR_Y; ++y)
                    for (int x = 0; x < RNDR_X; ++x) {
                        const uint8_t hue = sin8(uint8_t(hx[x] + hy[y] + hz[z] + (phase * 3) / 4));
                        plot(x, y, z, spot(CRGB(CHSV(hue, saturation, 255)), hue));
                    }
        }
        char detail[128];
        snprintf(detail, sizeof(detail), "Box Music look=%s%s palette=%s level=%.2f beats=%lu", names[look],
                 lit ? (clock.beats & 1 ? " spotlight odd" : " spotlight even") : "", paletteName.text, double(level),
                 (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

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
// each ball flashes white for 90 ms as it leaves the floor.
void Audio::bouncingWave() {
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
                        const uint8_t white = uint8_t(255 * (flashMs - age) / flashMs);
                        color.nscale8(255 - white);
                        color += CRGB(white, white, white);
                    }
                    setVoxel(uint8_t(x), uint8_t(y), uint8_t(z), color);
                } else {
                    setVoxel(uint8_t(x), uint8_t(y), 0, scaled(color, 0.15f));
                }
            }
        char detail[128];
        snprintf(detail, sizeof(detail), "Bouncing Balls Wave palette=%s gain=%.2f kicks=%lu average=%.1f flying=%d beats=%lu",
                 paletteName.text, double(gain), (unsigned long)kicks, double(average), flying, (unsigned long)clock.beats);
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
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float wanted = share(sharedSongRange.level(float(audio.volumeSm)));
        visible += (wanted - visible) * fminf(1.0f, seconds * (wanted > visible ? 6.0f : 0.7f));
        const int stage = int((clock.beats / 8) % 4), previous = (stage + 3) % 4;
        const float blendIn = clock.beats % 8 == 0 ? smoothStep(clock.fraction) : 1.0f;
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
        const uint8_t hue = uint8_t(clock.beats * 3);
        const CRGB a = paletteColor(palette, hue), b = paletteColor(palette, uint8_t(hue + 128));
        // Positive lobes take A on even beats, B on odd, crossfading in ~0.1 beat.
        const float swap = smoothStep(clock.fraction / 0.1f);
        const bool odd = (clock.beats & 1) != 0;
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
        char detail[128];
        snprintf(detail, sizeof(detail), "Cymatics palette=%s visible=%.2f stage=%d beats=%lu", paletteName.text, double(visible), stage,
                 (unsigned long)clock.beats);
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
    // 32-beat cycle on the shared beat clock (owner, 2026-12-01: multi-step
    // cycles total a multiple of 8, phases on 8-beat lines): four phases of
    // 8 beats, each 6 steps (one layer per beat) then 2 beats of rest.
    static const char *const phases[] = {"crystal grows", "corners grow", "corners melt", "crystal unmade"};
    int phase = 0, crystal = 0, corners = 0;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        elapsedSeconds(lastMs);
        clock.update(audio);
        phase = int((clock.beats % 32) / 8);
        const int step = int(clock.beats % 8) + 1; // 1..8 within the phase.
        const uint8_t cycleShift = uint8_t((clock.beats / 32) * 40);
        // Mirrored (owner, 2026-12-01): building rests after each growth,
        // unbuilding rests before each melt, so the second half is the first
        // played backwards and the seed shows on beat 32 only.
        switch (phase) {
        case 0: crystal = min(step, full); corners = 0; break;
        case 1: crystal = full; corners = min(step, full); break;
        case 2: crystal = full; corners = max(0, min(full, full - (step - 2))); break;
        default: crystal = max(0, min(full, full - (step - 2))); corners = 0; break;
        }
        const bool resting = (phase < 2) ? step > full : step <= 2;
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
        char detail[128];
        snprintf(detail, sizeof(detail), "Crystal palette=%s phase=%s%s crystal=%d corners=%d/%d beats=%lu",
                 paletteName.text, phases[phase], resting ? " (rest)" : "", crystal, corners, full, (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

// 17. Tile Planet (owner, 2026-12-01; idea from Synesthesia's HEXOplanet by
// Aiekick, concept only, its code is CC BY-NC-SA). A ball of radius 6 that
// spins steadily about an axis tilted 35 degrees from vertical, the axis
// itself circling slowly, so every side passes every viewer and the turning
// is plain to see: the surface moves about 4 lights a second when quiet, up
// to about 8 when loud, and rising columns sweep sideways as they go out
// (owner, 2026-12-02: the slow three-axis tumble read as no movement, so the
// columns looked to shoot straight out). Its surface
// is tiled 4x4 on each of the six cube-sphere faces in four colors from
// Rainbow or Party (equal chance). On each beat one color group's tiles rise
// outward as columns: up in the first 0.2 beat, back down by 0.8 beat, the
// groups taking turns (4 beats a round). Song-range loudness sets how far
// the columns reach (1 to 3.5 lights). Every 8 beats each group takes the
// next group's color, fading across the first beat.
// History (2026-12-01): began as a 3x3, radius-5 ball with a white flash on
// the columns, then the wider Hexoplanet; at radius 6 the 3x3 tiles (about 4
// lights, wider as they rise) flattened against the walls as comically big
// slabs, so 4x4 tiles (about 3 lights) won over 3x3 and an inset variant.
void Audio::tilePlanet() {
    constexpr const char *name = "Tile Planet";
    const bool party = random(2) == 0;
    const CRGBPalette16 palette = party ? CRGBPalette16(PartyColors_p) : CRGBPalette16(RainbowColors_p);
    PaletteName paletteName;
    snprintf(paletteName.text, sizeof(paletteName.text), "%s", party ? "Party" : "Rainbow");
    PaletteUtils::logColor(name, paletteName.text);
    const CRGB groupColor[4] = {paletteColor(palette, 0), paletteColor(palette, 64), paletteColor(palette, 128),
                                paletteColor(palette, 192)};
    BeatCounter clock;
    uint32_t lastMs = millis();
    constexpr int tiles = 4;            // Per cube-sphere face edge.
    constexpr float surface = 6.0f;     // Ball radius in lights.
    constexpr float tilt = 35.0f * PI / 180.0f;
    constexpr float spinQuiet = 40.0f, spinLoud = 80.0f; // Degrees a second.
    constexpr float axisTurn = 8.0f;                     // Degrees a second.
    float spin = 0.0f, axisAngle = 0.0f;                 // Degrees.
    float level = sharedSongRange.level(float(RemoteInputs::audio().volumeSm));
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float target = sharedSongRange.level(float(audio.volumeSm));
        level += (target - level) * fminf(1.0f, seconds * (target > level ? 6.0f : 2.0f));
        const float spinRate = spinQuiet + (spinLoud - spinQuiet) * level;
        spin = fmodf(spin + spinRate * seconds, 360.0f);
        axisAngle = fmodf(axisAngle + axisTurn * seconds, 360.0f);
        // Rotate each light into the planet's frame: about the tilted axis
        // by -spin (Rodrigues' formula).
        const float phi = axisAngle * (PI / 180.0f), theta = -spin * (PI / 180.0f);
        const float kx = sinf(tilt) * cosf(phi), ky = sinf(tilt) * sinf(phi), kz = cosf(tilt);
        const float ct = cosf(theta), st = sinf(theta);
        const auto toPlanet = [&](float x, float y, float z) {
            const float dot = kx * x + ky * y + kz * z;
            return GeometryEngine::Point3{x * ct + (ky * z - kz * y) * st + kx * dot * (1.0f - ct),
                                          y * ct + (kz * x - kx * z) * st + ky * dot * (1.0f - ct),
                                          z * ct + (kx * y - ky * x) * st + kz * dot * (1.0f - ct)};
        };
        const int active = int(clock.beats % 4);
        const float f = clock.fraction;
        const float rise = audio.volumeSm > 2 ? (f < 0.2f ? smoothStep(f / 0.2f) : 1.0f - smoothStep((f - 0.2f) / 0.6f)) : 0.0f;
        const float height = (1.0f + 2.5f * level) * rise;
        // Colors: group g shows color (g + shift) % 4; on the first beat of
        // each 8 it fades in from the previous shift's color.
        const int shift = int(clock.beats / 8);
        const float handoff = clock.beats % 8 == 0 ? smoothStep(f) : 1.0f;
        CRGB shown[4];
        for (int g = 0; g < 4; ++g)
            shown[g] = crossfade(groupColor[(g + shift + 3) % 4], groupColor[(g + shift) % 4], handoff);
        clearAll();
        for (int z = 0; z < RNDR_Z; ++z)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int x = 0; x < RNDR_X; ++x) {
                    const GeometryEngine::Point3 p = toPlanet(x - RNDR_CX, y - RNDR_CY, z - RNDR_CZ);
                    const float r = sqrtf(p.x * p.x + p.y * p.y + p.z * p.z);
                    if (r < surface - 1.0f || r > surface + 3.6f) continue;
                    // Cube-sphere tile: the dominant axis picks the face, the
                    // other two coordinates (projected) pick the tile.
                    const float ax = fabsf(p.x), ay = fabsf(p.y), az = fabsf(p.z);
                    float u, v;
                    int face;
                    if (ax >= ay && ax >= az) { face = p.x > 0 ? 0 : 1; u = p.y / ax; v = p.z / ax; }
                    else if (ay >= az) { face = p.y > 0 ? 2 : 3; u = p.x / ay; v = p.z / ay; }
                    else { face = p.z > 0 ? 4 : 5; u = p.x / az; v = p.y / az; }
                    const int iu = min(tiles - 1, int((u + 1.0f) * 0.5f * tiles));
                    const int iv = min(tiles - 1, int((v + 1.0f) * 0.5f * tiles));
                    const int group = ((iu + face) & 1) + 2 * ((iv + (face >> 1)) & 1);
                    const float top = surface + (group == active ? height : 0.0f);
                    if (r > top) continue;
                    plot(x, y, z, shown[group]);
                }
        char detail[128];
        snprintf(detail, sizeof(detail), "%s palette=%s tiles=%dx%d group=%d shift=%d height=%.1f spin=%.0f/s level=%.2f beats=%lu",
                 name, paletteName.text, tiles, tiles, active, shift % 4, double(height), double(spinRate),
                 double(level), (unsigned long)clock.beats);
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
void Audio::rotatingPlanes() {
    constexpr int planes = 4;
    constexpr float speed = 0.05f, sweepSpeed = 0.12f, baseThickness = 0.4f, audioGain = 1.5f;
    constexpr float levelSpeedGain = 2.4f, beatSpeedGain = 5.9f, levelSweepGain = 2.5f, beatSweepGain = 6.0f;
    PaletteUtils::logColor("Rotating Planes", "Rainbow, one hue per plane");
    CRGB colors[planes];
    for (int i = 0; i < planes; ++i)
        colors[i] = ColorFromPalette(RainbowColors_p, uint8_t(255.0f * (i + 0.5f) / planes), 255, LINEARBLEND);
    uint32_t lastMs = millis();
    float rotPhase = 0.0f, sweepPhase = 0.0f;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float dt = elapsedSeconds(lastMs);
        const float level = pulseLevel(audio);
        const float beat = sharedCubeLight.beat;
        const float thickness = fmaxf(0.1f, baseThickness) * clScale * (1.0f + level * audioGain);
        const float rotRate = speed * (1.0f + level * levelSpeedGain) + speed * beat * beatSpeedGain; // Rev/s.
        const float sweepRate = sweepSpeed * (1.0f + level * levelSweepGain) + sweepSpeed * beat * beatSweepGain;
        rotPhase += rotRate * TwoPi * dt;
        sweepPhase += sweepRate * 3.14159265f * 0.7f * dt;
        clearAll();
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
        char detail[112];
        snprintf(detail, sizeof(detail), "Rotating Planes palette=Rainbow thick=%.1f rot=%.2f sweep=%.2f beat=%.2f",
                 double(thickness), double(rotRate), double(sweepRate), double(beat));
        debug(audio, detail);
        showCube();
    }
}

// Arms cards (owner, 2026-12-01): Rotating Planes' audio scheme applied to
// two of our arm routines. Each card has one musical clock whose speed is set
// by loudness plus a kick on each beat (Cube Light's bass-onset envelope from
// the shared CubeLightAudio, decaying over 0.25 s), so everything moves
// faster when loud, lurches on the beat and never jumps. Vector Arms' clock
// (Rotating Planes' gains, x2.4 loud and x5.9 beat) drives only a small local
// sweep of each tip; Pinwheel's drives everything with gentler gains.
// Loudness also fattens the arms (geometry, not brightness). The originals
// (Streamers::animateVectorArms, Swirls::animatePinwheelArms) look as before;
// Pinwheel's layout table moved to PinwheelLayout.h to be shared.
namespace {
    constexpr float armsLevelGain = 2.4f, armsBeatGain = 5.9f;

    // Crisp capsule: every light within `radius` of segment a-b takes the
    // whole color (brighter wins), no soft edge.
    void crispSegment(GeometryEngine::Point3 a, GeometryEngine::Point3 b, float radius, CRGB color) {
        const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
        const float l2 = dx * dx + dy * dy + dz * dz;
        const int x0 = max(0, int(floorf(fminf(a.x, b.x) - radius))), x1 = min(RNDR_X - 1, int(ceilf(fmaxf(a.x, b.x) + radius)));
        const int y0 = max(0, int(floorf(fminf(a.y, b.y) - radius))), y1 = min(RNDR_Y - 1, int(ceilf(fmaxf(a.y, b.y) + radius)));
        const int z0 = max(0, int(floorf(fminf(a.z, b.z) - radius))), z1 = min(RNDR_Z - 1, int(ceilf(fmaxf(a.z, b.z) + radius)));
        for (int z = z0; z <= z1; ++z)
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) {
                    float t = l2 > 0.0001f ? ((x - a.x) * dx + (y - a.y) * dy + (z - a.z) * dz) / l2 : 0.0f;
                    t = fminf(1.0f, fmaxf(0.0f, t));
                    const float ex = x - (a.x + t * dx), ey = y - (a.y + t * dy), ez = z - (a.z + t * dz);
                    if (ex * ex + ey * ey + ez * ez <= radius * radius) maxVoxel(x, y, z, color);
                }
    }
}

// 19. Vector Arms Audio (owner, 2026-12-01; trial): Vector Arms (Streamers)
// with audio added as a local sweep. 8 rainbow rays run from an origin
// wandering near the middle (+-2 lights across, the full height) to tips
// wandering the whole cube, exactly as the original at the animation deck's
// effect speed 132, with its trails; that wander keeps the original's own
// clock. The music moves each tip around where it is: a small loop on a
// musical clock that runs only with sound (faster when loud, a lurch on each
// beat), 1 light wide when quiet, 3 at full loudness. The first version sped
// the whole wander instead (x2.4 loud, x5.9 beat), which swept too far
// (owner, 2026-12-02). Rays are crisp capsules, 1.6 lights thick when quiet,
// 3.4 at full loudness; hues drift around the rainbow.
void Audio::vectorArms() {
    PaletteUtils::logColor("Vector Arms Audio", "Rainbow, one hue per ray, drifting");
    const int rays = max(1, int(sqrtf(float(RNDR_X * RNDR_Y * RNDR_Z)) / 8.0f));
    // Original beatsin16 rates (BPM) at the animation deck's effect speed
    // 132, as cycles per second.
    constexpr float originHz[3] = {9 / 60.0f, 10 / 60.0f, 10 / 60.0f}, tipHz[3] = {13 / 60.0f, 12 / 60.0f, 11 / 60.0f};
    // The local sweep: loop rates per axis (cycles per musical second).
    constexpr float sweepHz[3] = {1.0f, 1.3f, 0.7f};
    const auto wave = [](float t, float hz, float phase, float low, float high) {
        return low + (high - low) * 0.5f * (1.0f + sinf(TwoPi * (hz * t + phase)));
    };
    const uint32_t started = millis();
    uint32_t lastMs = started;
    float music = 0.0f; // Musical seconds: advances only with sound.
    clearAll();
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float dt = elapsedSeconds(lastMs);
        const float t = float(uint32_t(millis() - started)) / 1000.0f; // The original's clock.
        const float level = pulseLevel(audio);
        const float beat = sharedCubeLight.beat;
        const float rate = level * armsLevelGain + beat * armsBeatGain;
        music += rate * dt;
        const float sweep = 0.5f + 1.0f * level; // Loop radius in lights.
        const float radius = 0.8f + 0.9f * level;
        fadeAll(55);
        const GeometryEngine::Point3 origin{wave(t, originHz[0], 0.0f, RNDR_CX - 2.0f, RNDR_CX + 2.0f),
                                            wave(t, originHz[1], 0.0f, RNDR_CY - 2.0f, RNDR_CY + 2.0f),
                                            wave(t, originHz[2], 0.0f, 0.0f, RNDR_Z - 1.0f)};
        const uint8_t drift = uint8_t(int(t * 40.0f));
        for (int i = 0; i < rays; ++i) {
            // The original's per-ray phases (fractions of a cycle).
            const float px = i * 0.09375f, py = i * 0.140625f, pz = i * 0.1875f + 0.25f;
            const GeometryEngine::Point3 tip{
                wave(t, tipHz[0], px, 0.0f, RNDR_X - 1.0f) + sweep * sinf(TwoPi * (sweepHz[0] * music + px)),
                wave(t, tipHz[1], py, 0.0f, RNDR_Y - 1.0f) + sweep * sinf(TwoPi * (sweepHz[1] * music + py)),
                wave(t, tipHz[2], pz, 0.0f, RNDR_Z - 1.0f) + sweep * sinf(TwoPi * (sweepHz[2] * music + pz))};
            crispSegment(origin, tip, radius, ColorFromPalette(RainbowColors_p, uint8_t(i * 256 / rays + drift), 255, LINEARBLEND));
        }
        char detail[128];
        snprintf(detail, sizeof(detail), "Vector Arms Audio palette=Rainbow rays=%d thick=%.1f sweep=%.1f rate=%.2f beat=%.2f",
                 rays, double(2.0f * radius), double(2.0f * sweep), double(rate), double(beat));
        debug(audio, detail);
        showCube();
    }
}

// 20. Pinwheel Arms Audio (owner, 2026-12-01; trial): Pinwheel Arms (Swirls)
// in its comparison look (as the animation deck plays it) with its spin,
// tumble, twist and hue drift on a musical clock. When quiet it moves as the
// original (one spin per 3.5 s, effect speed 32). The first version used the
// shared x2.4 loudness / x5.9 beat gains on a 3x faster base and was far
// too fast (owner, 2026-12-02: "makes me want to vomit"; the motion itself
// was right), so this card has gentle gains of its own: loudness up to x1.6,
// each beat a x1.0 kick. The layout steps 4 -> 6 -> 8 -> 10 arms every 16
// beats (a 64-beat cycle), morphing over the first 2 beats with the
// original's arm mapping (PinwheelLayout::frame). Each beat also curls the
// arms (more twist). Arms are full color, whole hues where they cross
// (curves, so the soft rim is kept), 0.5 lights thick when quiet, 1.5 at
// full loudness.
void Audio::pinwheelArms() {
    PaletteUtils::logColor("Pinwheel Arms Audio", "Rainbow, one hue per arm pair, drifting");
    using GeometryEngine::Point3;
    using Look = TestDemo::ArmComparison;
    constexpr float levelGain = 0.6f, beatGain = 1.0f;
    constexpr float pulseMs = 65536.0f * 24.0f / 32.0f; // The original's twist breathing at speed 32.
    const float maxRadius = 0.5f * sqrtf(float(RNDR_X * RNDR_X + RNDR_Y * RNDR_Y + RNDR_Z * RNDR_Z));
    BeatCounter clock;
    uint32_t lastMs = millis();
    float ms = 0.0f; // Musical milliseconds: the original's clock, sped by the music.
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float dt = elapsedSeconds(lastMs);
        clock.update(audio);
        const float level = pulseLevel(audio);
        const float beat = sharedCubeLight.beat;
        const float rate = 1.0f + level * levelGain + beat * beatGain;
        ms += rate * dt * 1000.0f;
        const float pulse = 0.5f + 0.5f * sinf(TwoPi * fmodf(ms, pulseMs) / pulseMs);
        const uint16_t spin = uint16_t(uint32_t(fmodf(ms, float(Look::spinMs)) * 65536.0f / Look::spinMs));
        const GeometryEngine::TumbleRotation tumble(GeometryEngine::tumbleAngles(fmodf(ms * 0.001f * Look::tumblePhaseRate, 7200.0f), 1.0f));
        const uint8_t hue = uint8_t(uint32_t(fmodf(ms, float(Look::colorCycleMs)) * 256.0f / Look::colorCycleMs));
        const int layout = int((clock.beats / 16) % 4);
        const uint32_t into = clock.beats % 16;
        const float progress = clock.beats >= 16 && into < 2 ? (float(into) + clock.fraction) / 2.0f : 1.0f;
        Point3 directions[10];
        CRGB colors[10];
        const int arms = PinwheelLayout::frame(layout, progress, hue, directions, colors);
        const float bend = 1000.0f + 29000.0f * pulse * pulse + 12000.0f * beat;
        const float thickness = 0.25f + 0.5f * level; // Capsule radius.
        const auto armPoint = [&](const Point3 &dir, float radius) {
            const uint16_t twist = spin - uint16_t(bend * radius / maxRadius);
            const float sine = sin16(twist) / 32768.0f, cosine = cos16(twist) / 32768.0f;
            const Point3 p = tumble.apply({radius * (dir.x * cosine - dir.y * sine), radius * (dir.x * sine + dir.y * cosine),
                                           radius * dir.z});
            return Point3{RNDR_CX + p.x, RNDR_CY + p.y, RNDR_CZ + p.z};
        };
        clearAll();
        constexpr float radiusStep = 0.5f;
        for (int arm = 0; arm < arms; ++arm)
            for (float radius = radiusStep; radius <= maxRadius; radius += radiusStep) {
                const Point3 a = armPoint(directions[arm], radius - radiusStep), b = armPoint(directions[arm], radius);
                GeometryEngine::drawSdfLine3D(a.x, a.y, a.z, b.x, b.y, b.z, thickness, colors[arm], false, true);
            }
        char detail[128];
        snprintf(detail, sizeof(detail), "Pinwheel Arms Audio palette=Rainbow arms=%d thick=%.1f rate=%.2f beat=%.2f beats=%lu",
                 4 + 2 * layout, double(2.0f * thickness), double(rate), double(beat), (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}
