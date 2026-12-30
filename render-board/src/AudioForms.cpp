// Audio cards that build one solid form: Cymatics, Crystal, Tile Planet.
#include "Audio.h"
#include "AudioCards.h"
#include "GeometryEngine.h"
#include "PhraseSteps.h"
#include "TestDemo.h"

using namespace AudioCards;

// Cymatics (named for the study of visible sound patterns: Chladni figures,
// standing waves): pools of light from a 3D standing wave, the two signs in two
// palette colors that swap on every beat. The picture evolves: every 8 beats
// the standing wave moves to the next mode.
//   1. Growth uses song-range loudness (SongRange): the shown share runs
//      from ~4% of the cube in the song's quiet parts to ~65% in its loud
//      parts (rises in ~1/6 s, settles over ~1.5 s), instead of following
//      raw loudness, which barely moves within a song.
//   2. The pool pattern steps every 8 beats through 1x1x1, 2x2x1, 2x2x2,
//      3x3x2 lobes (as Cube Division steps), blending into the next over the
//      first beat.
//   3. The color swap is a quick crossfade (~0.1 beat), not a hard flip.
// Elastic: the modes run on PhraseSteps: the first mode at once when the card
// starts, 4-12 beats a mode so each change lands on beat 1 of the phrase
// without skipping, and a drop restarts at 1x1x1 (blending from the mode on
// show). The color swap and hue step count the card's own beats, so a phrase
// correction never flips colors mid-beat.
// Leave it as it is: a bass ring pushing the pools outward overworked it.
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
        table(nx, RNDR_X, modes[stage][0]);
        table(ny, RNDR_Y, modes[stage][1]);
        table(nz, RNDR_Z, modes[stage][2]);
        table(px, RNDR_X, modes[previous][0]);
        table(py, RNDR_Y, modes[previous][1]);
        table(pz, RNDR_Z, modes[previous][2]);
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

