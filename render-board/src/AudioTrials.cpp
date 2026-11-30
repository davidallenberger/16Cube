// Audio trial routines (2026-11-29). Seven new cards from the backlog
// (docs/ideas/BACKLOG.md), written fresh from the ideas; render board only,
// no protocol change. Each one is judged on the cube and kept or removed.
// Shared rules: continuous, obvious mappings (louder = bigger, fuller,
// brighter), motion on the beat grid, never fully dark.
#include "Audio.h"
#include "GeometryEngine.h"
#include "TestDemo.h"
#include "TextureEngine.h"
#include <math.h>
#include <string.h>

namespace {
    constexpr float TwoPi = 6.283185307f;

    // Whole beats from the shared beat clock (wraps of beatAngle(1)).
    struct BeatCounter {
        uint32_t beats = 0;
        float fraction = 0.0f;
        bool tick = false;
        void update(const RemoteInputs::AudioFrame &audio) {
            const float next = audio.beatAngle(1) / TwoPi;
            tick = next < fraction - 0.5f;
            if (tick) ++beats;
            fraction = next;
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

    CRGB scaled(CRGB color, float amount) {
        color.nscale8(uint8_t(255.0f * fminf(1.0f, fmaxf(0.0f, amount))));
        return color;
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
}

// 1. Music Surface: a moving surface whose height swing follows volume.
// Sheet: two crossing waves stepping half a wave per beat; their direction
// turns 45 degrees every 4 beats. Pond: a ripple tank; each beat drops a
// stone sized by volume. Grain: the sheet's crests only, with sparkling
// grains whose number follows volume (Apotheneum ParticleWave idea).
void Audio::musicSurface(uint8_t look) {
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    BeatCounter clock;
    uint32_t lastMs = millis();
    static float height[RNDR_X][RNDR_Y], previous[RNDR_X][RNDR_Y];
    for (int x = 0; x < RNDR_X; ++x)
        for (int y = 0; y < RNDR_Y; ++y) height[x][y] = previous[x][y] = 0.0f;
    float swing = 1.0f, angle = 0.0f;
    const float middle = (RNDR_Z - 1) * 0.5f;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float level = volumeLevel(audio);
        swing += ((1.0f + level * (middle - 1.5f)) - swing) * fminf(1.0f, seconds * 6.0f);
        const float targetAngle = 0.785398f * float((clock.beats / 4) % 8);
        angle += (targetAngle - angle) * fminf(1.0f, seconds * 4.0f);
        clearAll();
        if (look == 1) {
            // Pond: classic two-buffer ripple, one step per frame.
            if (clock.tick) {
                const int x = 2 + int(random(RNDR_X - 4)), y = 2 + int(random(RNDR_Y - 4));
                height[x][y] += 2.0f + 6.0f * level;
            }
            for (int x = 1; x < RNDR_X - 1; ++x)
                for (int y = 1; y < RNDR_Y - 1; ++y) {
                    const float next = (height[x - 1][y] + height[x + 1][y] + height[x][y - 1] + height[x][y + 1]) * 0.5f -
                                       previous[x][y];
                    previous[x][y] = next * 0.96f;
                }
            for (int x = 0; x < RNDR_X; ++x)
                for (int y = 0; y < RNDR_Y; ++y) {
                    const float swap = height[x][y];
                    height[x][y] = previous[x][y];
                    previous[x][y] = swap;
                }
        }
        const float phase = TwoPi * 0.5f * (float(clock.beats) + clock.eased());
        const float c = cosf(angle), s = sinf(angle);
        uint16_t grains = 0;
        for (int x = 0; x < RNDR_X; ++x) {
            for (int y = 0; y < RNDR_Y; ++y) {
                float h;
                if (look == 1) {
                    h = fmaxf(-middle, fminf(middle, height[x][y] * (0.6f + 0.4f * level)));
                    // A still pond keeps a faint ripple, never a dead plane.
                    h += 0.6f * sinf(0.7f * x + 0.5f * y + phase);
                } else {
                    const float u = c * x + s * y, v = -s * x + c * y;
                    h = swing * (0.7f * sinf(0.55f * u - phase) + 0.3f * sinf(0.9f * v + 0.6f * phase));
                }
                const int z = int(lroundf(middle + h));
                const CRGB color = paletteColor(palette, uint8_t(uint8_t(128 + h * 255.0f / RNDR_Z + clock.beats * 4)));
                if (look == 2) {
                    const bool crest = h > 0.45f * swing;
                    if (crest) plot(x, y, z, color);
                    else if (int(random(256)) < 6) plot(x, y, z, scaled(color, 0.25f));
                    if (crest && int(random(256)) < uint8_t(20 + 120 * level)) {
                        plot(x, y, z + 1 + int(random(2)), CRGB(200, 200, 200));
                        ++grains;
                    }
                } else {
                    plot(x, y, z, color);
                    plot(x, y, z - 1, scaled(color, 0.3f));
                }
            }
        }
        char detail[80];
        snprintf(detail, sizeof(detail), "Music Surface look=%u swing=%.1f beats=%lu grains=%u",
                 unsigned(look), double(swing), (unsigned long)clock.beats, unsigned(grains));
        debug(audio, detail);
        showCube();
    }
}

// 2. Knockout: the outer shell glows (brighter when louder); every bass hit
// knocks a dark hole sized by volume into a random face, which refills.
void Audio::knockout() {
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    static uint8_t dark[RNDR_X][RNDR_Y][RNDR_Z];
    memset(dark, 0, sizeof(dark));
    uint32_t lastMs = millis();
    float drift = 0.0f, glow = 0.4f;
    uint32_t knocks = 0;
    BeatCounter clock;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float level = volumeLevel(audio);
        glow += ((0.35f + 0.65f * level) - glow) * fminf(1.0f, seconds * 8.0f);
        drift += seconds * (audio.bpm / 60.0f) * 12.0f;
        if (audio.bassKick) {
            ++knocks;
            const int face = int(random(6));
            float p[3] = {float(int(random(RNDR_X))), float(int(random(RNDR_Y))), float(int(random(RNDR_Z)))};
            const float extent[3] = {float(RNDR_X - 1), float(RNDR_Y - 1), float(RNDR_Z - 1)};
            p[face / 2] = face & 1 ? extent[face / 2] : 0.0f;
            const float radius = 2.0f + 4.0f * level;
            for (int x = 0; x < RNDR_X; ++x)
                for (int y = 0; y < RNDR_Y; ++y)
                    for (int z = 0; z < RNDR_Z; ++z) {
                        const float d = sqrtf((x - p[0]) * (x - p[0]) + (y - p[1]) * (y - p[1]) + (z - p[2]) * (z - p[2]));
                        if (d < radius) dark[x][y][z] = 255;
                    }
        }
        const uint8_t refill = uint8_t(fminf(255.0f, seconds * 255.0f / 0.7f) + 1);
        clearAll();
        for (int x = 0; x < RNDR_X; ++x)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int z = 0; z < RNDR_Z; ++z) {
                    uint8_t &d = dark[x][y][z];
                    d = d > refill ? d - refill : 0;
                    const bool shell = x == 0 || y == 0 || z == 0 || x == RNDR_X - 1 || y == RNDR_Y - 1 || z == RNDR_Z - 1;
                    if (!shell) continue;
                    const CRGB color = paletteColor(palette, uint8_t(uint8_t(x * 9 + y * 5 + z * 7 + int(drift))));
                    plot(x, y, z, scaled(color, glow * (1.0f - 0.92f * d / 255.0f)));
                }
        char detail[64];
        snprintf(detail, sizeof(detail), "Knockout glow=%.2f knocks=%lu", double(glow), (unsigned long)knocks);
        debug(audio, detail);
        showCube();
    }
}

