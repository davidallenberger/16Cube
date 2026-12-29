// Audio cards that divide the cube and pulse on every beat: Cube Division,
// Tetra Division, and Lattice, which shows both as guests.
//
// No tunnels here: a tunnel only reads from one side of the cube, and an
// effect must work from any viewpoint. Cube Division Beat carries the idea.
#include "Audio.h"
#include "AudioCards.h"
#include "CubeLightLook.h"
#include "GeometryEngine.h"
#include "PhraseSteps.h"
#include "TestDemo.h"
#include <new>

using namespace AudioCards;

// Beat-pulse wireframes. Cube Division uses this motion (BeatPulse): on each
// beat the wireframe starts small and expands within ~0.2 beat to a size set by
// loudness, then shrinks back and fades, gone by 3/4 of the beat, so no old
// wireframes linger. A half-bright center light keeps the cube from going dark
// between pulses. Lines are crisp: boxes use GeometryEngine::rasterFastBox in
// wireframe mode.
namespace {
    // Crisp box with whole-light corners, GeometryEngine's rasterFastBox
    // (as Freqwave uses), clamped to the canvas, colored by a shader at each
    // light. `mode`: RENDER_WIREFRAME (edges) or RENDER_SOLID (filled).
    // `fullValue`: lift each palette color to full value
    // (PaletteUtils::fullValue: its brightest channel at 255).
    void shadedBox(int x0, int y0, int z0, int x1, int y1, int z1, RenderMode mode, const TextureState &texture,
                   float light, bool fullValue = false) {
        x0 = constrain(x0, 0, RNDR_X - 1);
        x1 = constrain(x1, 0, RNDR_X - 1);
        y0 = constrain(y0, 0, RNDR_Y - 1);
        y1 = constrain(y1, 0, RNDR_Y - 1);
        z0 = constrain(z0, 0, RNDR_Z - 1);
        z1 = constrain(z1, 0, RNDR_Z - 1);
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
}

// Cube Division Beat (after Apotheneum's 1 -> 9 -> many circles).
// Why it works (owner: "clever expansion and recession on the beat based on
// volume"; reuse BeatPulse for other beat cards): the beat decides when, the
// volume decides how far. Each beat restarts the pulse small; for the first
// fifth of the beat the box grows fast and eases into a peak that keeps
// rising with the loudest moment (the kick lands at the beat, the loudness
// swells just after it), so loud hits open wide and soft ones stay small.
// It then recedes to 40% of that peak while fading out, gone by 3/4 of the
// beat. The rest before the next beat leaves nothing stale on the cube, so
// every beat reads as one clean breath sized by the music.
// The cube is cut into equal cubic cells and every cell pulses one shape on
// each beat (BeatPulse). Each cut is held for 8 beats: 1 cell, 8 (2x2x2), 27
// (3x3x3), then 1 again (a 24-beat cycle). The change is a pickup: in the
// second half of the 8th beat the shapes split out of their parent cell (or
// gather into the center before the single one), so the new cut lands on beat
// 1. Loudness sets how much of its cell a shape reaches at its peak (30-100%);
// a dark light always separates neighbors. Dropped stages: 2x2x4 "16" (flat
// slabs) and 4x4x4 "64". The cycle counts beats from the card's start (there is
// no bar detection).
// Colors: the static Spatial Gradient shader (it does not move), from the
// TextureEngine helper getSmartPalette (any palette, or 1 in 8 a single vibrant
// color), chosen again only when the number of shapes changes. No white flash.
// Crisp wireframe boxes (rasterFastBox).
void Audio::cubeDivision() { cubeDivision(false); }

// Alternate: `fullValue` lifts the palette colors to full value ("Cube Division
// Beat Full Value" card).
// Elastic: the stages run on PhraseSteps from the first stage when the card
// starts, 4-12 beats each (repeat pulses are the spare beats; the pickup always
// takes the last beat), so each split lands on beat 1 of the phrase without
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
                                const float fromH =
                                    fmaxf(0.5f, (0.5f * parentCell - (parentCells > 1 ? 1.0f : 0.5f)) * size);
                                c = fromC + (home - fromC) * travel;
                                h = fromH + (half - fromH) * travel;
                            }
                            lo[a] = int(lroundf(c - h)); // Crisp: edges on lights.
                            hi[a] = max(lo[a] + 1, int(lroundf(c + h)));
                        }
                        shadedBox(lo[0], lo[1], lo[2], hi[0], hi[1], hi[2], RENDER_WIREFRAME, texture, light,
                                  fullValue);
                    }
        // Center seed only while no shape is lit: it just shows the cube isn't
        // dead between pulses or before a beat.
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