// Crystal. A crystal and its negative space, made and unmade every 32 beats,
// four phases of 8 beats, one layer per beat; the second half mirrors the
// first:
//   1-8   The crystal (an octahedron in 1.5-light layers) grows from its
//         seed until its points reach the outer faces (1-6), rests (7-8).
//   9-16  The 8 corner tetrahedra it leaves empty grow in from the corners
//         all the way to the crystal, no gap (9-14), rest full (15-16).
//   17-24 Rest full (17-18; with 15-16, four beats of the inner pulse
//         around beat 16), then the tetrahedra melt back (19-24).
//   25-32 The crystal rests (25-26), then is unmade (27-32); the seed
//         shows on beat 32 only.
// White pulses on every beat, rests included (owner: a beat with nothing
// happening reads as dead): the crystal's outer surface, the tetrahedra's
// inner surface and, when both are gone, the seed. At full size the
// tetrahedra's inner surface lies against the crystal's faces, so the
// crystal seems to pulse white deep inside the cube (owner's favorite).
// Colors: bands by layer, each layer keeping its color for the whole cycle;
// the next cycle starts from a new place in the palette; one random palette
// per visit; the tetrahedra use the other half of it. Volume plays no part.
// Idea from hex-wall's snowflake pattern (concept only).
// Elastic: the four phases run on PhraseSteps from "crystal grows" when the card starts. Growth and melting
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
    // Nominally a 32-beat cycle (multi-step cycles total a multiple of 8,
    // phases on 8-beat lines): four phases of 8 beats, each 6 steps (one layer
    // per beat) then 2 beats of rest.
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
        // Mirrored: building rests after each growth, unbuilding rests before
        // each melt, so the second half is the first played backwards and the
        // seed shows on beat 32 only.
        switch (phase) {
            case 0:
                crystal = min(step, full);
                corners = 0;
                break;
            case 1:
                crystal = full;
                corners = min(step, full);
                break;
            case 2:
                crystal = full;
                corners = max(0, min(full, full - (step - restBefore)));
                break;
            default:
                crystal = max(0, min(full, full - (step - restBefore)));
                corners = 0;
                break;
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
                    // birth to unmaking (colors drifting in parts that were not
                    // changing were a distraction). Each new 32-beat cycle
                    // starts from a new place in the palette.
                    CRGB color = paletteColor(palette, uint8_t(uint8_t(layer * 24 + cycleShift) + offset));
                    if (surface) color += scaled(CRGB(255, 255, 255), 0.6f * newest);
                    plot(x, y, z, scaled(color, 0.45f + 0.55f * fminf(1.0f, layer / fmaxf(1.0f, size))));
                }
        if (crystal == 0 && corners == 0) {
            // The seed pulses white on the beat too, so the rest is never dead.
            CRGB seed = scaled(paletteColor(palette, uint8_t(0)), 0.5f);
            seed += scaled(CRGB(255, 255, 255), 0.6f * newest);
            GeometryEngine::rasterFastBox(RNDR_CX - 0.5f, RNDR_CY - 0.5f, RNDR_CZ - 0.5f, RNDR_CX + 0.5f,
                                          RNDR_CY + 0.5f, RNDR_CZ + 0.5f, RENDER_SOLID,
                                          [&](uint8_t x, uint8_t y, uint8_t z) { setVoxel(x, y, z, seed); });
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

// Tile Planet (idea from Synesthesia's HEXOplanet by Aiekick, concept only,
// its code is CC BY-NC-SA). A ball of radius 6 that spins steadily about an
// axis tilted 35 degrees from vertical, the axis itself circling slowly, so
// every side passes every viewer and the turning is plain to see: the surface
// moves about 4 lights a second when quiet, up to about 8 when loud, and rising
// columns sweep sideways as they go out. It always tumbles, rising tiles
// included. Its surface is tiled 4x4 on each of the six cube-sphere faces into
// four groups. On each beat one group's tiles rise outward as columns: up in
// the first 0.2 beat, back down by 0.8 beat, the groups taking turns (4 beats a
// round). Song-range loudness sets how far the columns reach (1 to 3.5 lights).
// Colors: a texture painted on the ball in the planet's own frame, so it
// tumbles with it, each column carrying the color of the surface spot it
// rises from. Shader, one of four at random (owner's list): Uniform Cycle
// (one color shifting over time), Spatial Gradient (a frozen 3D map),
// Linear Flow (moving waves of the palette) or Hiphotic (its own HSV math);
// the palette from the full pool (Hiphotic: native HSV). A rising tile
// turns one solid color, the hue of a rainbow that cycles all the time (a
// turn in ~2.6 s), taken as it starts to rise and held until it lands. All
// colors lifted to full value (rule 19); shader, palette and the lift
// color are named in the debug line.
// Tried first: 3x3 tiles, which at radius 6 flattened against the walls as
// big slabs, and a slow three-axis tumble, which read as no movement.
void Audio::tilePlanet(uint8_t choice) {
    const char *const name = "Tile Planet";
    static const ShaderMode shaders[] = {MODE_UNIFORM_CYCLE, MODE_SPATIAL_GRADIENT, MODE_LINEAR_FLOW, MODE_HIPHOTIC};
    const ShaderMode shader = shaders[choice % 4];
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
        const float rise =
            audio.volumeSm > 2 ? (f < 0.2f ? smoothStep(f / 0.2f) : 1.0f - smoothStep((f - 0.2f) / 0.6f)) : 0.0f;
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
                    if (ax >= ay && ax >= az) {
                        face = p.x > 0 ? 0 : 1;
                        u = p.y / ax;
                        v = p.z / ax;
                    } else if (ay >= az) {
                        face = p.y > 0 ? 2 : 3;
                        u = p.x / ay;
                        v = p.z / ay;
                    } else {
                        face = p.z > 0 ? 4 : 5;
                        u = p.x / az;
                        v = p.y / az;
                    }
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
                    const CRGB color =
                        texture.getColor(texel(p.x * s, RNDR_CX, RNDR_X), texel(p.y * s, RNDR_CY, RNDR_Y),
                                         texel(p.z * s, RNDR_CZ, RNDR_Z));
                    plot(x, y, z, PaletteUtils::fullValue(color));
                }
        char detail[200];
        snprintf(detail, sizeof(detail),
                 "%s shader=%s palette=%s (full value) lift=%s group=%d height=%.1f spin=%.0f/s level=%.2f beats=%lu",
                 name, PaletteUtils::shaderName(shader), paletteName.text, "solid Rainbow cycle", active,
                 double(height), double(spinRate), double(level), (unsigned long)clock.beats);
        debug(audio, detail);
        showCube();
    }
}