// 3. Beat Builder: nested wireframe boxes multiply 1, 2, 4, 8 on the four
// beats and collapse into the center at the end of each 4-beat cycle; the
// outer size follows volume (Apotheneum film motif).
void Audio::beatBuilder() {
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    BeatCounter clock;
    uint32_t lastMs = millis();
    float outer = 3.0f;
    const float halfSpan = fminf(RNDR_CX, fminf(RNDR_CY, RNDR_CZ)) + 0.5f;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float level = volumeLevel(audio);
        outer += ((2.5f + level * (halfSpan - 2.5f)) - outer) * fminf(1.0f, seconds * 6.0f);
        const unsigned step = clock.beats % 4;
        const unsigned count = 1u << step;
        // The last quarter of the fourth beat collapses everything inward.
        const float collapse = step == 3 && clock.fraction > 0.75f ? 1.0f - (clock.fraction - 0.75f) / 0.25f : 1.0f;
        const float flash = 1.0f - 0.5f * clock.fraction;
        clearAll();
        for (unsigned i = 0; i < count; ++i) {
            const float r = outer * collapse * float(i + 1) / float(count);
            if (r < 0.5f) continue;
            const float rr = floorf(r) + 0.5f;
            const CRGB color = scaled(paletteColor(palette, uint8_t(uint8_t(i * 256 / count + clock.beats * 16))),
                                      i + 1 == count ? 1.0f : flash);
            GeometryEngine::rasterFastBox(RNDR_CX - rr, RNDR_CY - rr, RNDR_CZ - rr, RNDR_CX + rr, RNDR_CY + rr, RNDR_CZ + rr,
                                          RENDER_WIREFRAME, [&](uint8_t x, uint8_t y, uint8_t z) { setVoxel(x, y, z, color); });
        }
        // Center seed: never dark, even mid-collapse.
        GeometryEngine::rasterFastBox(RNDR_CX - 0.5f, RNDR_CY - 0.5f, RNDR_CZ - 0.5f, RNDR_CX + 0.5f, RNDR_CY + 0.5f,
                                      RNDR_CZ + 0.5f, RENDER_SOLID, [&](uint8_t x, uint8_t y, uint8_t z) {
            setVoxel(x, y, z, scaled(paletteColor(palette, uint8_t(uint8_t(clock.beats * 16))), 0.5f));
        });
        char detail[64];
        snprintf(detail, sizeof(detail), "Beat Builder count=%u outer=%.1f", count, double(outer));
        debug(audio, detail);
        showCube();
    }
}

