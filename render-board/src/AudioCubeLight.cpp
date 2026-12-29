// Audio cards by Peter Organisciak, from Cube Light (credit and license:
// CubeLightLook.h): Music Sheet, Static Cartoons, Audio Rain and Rotating
// Planes. Vector Arms Audio is ours, moved by Rotating Planes' audio scheme.
#include "Audio.h"
#include "AudioCards.h"
#include "CubeLightLook.h"
#include "GeometryEngine.h"
#include "TestDemo.h"
#if INCLUDE_CURATED_PALETTES
#include "CuratedPalettes.h"
#endif

using namespace AudioCards;

namespace {
    float unitRandom() { return float(random(65536)) / 65536.0f; }
}

// Music Sheet Lurch Smooth Calm. The waves are Peter Organisciak's
// wavy-sheet pattern with its "Wavy base" preset (Cube Light),
// redrawn with this deck's lessons. The motion already matched the
// browser (tools/cube_light_compare); what the browser adds is a camera orbit
// that speeds up on each beat and a glow that hides a soft, thick sheet.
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
//   Colors: a varied choice (a random shader with a
//     full-pool palette, solid 1 in 8, at 1x texture speed).
//   Loudness and brightness: the preset's (volume 0-100 x 0.5, up to
//     ~1.6x).
// A crisp version, one whole light per column, looked wrong next to our
// anti-aliased sheets; a jumpier one (loudness x 1.2) was too much.
void Audio::musicSheetLurchSmoothCalm() {
    constexpr bool calm = true; // false: jumpier loudness, full-value colors.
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
        snprintf(detail, sizeof(detail),
                 "%s shader=%s palette=%s%s amp=%.2f beat=%.2f rate=%.2fx level=%.2f bass=%.2f mid=%.2f treble=%.2f",
                 name, PaletteUtils::shaderName(plan.sMode), paletteName.text, calm ? "" : " (full value)",
                 double(audioAmp), double(beat), double(rate), double(level), double(bass), double(mid),
                 double(treble));
        debug(audio, detail);
        showCube();
    }
}

