// Music Box: the full Box textures tied to the music.
#include "Audio.h"
#include "AudioCards.h"
#include "AppMemory.h"
#include "PhraseSteps.h"
#include "TestDemo.h"

using namespace AudioCards;

// Box Music: the full Box textures, each with its own musical link; the
// shaders themselves are not changed (their math is repeated here so
// TextureEngine stays as it is).
//   0 Linear flow: the whole palette is always lit;
//     the slabs rock back and forth once per beat for 8 beats, louder swinging
//     wider, then travel forward once per beat for 8. The travel is a lurch (an
//     even glide over the whole beat reads much smaller than the rock): 85% of
//     each step lands in the first 30% of the beat, the rest coasts, and the
//     step is 1.3-3 lights by loudness (the rock's own scaling).
//   1 Distance field: the balls rock back and forth once per beat for 8
//     beats, louder swinging wider, then travel along their orbits for 8;
//     louder also makes them bigger until they merge.
//   Both run a 24-beat cycle (elastic, see BoxStage):
//     rock 8, travel 8, then freeze 8: the picture holds still and each beat
//     every light's color moves 1/8 of the way along the card's own palette.
//     Linear Flow flips half the palette each beat instead (on its straight
//     color ramp a 1/8 step only looked like more travel), on all 8 freeze
//     beats (the first flip looked skipped).
//   Palettes: Linear Flow reads well with any palette and keeps the full
//   random pick; Distance Field uses its shader's block list
//   (PaletteUtils::paletteBlockedFor).
namespace {
    // Box Music's cycle: rock, travel, freeze, 8 beats each (the freeze holds
    // the picture still and only its colors step forward on each beat, see
    // FreezeBands).
    // Elastic: the three run on PhraseSteps from the rock when the card starts,
    // and only the rock stretches (4-12 beats) so the travel starts on beat 1
    // of the phrase; the travel and the freeze stay 8 beats, so the freeze's
    // colors still make exactly one turn. A drop restarts at the rock.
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

    // The freeze: the picture holds still and on each beat every light's color
    // moves 1/8 of the way along the card's own palette (its index or hue +
    // 32), with a quick ~0.16-beat crossfade (about 80 ms at 120 BPM) so it
    // snaps without flickering. The first freeze beat shows the picture exactly
    // as drawn; the 8th step (back to the start) lands on the next cycle's
    // first beat, so the colors make one full turn and the rock resumes on the
    // original colors. (First version: flat 8-color bands, which looked like a
    // different palette.) Linear Flow flips instead: its colors are a straight
    // ramp, so a 32 shift looked exactly like sliding the pattern ~1.7 lights
    // (another travel step). It jumps half the palette (128) each beat,
    // original and opposite colors in turn, as Cymatics flips.
    struct FreezeBands {
        uint8_t amount = 32; // Palette shift per beat; 128 flips.
        // Linear Flow (the first flip looked skipped):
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

// `look`: 0 Linear Flow, 1 Distance Field.
void Audio::boxMusic(uint8_t look) {
    look = look % 2;
    static const char *const names[] = {"flow", "distance"};
    const char *const name = names[look];
    // Distance Field draws from its shader's palette pool (dark and
    // Distance Field block lists). Linear Flow blocks nothing.
    const CRGBPalette16 palette =
        look == 1 ? PaletteUtils::getSmartPalette(MODE_DISTANCE_FIELD) : PaletteUtils::getRandomPalette(false);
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
                    const float lurch =
                        f < 0.3f ? 0.85f * (1.0f - (1.0f - t) * (1.0f - t)) : 0.85f + 0.15f * (f - 0.3f) / 0.7f;
                    offset = flowStep * lurch;
                }
                position = int(lroundf(flowBase + offset));
            }
            for (int z = 0; z < RNDR_Z; ++z)
                for (int y = 0; y < RNDR_Y; ++y)
                    for (int x = 0; x < RNDR_X; ++x) {
                        const uint8_t index = uint8_t(x * 11 + y * 7 + z * 13 + position);
                        plot(x, y, z,
                             bands.active ? bands.color(palette, index)
                                          : ColorFromPalette(palette, index, 255, LINEARBLEND));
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
                        plot(x, y, z,
                             core           ? CRGB::White
                             : bands.active ? bands.color(palette, index)
                                            : ColorFromPalette(palette, index, 255, LINEARBLEND));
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

// Music Box: Soap. Soap's carried dye (TextureEngine's SoapTextureState,
// unchanged) on a musical clock. A domain-warped noise field re-forms in place
// ("boils") and is finer than 16 lights can show, so speeding it up reads as
// churning; Soap's colors keep their shape while they travel, so a faster clock
// reads as the dye racing. Soap's time runs at 0.5x (quiet) to 1x (loud, song
// range) of the ambient card's rate, and each beat shoves it +3x on Cube
// Light's bass-onset envelope (gone in 0.25 s), as Vector Arms' lurch. Silence
// drifts at 0.3x. Palette (some random picks were illegible): Rainbow lifted to
// full value (rule 19); neighboring dye colors always differ in hue and nothing
// is dark.
void Audio::boxSoap() {
    static_assert(SoapTextureState::ScratchBytes <= SHARED_APP_MEMORY_BYTES,
                  "The Soap field must fit the animation arena");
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