// Tetra Division Beat: Cube Division Beat's pulse on the tetrahedron
// gap-fill idea (the ambient Tetrahedron Gap Fill cards). Three stages of 8
// beats (a 24-beat cycle; each change lands on beat 1), 1 -> 4 -> 8 (the corner
// shapes are the interesting part, so the center gets a third of the time, not
// half):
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
// Elastic: the stages run on PhraseSteps, as Cube
// Division's: stage 1 at once when the card starts, 4-12 beats a stage so
// each change lands on beat 1 of the phrase without skipping, and a drop
// restarts at the tetrahedron.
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
    // the Lattice guest.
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
            PaletteUtils::logTexture(name, MODE_SPATIAL_GRADIENT, PaletteUtils::lastPaletteDescription(),
                                     unsigned(stage + 1));
            chosenFor = stage;
        }
        const float size = pulse.size, light = pulse.light;
        const int flip = (steps.cycleStep() / 3) % 2 ? -1 : 1; // Every other cycle uses the other corner set.
        clearAll();
        if (light > 0.0f) drawTetraStage(stage, flip, size, light, texture);
        // Center seed only while nothing is lit: it just shows the cube isn't
        // dead; always on, it read as a stray core.
        if (light <= 0.0f) drawCenterSeed(texture.getColor(uint8_t(RNDR_CX), uint8_t(RNDR_CY), uint8_t(RNDR_CZ)));
        char detail[200];
        snprintf(detail, sizeof(detail),
                 "%s palette=%s beat=%lu stage=%s%s size=%.2f light=%.2f step=%u/%u stretch=%+d phrase=%u drops=%lu",
                 name, paletteName.text, (unsigned long)clock.beats, stageNames[stage], flip < 0 ? " flipped" : "",
                 double(size), double(light), unsigned(steps.beat() + 1), unsigned(steps.length()),
                 int(steps.stretch()), unsigned(audio.beatInPhrase()), (unsigned long)steps.restartCount());
        debug(audio, detail);
        showCube();
    }
}

// Lattice pictures (after the Apotheneum video at 1:10-1:20, where every hit
// cuts to a new picture: the cut is the beat). Its cross hatch is lines on a
// surface; Tartan's crossing planes failed here because a plane in a 16^3
// volume is a wall (256 lights) that hides everything behind it, lit 23-89% of
// the cube and drifting. So the cross hatch here is made of rods, not planes: a
// sparse lattice of crisp one-light rods along two of the three axes (three
// read as chaos, owner), spacing 3-5, see-through from every side, each rod its
// own full-value Rainbow hue. Used by the Lattice card below.
//   Motions alternate: slide or scissor (a coin
//     flip), then sway, then slide or scissor ... All on the beat clock:
//       Slide: the whole lattice glides one spacing per 2 beats in a random
//         direction: along one axis or a diagonal of two, either way, never
//         along a rod set's own length (it would not move).
//       Scissor: the two rod sets glide opposite ways, each across a random
//         one of its cross axes, one spacing per 2 beats.
//       Sway: each rod sways sideways in a sine (1.5 lights), neighbors out
//         of phase, one swing per 2 beats.
//     Rods always stay straight: every motion moves a whole rod sideways.
//     Positions round to whole lights (crisp) and wrap around the cube. The
//     serial log names each picture's motion and direction.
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
                    if (d[k])
                        n += snprintf(directionText + n, sizeof(directionText) - n, "%c%c", d[k] > 0 ? '+' : '-',
                                      axisName(k));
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
                          motionName(motion), directionText, spacing, axisName(off == 0 ? 1 : 0),
                          axisName(off == 2 ? 1 : 2), unsigned(hueStart), unsigned(hueStep));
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
                        const CRGB color =
                            PaletteUtils::fullValue(ColorFromPalette(RainbowColors_p, hue, 255, LINEARBLEND));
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

// Lattice: a card that follows the tempo (owner: the cuts are right above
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
//     Lock: unlocked, the BPM is the tracker's guess;
//     on Enya it was locked 1-6% of the time and read 133-166 for 66-85. Either change waits for the
//     next bar line (beat 1 or 5 of the phrase) and starts with a lattice.
//     Tempo detection can read half or double time; the BPM is in the
//     debug line and the serial log to spot such songs.
// Phrase position from the command board when known, else the beat count.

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
        // counts as fast (unlocked, the BPM is a guess, often double on
        // beatless music such as Enya).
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
                          guest == CubeGuest
                              ? (cells == 2 ? " 8 cells" : " 27 cells")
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
        snprintf(gate, sizeof(gate), "bpm=%.0f%s %s=%lu", double(audio.bpm),
                 audio.tempoLocked ? " locked" : " unlocked", frenetic ? "slow" : "fast",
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