// Static Cartoons: Peter Organisciak's tv-static pattern (Cube Light) with
// its "static cartoons" preset. A black cube; on every beat a burst of glitches
// (17 on 10^3) flashes at random lights, each a white center with pure red,
// green and blue arms shooting out along three different axis directions. A
// glitch snaps on in 15% of its life (0.3 s, +-40%) and fades out; the beat
// stretches the arms (armLen 1 + beatArm x beat envelope); beatArm itself
// sweeps 0 -> 4 -> 0 over 8 s (the preset's pingpong mod, 0.25 steps). No
// ambient glitches, no gray background. Arms are 0.8 of the center and taper
// outward as in Cube Light, but end on whole lights (no anti-aliased tip).
// Palettes are shown as designed.
// Colors: every 16 beats a new choice, each equally likely: one of our non-dark
// random palettes (getRandomPalette(false)), shown through the static Spatial
// Gradient shader (never moves) so each lit light, center and arms alike, takes
// the field's color where it is and the beats reveal parts of one hidden
// colored field; or Cube Light's classic look (white centers, pure
// red/green/blue arms), which is just one more choice and so comes up rarely.
// Every choice is logged and named in the debug line, so a bad-looking palette
// can be identified.
void Audio::staticCartoons() {
    struct Glitch {
        int8_t x, y, z;
        uint8_t dir[3];
        uint32_t bornMs;
        float lifeMs;
    };
    static constexpr int8_t step[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    constexpr float volumeScale = float(Voxels) / 1000.0f;
    constexpr int maxGlitches = int(24 * volumeScale + 0.5f);
    static Glitch glitches[maxGlitches];
    int count = 0;
    const int beatSpawn = int(lroundf(17.0f * volumeScale));
    TextureState texture(MODE_SPATIAL_GRADIENT, RainbowColors_p); // Never advanced: static.
    // Choices the palette picker can make, plus one for the classic look.
#if INCLUDE_CURATED_PALETTES
    unsigned palettes = 0;
    for (const auto &entry : CuratedPalettes::entries)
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
        // The palette as designed (no full-value lift).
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
                do g.dir[1] = uint8_t(random(6));
                while (g.dir[1] == g.dir[0]);
                do g.dir[2] = uint8_t(random(6));
                while (g.dir[2] == g.dir[0] || g.dir[2] == g.dir[1]);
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
                // fractional tip.
                const int cells = int(lroundf(arm));
                for (int k = 1; k <= cells; ++k) {
                    const float v = env * 0.8f * (1.0f - 0.15f * k / clScale);
                    if (v * 255.0f <= 1.0f) break;
                    const uint8_t level = uint8_t(lroundf(255.0f * v));
                    const int ax = g.x + st[0] * k, ay = g.y + st[1] * k, az = g.z + st[2] * k;
                    maxVoxel(ax, ay, az,
                             tint(ax, ay, az, CRGB(ch == 0 ? level : 0, ch == 1 ? level : 0, ch == 2 ? level : 0),
                                  fminf(1.0f, v)));
                }
            }
            glitches[alive++] = g;
        }
        count = alive;
        char detail[112];
        snprintf(detail, sizeof(detail), "Static Cartoons palette=%s glitches=%d beatArm=%.2f arm=%.1f beats=%lu",
                 paletteName.text, count, double(beatArm), double(arm), (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

// Audio Rain: the owner's Rain base (Patterns::animateRain: a pool of
// drops falling down random columns, each drawn as a head plus a dimmer
// tail light above it, falling through the floor) driven by Cube Light's
// rain pattern (Peter Organisciak) with the owner's settings (its "Space elevator" preset):
// spawn 1 drop/s ambient plus a burst of 20 on every beat (per 10x10 floor;
// no loudness boost); fall speed 12.5 layers/s +-60% per drop, sped up by
// the tempo (x 1 + bpm/120: double at 120 BPM); trail fade 0.52 per 60 fps
// frame; 85-100% brightness per drop. Colors are ours, not Cube Light's: a
// new random palette from our pool every 16 beats, each drop keeping its own
// random spot in it.
// Audio Rain and the ambient Rain stay separate routines: they differ in
// fading versus clearing, per-drop speed and color, and time versus steps.
void Audio::audioRain() {
    struct Drop {
        uint8_t x, y;
        float z, vz;
        uint8_t index;
        float brightness;
    };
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
        snprintf(detail, sizeof(detail), "Audio Rain palette=%s drops=%d speed=%.2fx beats=%lu", paletteName.text,
                 count, double(speed), (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}

// Rotating Planes: a port of Peter Organisciak's rotating-planes pattern
// (Cube Light) with the owner's settings: 4 planes, rotation 0.05
// rev/s, sweep 0.12, thickness 0.4, audio thickness gain 1.5, level -> speed
// 2.4, beat -> speed kick 5.9, level -> sweep 2.5, beat -> sweep kick 6.0,
// rainbow colors (our RainbowColors_p; each plane its own eighth-way hue). Each
// plane's normal turns around the vertical axis while tilting, the planes
// offset a quarter turn apart, and each slides back and forth through the cube.
// Loudness speeds the turning and sliding and fattens the planes; each beat
// kicks both (Cube Light's own bass-onset beat from the shared CubeLightAudio,
// decaying over 0.25 s). Sizes scaled from Cube Light's 10^3 (x1.6). Where
// planes cross, the brighter color wins. The planes fade across their
// thickness, as in Cube Light: a good reason for the soft edge, since a moving
// plane with a hard edge would pop lights on and off.
// The look itself is RotatingPlanesLook in CubeLightLook.h.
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

// Vector Arms Audio: Vector Arms (Streamers) with the music on its own
// path. 8 rainbow rays run from an origin wandering near the middle (+-2 lights
// across, the full height) to tips wandering the whole cube, as the original at
// the animation deck's effect speed 132, with its trails.
// Beat (after Rotating Planes): the wander runs on a musical clock that idles
// at 0.4x the original speed and lurches on each beat (+3x on Cube Light's
// bass-onset envelope, gone in 0.25 s), so the rays step a couple of lights
// forward along the path they already follow, then nearly pause; the average
// stays close to the original's speed. At 16 lights a smooth speed change moves
// things less than a light and the beat vanishes, so the motion is concentrated
// into the beat. The ambient Vector Arms is unchanged.
// Each ray is GeometryEngine's anti-aliased line (a solid core with a one-light
// soft edge: use the AA line, not a halo) at a fixed 0.2-light core radius.
// Loudness does not thicken the rays (0.4 lights and up is blurry). Tried and
// dropped: x2.4 loud and x5.9 beat, which swept too far; a music-driven loop at
// each tip, which jittered; a gentle 1-1.6x clock, which lost the beat. Hues
// drift around the rainbow on the musical clock.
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
        // Fixed thickness: volume does not thicken the arms; the beat lurch is
        // the card's music response.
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
