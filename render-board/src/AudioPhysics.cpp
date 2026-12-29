// Audio cards moved by simulated gravity, fed by the beat: Bouncing Balls Wave
// and Air Dancer.
#include "Audio.h"
#include "AudioCards.h"
#include "GeometryEngine.h"
#include "TestDemo.h"

using namespace AudioCards;

// Bouncing Balls Wave. One ball per floor column. Every 2 beats each ball
// resting on the floor is kicked upward at once, by a strength read from Music
// Sheet-style waves at its floor position: two crossing sine waves that keep
// flowing and slowly turn between kicks, so each kick throws a new but related
// slice. After the kick only gravity acts and nothing bounces: the airborne
// balls form the wave's shape, which grows, peaks and falls apart (troughs land
// first, peaks last). Gravity follows the tempo: a ball kicked to the average
// height lands exactly 2 beats later, on the next kick; higher balls are still
// up then and wait for the kick after. Loudness at the kick sets the average
// height (taller when louder); the highest balls reach the ceiling only on the
// loudest kicks. Colors: a random non-solid palette from our pool per visit,
// laid on the floor by the static Spatial Gradient shader; each ball keeps its
// floor spot's color for good, never changing with height or time (changing
// colors in flight would be a mess); resting balls stay dim on the floor.
// Energy: Controls::bouncingWaveGain (1.5) multiplies every kick's height, so
// the tallest balls may fly out of the top and fall back in, and each ball
// flashes white for 90 ms as it leaves the floor. The flash starts dim, at
// white 64 of 255 (Bouncing Balls Audio uses 255).
void Audio::bouncingWave() {
    constexpr uint8_t flashPeak = 64; // Launch flash white at its start.
    struct Ball {
        float z, v, g;
        bool flying;
        uint32_t launchMs;
    };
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
            // Gain (more energetic hits) multiplies the height; the tallest
            // balls may leave the top and fall back in.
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
                if (z > int(ceiling)) {
                    ++flying;
                    continue;
                } // Above the top: out of view.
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
        snprintf(detail, sizeof(detail),
                 "Bouncing Balls Wave palette=%s flash=%u gain=%.2f kicks=%lu average=%.1f flying=%d beats=%lu",
                 paletteName.text, unsigned(flashPeak), double(gain), (unsigned long)kicks, double(average), flying,
                 (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

// Air Dancer: the car-lot inflatable tube men, after Bouncing Balls Wave's
// appeal: the motion comes from physics, the music only feeds it energy on a
// tempo-tuned schedule. Each tube is a chain of light masses (Verlet) pinned at
// its blower: gravity pulls it down, air pressure inside pushes each joint
// toward the line of the segment below it (straightening) and out of the top. A
// sharp fold chokes the air above it, so the top falls limp while pressure
// builds below (the tube's own vent is shut), then the fold pops open and the
// top whips back up: the flail is emergent, not scripted. The blower:
// song-range loudness keeps a steady share of air, and every 2 beats a puff
// (sized by loudness, varied across the tubes by a slowly turning wave, as
// Bouncing Balls Wave's kicks) stands them up; between puffs they sag and fold.
// Gravity follows the tempo, so a tube flops over in about the 2 beats between
// puffs. A slow turning breeze gives the folds a common lean. Silence: the
// blower stops and the tubes lie flopped where they fell (still lit: the cube
// isn't dead).
// Six full-height tubes standing in a ring on the floor, with Pinwheel Arms'
// color rule and thickness:
// each dancer one solid rainbow hue, evenly spaced and drifting together at
// Pinwheel's 21 hue steps a second; each segment GeometryEngine's
// anti-aliased line at Pinwheel Arms' radius 0.24 (soft edge by request).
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
            for (int i = 0; i < nodes; ++i)
                p[i] = prev[i] = {base.x + dir.x * seg * i, base.y + dir.y * seg * i, base.z + dir.z * seg * i};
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
                P a{wind.x + k * (target.x - p[i].x), wind.y + k * (target.y - p[i].y),
                    -gravity + wind.z + k * (target.z - p[i].z)};
                if (i == nodes - 1) {
                    a.x += thrust * q[i] * u[i].x;
                    a.y += thrust * q[i] * u[i].y;
                    a.z += thrust * q[i] * u[i].z;
                }
                const P v{(p[i].x - prev[i].x) * keep, (p[i].y - prev[i].y) * keep, (p[i].z - prev[i].z) * keep};
                prev[i] = p[i];
                p[i] = {p[i].x + v.x + a.x * dt * dt, p[i].y + v.y + a.y * dt * dt, p[i].z + v.z + a.z * dt * dt};
            }
            // Segment lengths (nodes 0 and 1 are the fixed nozzle), then the cube's walls.
            for (int pass = 0; pass < 6; ++pass)
                for (int i = 2; i < nodes; ++i) {
                    const P d = unit(p[i - 1], p[i]);
                    const P want{p[i - 1].x + d.x * seg, p[i - 1].y + d.y * seg, p[i - 1].z + d.z * seg};
                    if (i == 2) {
                        p[i] = want;
                        continue;
                    }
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

// As tall and bright as the cube allows: colors lifted to full value
// (paletteColor; the raw Rainbow palette peaks at 67% on orange, yellow, teal
// and purple), the AA core 0.24, tubes 15 lights long (to the top row), puffs
// 1.0 + 2.0 x loudness^2, so loud beats reach the top (sim: ~14.6 of 15) while
// typical ones stay near 12-13.
// Without music the same physics only flails, so there is no ambient card.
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