// 4. Crystal: an octahedral crystal grows one layer per beat up to a size
// set by volume, holds for two beats, melts from the outside (two layers per
// beat) and grows again.
void Audio::crystal() {
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    BeatCounter clock;
    int layers = 0, hold = 0;
    bool melting = false;
    float newest = 0.0f;
    uint32_t lastMs = millis();
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        elapsedSeconds(lastMs);
        clock.update(audio);
        const float level = volumeLevel(audio);
        const int maximum = 2 + int(lroundf(level * 7.0f));
        if (clock.tick) {
            if (melting) {
                layers = max(0, layers - 2);
                if (layers == 0) melting = false;
            } else if (layers < maximum) {
                ++layers;
                newest = 1.0f;
            } else if (++hold >= 2) {
                hold = 0;
                melting = true;
            }
        }
        newest = fmaxf(0.0f, 1.0f - clock.fraction * 2.0f);
        // Melting shrinks smoothly within the beat.
        const float size = melting ? fmaxf(0.0f, layers - 2.0f * clock.fraction) : float(layers);
        clearAll();
        for (int x = 0; x < RNDR_X; ++x)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int z = 0; z < RNDR_Z; ++z) {
                    const float d = (fabsf(x - RNDR_CX) + fabsf(y - RNDR_CY) + fabsf(z - RNDR_CZ)) / 1.5f;
                    if (d > size + 0.5f) continue;
                    CRGB color = paletteColor(palette, uint8_t(uint8_t(d * 24 + clock.beats * 6)));
                    if (!melting && d > size - 0.6f) color += scaled(CRGB(255, 255, 255), 0.6f * newest);
                    plot(x, y, z, scaled(color, 0.45f + 0.55f * (d / fmaxf(1.0f, size))));
                }
        // Seed stays lit while the crystal is gone.
        if (size < 1.0f)
            GeometryEngine::rasterFastBox(RNDR_CX - 0.5f, RNDR_CY - 0.5f, RNDR_CZ - 0.5f, RNDR_CX + 0.5f, RNDR_CY + 0.5f,
                                          RNDR_CZ + 0.5f, RENDER_SOLID, [&](uint8_t x, uint8_t y, uint8_t z) {
                setVoxel(x, y, z, scaled(paletteColor(palette, uint8_t(0)), 0.5f));
            });
        char detail[72];
        snprintf(detail, sizeof(detail), "Crystal layers=%d max=%d melting=%d", layers, maximum, int(melting));
        debug(audio, detail);
        showCube();
    }
}

// 5. Rail Ride: square rings run toward the front face one per beat along a
// track whose bend changes every 4 beats; two rails join the rings. Ring
// brightness and bend depth follow volume (Cube Light Rail Grind idea).
void Audio::railRide() {
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    BeatCounter clock;
    uint32_t lastMs = millis();
    float bendPhase = 0.0f, depth = 1.0f;
    constexpr float spacing = 4.0f;
    const float half = fminf(RNDR_CX, RNDR_CZ) * 0.55f;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float level = volumeLevel(audio);
        depth += ((0.5f + 2.5f * level) - depth) * fminf(1.0f, seconds * 4.0f);
        const float targetBend = 1.5708f * float(clock.beats / 4);
        bendPhase += (targetBend - bendPhase) * fminf(1.0f, seconds * 2.0f);
        const float travel = spacing * (float(clock.beats) + clock.eased());
        const auto centerAt = [&](float y, float &cx, float &cz) {
            const float along = y + travel;
            cx = RNDR_CX + depth * sinf(bendPhase + along * 0.22f);
            cz = RNDR_CZ + depth * 0.7f * cosf(bendPhase * 0.7f + along * 0.17f);
        };
        clearAll();
        // Rails: two lines along y under the rings.
        for (int y = 0; y < RNDR_Y; ++y) {
            float cx, cz;
            centerAt(float(y), cx, cz);
            const CRGB rail = scaled(paletteColor(palette, uint8_t(uint8_t(160 + y * 4))), 0.35f + 0.25f * level);
            plot(int(lroundf(cx - half)), y, int(lroundf(cz - half)), rail);
            plot(int(lroundf(cx + half)), y, int(lroundf(cz - half)), rail);
        }
        // Rings, nearest (y = 0) brightest.
        const float offset = fmodf(travel, spacing);
        for (float y = spacing - offset; y < RNDR_Y; y += spacing) {
            float cx, cz;
            centerAt(y, cx, cz);
            const int yy = int(lroundf(y));
            const float near = 1.0f - y / RNDR_Y;
            const CRGB color = scaled(paletteColor(palette, uint8_t(uint8_t((travel - y) * 6))),
                                      (0.3f + 0.7f * level) * (0.4f + 0.6f * near));
            const int x0 = int(lroundf(cx - half)), x1 = int(lroundf(cx + half));
            const int z0 = int(lroundf(cz - half)), z1 = int(lroundf(cz + half));
            for (int x = x0; x <= x1; ++x) { plot(x, yy, z0, color); plot(x, yy, z1, color); }
            for (int z = z0; z <= z1; ++z) { plot(x0, yy, z, color); plot(x1, yy, z, color); }
        }
        char detail[64];
        snprintf(detail, sizeof(detail), "Rail Ride depth=%.1f beats=%lu", double(depth), (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

// 6. Build and Drop: each beat drops a 2x2 block onto a growing pile; a
// drop in the music (intensity jumping from a lower section) or a full
// pile blows the blocks outward, then building starts again (hex-wall
// build, Apotheneum Liftoff ideas). The drop is judged on the render board
// from the intensity the command board already sends.
void Audio::buildAndDrop() {
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    BeatCounter clock;
    uint32_t lastMs = millis();
    struct Block { float x, y, z, vx, vy, vz; uint8_t color; };
    constexpr int MaxBlocks = 64;
    Block blocks[MaxBlocks];
    int count = 0;
    bool exploding = false;
    float explodeTime = 0.0f, low = 255.0f, lowAge = 0.0f;
    uint8_t pile[RNDR_X / 2][RNDR_Y / 2] = {};
    int falling = -1;
    uint32_t drops = 0;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float level = volumeLevel(audio);
        // Lowest intensity in the last ~6 s; a drop is a big rise from it.
        lowAge += seconds;
        if (audio.intensity < low || lowAge > 6.0f) { low = audio.intensity; lowAge = 0.0f; }
        const bool drop = audio.intensity >= 150 && audio.intensity - low >= 50.0f;
        if (!exploding && count >= 6 && drop) {
            exploding = true;
            ++drops;
        }
        if (!exploding && clock.tick && count < MaxBlocks) {
            Block &b = blocks[count];
            b.x = float(2 * int(random(RNDR_X / 2)));
            b.y = float(2 * int(random(RNDR_Y / 2)));
            b.z = float(RNDR_Z - 2);
            b.vx = b.vy = b.vz = 0.0f;
            b.color = uint8_t(count * 12);
            falling = count++;
        }
        if (exploding && explodeTime == 0.0f) {
            for (int i = 0; i < count; ++i) {
                Block &b = blocks[i];
                const float dx = b.x - RNDR_CX, dy = b.y - RNDR_CY;
                const float n = fmaxf(0.5f, sqrtf(dx * dx + dy * dy));
                const float power = 6.0f + 10.0f * level;
                b.vx = power * dx / n * (0.6f + 0.4f * int(random(256)) / 255.0f);
                b.vy = power * dy / n * (0.6f + 0.4f * int(random(256)) / 255.0f);
                b.vz = power * (0.8f + 0.6f * int(random(256)) / 255.0f);
            }
        }
        clearAll();
        if (exploding) {
            explodeTime += seconds;
            const float fade = fmaxf(0.0f, 1.0f - explodeTime / 1.5f);
            for (int i = 0; i < count; ++i) {
                Block &b = blocks[i];
                b.vz -= 25.0f * seconds;
                b.x += b.vx * seconds; b.y += b.vy * seconds; b.z += b.vz * seconds;
                plot(int(lroundf(b.x)), int(lroundf(b.y)), int(lroundf(b.z)),
                     [&] { CRGB c = paletteColor(palette, uint8_t(b.color)); c += CRGB(60, 60, 60); return scaled(c, fade); }());
            }
            if (explodeTime >= 1.5f) {
                exploding = false; explodeTime = 0.0f; count = 0; falling = -1;
                memset(pile, 0, sizeof(pile));
            }
        } else {
            bool full = false;
            for (int i = 0; i < count; ++i) {
                Block &b = blocks[i];
                uint8_t &top = pile[int(b.x) / 2][int(b.y) / 2];
                if (i == falling) {
                    b.z -= seconds * 30.0f;
                    if (b.z <= top) { b.z = top; top += 2; falling = -1; full = top >= RNDR_Z - 4; }
                }
                const CRGB color = scaled(paletteColor(palette, uint8_t(b.color)), 0.5f + 0.5f * level);
                for (int dx = 0; dx < 2; ++dx)
                    for (int dy = 0; dy < 2; ++dy)
                        for (int dz = 0; dz < 2; ++dz) plot(int(b.x) + dx, int(b.y) + dy, int(lroundf(b.z)) + dz, color);
            }
            if (full) exploding = true;
        }
        // Floor outline: never dark, before the first block or after a blast.
        const CRGB floorColor = scaled(paletteColor(palette, uint8_t(0)), 0.15f);
        for (int x = 0; x < RNDR_X; ++x) { plot(x, 0, 0, floorColor); plot(x, RNDR_Y - 1, 0, floorColor); }
        for (int y = 0; y < RNDR_Y; ++y) { plot(0, y, 0, floorColor); plot(RNDR_X - 1, y, 0, floorColor); }
        char detail[80];
        snprintf(detail, sizeof(detail), "Build and Drop blocks=%d drops=%lu intensity=%u low=%.0f",
                 count, (unsigned long)drops, unsigned(audio.intensity), double(low));
        debug(audio, detail);
        showCube();
    }
}

// 7. Singing Cube: a 3D standing wave whose mode numbers follow the
// spectrum's center (low sounds: broad lobes; bright sounds: finer ones).
// The share of the cube shown follows volume; the two signs swap colors on
// every beat, like a vibrating string.
void Audio::singingCube() {
    const CRGBPalette16 palette = PaletteUtils::getRandomPalette(false);
    BeatCounter clock;
    uint32_t lastMs = millis();
    static uint8_t strength[Voxels];
    static int8_t sign[Voxels];
    float center = 5.0f, visible = 0.2f;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float level = volumeLevel(audio);
        float sum = 0.0f, weight = 0.0f;
        for (int b = 0; b < 16; ++b) { sum += b * float(audio.fftResult[b]); weight += audio.fftResult[b]; }
        if (weight > 40.0f) center += (sum / weight - center) * fminf(1.0f, seconds * 2.0f);
        visible += ((0.1f + 0.5f * level) - visible) * fminf(1.0f, seconds * 6.0f);
        const float kx = 1.0f + 0.30f * center, ky = 1.3f + 0.22f * center, kz = 1.0f + 0.16f * center;
        unsigned i = 0;
        for (int z = 0; z < RNDR_Z; ++z)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int x = 0; x < RNDR_X; ++x, ++i) {
                    const float v = cosf(3.14159265f * kx * (x + 0.5f) / RNDR_X) *
                                    cosf(3.14159265f * ky * (y + 0.5f) / RNDR_Y) *
                                    cosf(3.14159265f * kz * (z + 0.5f) / RNDR_Z);
                    strength[i] = uint8_t(fminf(255.0f, fabsf(v) * 255.0f));
                    sign[i] = v >= 0.0f ? 1 : -1;
                }
        const uint8_t cut = shareThreshold(strength, Voxels, visible);
        const bool flip = (clock.beats & 1) != 0;
        const uint8_t hue = uint8_t(clock.beats * 3);
        clearAll();
        i = 0;
        for (int z = 0; z < RNDR_Z; ++z)
            for (int y = 0; y < RNDR_Y; ++y)
                for (int x = 0; x < RNDR_X; ++x, ++i) {
                    if (strength[i] <= cut) continue;
                    const bool positive = (sign[i] > 0) != flip;
                    const CRGB color = paletteColor(palette, uint8_t(uint8_t(hue + (positive ? 0 : 128))));
                    plot(x, y, z, scaled(color, 0.35f + 0.65f * (strength[i] - cut) / fmaxf(1.0f, 255.0f - cut)));
                }
        char detail[72];
        snprintf(detail, sizeof(detail), "Singing Cube center=%.1f visible=%.2f", double(center), double(visible));
        debug(audio, detail);
        showCube();
    }
}

// 8. Box Music v2 (owner's direction, 2026-11-29): the full Box textures,
// each with its own musical link; the shaders themselves are not changed
// (their math is repeated here so TextureEngine stays as it is).
//   0 Linear flow: louder lights more of the palette's colors, in palette
//     order, each color's slabs complete before the next color appears;
//     the slabs rock on the beat for 4 beats, then travel one color band
//     per beat for 4.
//   1 Distance field: the balls rock back and forth once per beat for 4
//     beats, then orbit for 4; louder makes them bigger until they merge.
//   2 Tartan: the planes drift in steps on the beat; louder lights more of
//     the planes around each main plane (quiet: thin skeleton).
//   3 Noise field: the clouds travel one step per beat; louder zooms in to
//     bigger, merged clouds.
//   4 Hiphotic: the lattice tightens on each beat and relaxes ("breathes"),
//     its colors travel one full cycle per 4 beats; louder is more saturated.
namespace {
    // Position on a rock-then-flow cycle of 8 beats: beats 0-3 swing back and
    // forth once per beat around a resting point, beats 4-7 travel one `step`
    // per beat (eased). Continuous across every beat boundary.
    float rockThenFlow(uint32_t beats, float fraction, float eased, float step, float swing) {
        const uint32_t cycle = beats % 8;
        const float flowed = float((beats / 8) * 4 + (cycle > 4 ? cycle - 4 : 0));
        if (cycle < 4) return step * flowed + swing * sinf(TwoPi * fraction);
        return step * (flowed + eased);
    }
}

void Audio::boxMusic(uint8_t look) {
    look %= 5;
    static const char *const names[] = {"flow", "distance", "tartan", "noise", "hiphotic"};
    const CRGBPalette16 palette = look == 2 ? CRGBPalette16(RainbowColors_p) : PaletteUtils::getRandomPalette(false);
    BeatCounter clock;
    uint32_t lastMs = millis();
    float level = 0.3f, zoom = 16.0f;
    while (TestDemo::audioRoutineRunning()) {
        const auto audio = RemoteInputs::audio();
        const float seconds = elapsedSeconds(lastMs);
        clock.update(audio);
        const float target = volumeLevel(audio);
        level += (target - level) * fminf(1.0f, seconds * (target > level ? 6.0f : 2.0f));
        const float eased = clock.eased();
        clearAll();
        if (look == 0) {
            const int position = int(lroundf(rockThenFlow(clock.beats, clock.fraction, eased, 32.0f, 10.0f + 22.0f * level)));
            const float limit = 32.0f * (1.0f + 7.0f * level); // Palette index range lit, from the start of the palette.
            for (int z = 0; z < RNDR_Z; ++z)
                for (int y = 0; y < RNDR_Y; ++y)
                    for (int x = 0; x < RNDR_X; ++x) {
                        const uint8_t index = uint8_t(x * 11 + y * 7 + z * 13 + position);
                        const float inside = (limit - float(index)) / 6.0f; // Soft edge of the last color.
                        if (inside <= 0.0f) continue;
                        plot(x, y, z, scaled(ColorFromPalette(palette, index, 255, LINEARBLEND), inside));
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
                        plot(x, y, z, core ? CRGB::White
                                           : ColorFromPalette(palette, uint8_t(min(255, int(sum * 64)) + (colorPhase / 2)), 255, LINEARBLEND));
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
        } else if (look == 3) {
            // Coordinate step per voxel: 24 (fine) when quiet to 10 (big clouds) when loud.
            zoom += ((24.0f - 14.0f * level) - zoom) * fminf(1.0f, seconds * 0.8f);
            const uint32_t phase = uint32_t(100.0f * (float(clock.beats) + eased));
            for (int z = 0; z < RNDR_Z; ++z)
                for (int y = 0; y < RNDR_Y; ++y)
                    for (int x = 0; x < RNDR_X; ++x) {
                        const uint8_t raw = inoise8(uint16_t(20000 + int((x - RNDR_CX) * zoom)), uint16_t(20000 + int((y - RNDR_CY) * zoom)),
                                                    uint16_t(20000 + int((z - RNDR_CZ) * zoom) + phase));
                        plot(x, y, z, ColorFromPalette(palette, uint8_t(raw * 2 - phase), 255, LINEARBLEND));
                    }
        } else {
            const uint32_t phase = uint32_t(85.0f * (float(clock.beats) + eased));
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
            const uint8_t saturation = uint8_t(110.0f + 145.0f * level);
            for (int z = 0; z < RNDR_Z; ++z)
                for (int y = 0; y < RNDR_Y; ++y)
                    for (int x = 0; x < RNDR_X; ++x)
                        plot(x, y, z, CRGB(CHSV(sin8(uint8_t(hx[x] + hy[y] + hz[z] + (phase * 3) / 4)), saturation, 255)));
        }
        char detail[80];
        snprintf(detail, sizeof(detail), "Box Music look=%s level=%.2f beats=%lu", names[look], double(level),
                 (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}
