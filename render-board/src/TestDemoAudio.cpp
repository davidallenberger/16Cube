#include "TestDemo.h"
#include "Audio.h"

namespace {
    struct AudioRoutine {
        bool enabled;
        const char *name;
        void (*draw)();
    };

    // Approved Waverly looks: Rainbow and Party for each palette-driven
    // mechanism, plus Hiphotic's native colors. One look is chosen per visit.
    struct WaverlyLook {
        const char *name;
        ShaderMode shader;
        uint8_t palette;
        bool columnGradient;
    };

    const WaverlyLook waverlyLooks[] = {
        {"Waverly Gradient Cycle Rainbow", MODE_LINEAR_FLOW, 0, true},
        {"Waverly Gradient Cycle Party", MODE_LINEAR_FLOW, 4, true},
        {"Waverly Linear Flow Rainbow", MODE_LINEAR_FLOW, 0, false},
        {"Waverly Linear Flow Party", MODE_LINEAR_FLOW, 4, false},
        {"Waverly Noise Field Rainbow", MODE_NOISE_FIELD, 0, false},
        {"Waverly Noise Field Party", MODE_NOISE_FIELD, 4, false},
        {"Waverly Distance Field Rainbow", MODE_DISTANCE_FIELD, 0, false},
        {"Waverly Distance Field Party", MODE_DISTANCE_FIELD, 4, false},
        {"Waverly Distortion Waves Rainbow", MODE_DISTORTION_WAVES, 0, false},
        {"Waverly Distortion Waves Party", MODE_DISTORTION_WAVES, 4, false},
        {"Waverly Hiphotic Native", MODE_HIPHOTIC, 0, false},
    };
    constexpr size_t WAVERLY_LOOK_COUNT = sizeof(waverlyLooks) / sizeof(waverlyLooks[0]);
    uint8_t waverlyLook = 0;
    bool waverlyLookSelected = false;

    void ensureWaverlyLook() {
        if (!waverlyLookSelected) {
            // Equal chances for six mechanisms; Hiphotic ignores palettes.
            // Keep all approved palettes available to the other mechanisms.
            const uint8_t mechanism = uint8_t(random(6));
            waverlyLook = mechanism == 5 ? 10 : mechanism * 2 + uint8_t(random(2));
            waverlyLookSelected = true;
        }
    }

    // One registered wrapper supplies the chosen look to the single drawing
    // function. Palette objects stay local; the table stores only small IDs.
    void drawWaverly() {
        ensureWaverlyLook();
        const WaverlyLook &look = waverlyLooks[waverlyLook];
        CRGBPalette16 palette = RainbowColors_p;
        if (look.palette == 4) {
            palette = PartyColors_p;
        }
        char scheme[80];
        snprintf(scheme, sizeof(scheme), "%s | %s%s", PaletteUtils::shaderName(look.shader),
                 look.shader == MODE_HIPHOTIC ? "Native HSV" : look.palette == 4 ? "Party" : "Rainbow",
                 look.columnGradient ? " (cycling column gradient)" : "");
        PaletteUtils::logColor("Waverly", scheme);
        // Use the normal managed duration, Next and Hold policy.
        Audio::waverly(look.shader, palette, look.columnGradient);
    }

    // One breathing card, with equal chances for each spatial pattern.
    // Remember the choice across source/mode restarts, just like Waverly.
    const AudioRoutine breathePatterns[] = {
        {true, "Breathe Sphere", &Audio::animateBpmSphere},
        {true, "Breathe Checkerboard", &Audio::animateBpmCheckerboard},
        {true, "Breathe Diagonal", &Audio::animateBpmDiagonal},
        {true, "Breathe Helix", &Audio::animateBpmHelix},
    };
    constexpr size_t BREATHE_PATTERN_COUNT = sizeof(breathePatterns) / sizeof(breathePatterns[0]);
    uint8_t breathePattern = 0;
    bool breathePatternSelected = false;

    void ensureBreathePattern() {
        if (!breathePatternSelected) {
            breathePattern = uint8_t(random(long(BREATHE_PATTERN_COUNT)));
            breathePatternSelected = true;
        }
    }

    void drawBreathe() {
        ensureBreathePattern();
        breathePatterns[breathePattern].draw();
    }

    // THE APPROVED AUDIO DECK. Set enabled=false to leave a work-in-progress
    // routine out of unattended playback. Its Audio:: method can still exist
    // and be called directly. These entries NEVER mix with the normal deck.
    // Descending playback starts at the last enabled card after a flash.
    void drawRandomCornerBurst() {
        Audio::cornerBurst(uint8_t(random(3))); // Plane, sphere or box.
    }

    void drawBouncingBalls() {
        // Keep only the paired 4x4 inward layout; the single-set clockwise
        // audition was removed at the owner's request.
        Audio::bouncingBalls(Audio::BouncingBallsPattern::OrbitInward);
    }

    void drawRandomGeq() {
        if (random(3) < 2) Audio::animateSurroundGEQ();
        else Audio::animateInwardGEQ();
    }

    void drawRandomParticleGeq() {
        void (*const layouts[])() = {
            &Audio::animateParticleGeqClusters,
            &Audio::animateParticleGeqTiles,
            &Audio::animateParticleGeqPairedBands
        };
        layouts[random(sizeof(layouts) / sizeof(layouts[0]))]();
    }

    int frequencyPlaneLook = -1;

    bool useFrequencyDiscs() {
        if (frequencyPlaneLook < 0) frequencyPlaneLook = int(random(2));
        return frequencyPlaneLook == 1;
    }

    void drawFrequencyPlanes() {
        Audio::frequencyPlanes(useFrequencyDiscs());
    }

    void drawRandomFreqwave() {
        using Shape = Audio::FreqwaveShape;
        Audio::freqwave(random(2) == 0 ? Shape::WireframeBox : Shape::Sphere);
    }

    int audioShapeLook = -1; // 0 cylinder, 1 octahedron; chosen once per visit.

    bool useOctahedron() {
        if (audioShapeLook < 0) audioShapeLook = int(random(2));
        return audioShapeLook == 1;
    }

    // Box Music's looks as separate cards (owner, 2026-11-30; Noise removed 2026-12-01).
    // Alternates (owner, 2026-12-02), each right after its routine.
    void drawCubeDivisionFullValue() { Audio::cubeDivision(true); }
    // Try set (owner, 2026-12-04): elastic steps locked to the phrase,
    // each right after its original so it plays just before it.
    // Frequency Cubes (owner, 2026-12-02): a coin flip per visit grows the
    // cubes from the center outward or from the 8 corners inward.
    void drawFrequencyCubes() { Audio::frequencyCubes(random(2) != 0); }

    // The Palette and Shape Color Auditions (2026-12-03) were review cards,
    // removed the same day once the owner finished (docs/PALETTE_REVIEW.md,
    // docs/SHAPE_COLOR_REVIEW.md). Never committed.

    void drawBoxFlow() { Audio::boxMusic(0); }
    void drawBoxDistance() { Audio::boxMusic(1); }
    // Fluid versions (owner, 2026-12-02): MusicClock instead of rock-and-step.



    void drawRandomAudioShape() {
        if (useOctahedron()) Audio::animateOctahedron();
        else Audio::animateCylinder();

    }

    // TRIALS (none active). A trial card sits right after its routine, so
    // descending playback shows it immediately before the existing card, and
    // shares that routine's shape/pattern so Next/Previous compare only the
    // change (see releaseLooks).
    const AudioRoutine audioRoutines[] = {
        {false, "Julia Volume", &Audio::animateJulia}, // Off (owner, 2026-12-03): not enough going on.
        {true, "Waverly", &drawWaverly},
        // Volume-obvious routines play just before Waverly (owner, 2026-11-28).
        {true, "Drift Rose Volume", &Audio::animateDriftRose},
        {true, "Plasmoid Depth Mirror", &Audio::animatePlasmoidMirrored},
        // Complete (owner, 2026-12-03: "a good balance of capturing the beat
        // and volume to move a pattern"): Music Box: Soap, Soap's carried dye
        // on a musical clock, full-value Rainbow; plays just before Plasmoid.
        {true, "Music Box: Soap", &Audio::boxSoap},
        // Complete (owner, 2026-12-03): Music Box: Linear Flow (rock 8, lurching
        // travel 8, freeze 8 flipping to the opposite colors each beat; any
        // palette reads well), plays just before Soap.
        {true, "Music Box: Linear Flow", &drawBoxFlow},
        // Complete (owner, 2026-12-03): Music Box: Distance Field (balls rock 8,
        // travel 8, freeze 8 with 1/8 color steps; legible palettes only, see
        // PaletteUtils::paletteBlockedFor), plays just before Linear Flow.
        {true, "Music Box: Distance Field", &drawBoxDistance},

        {false, "Puddles", &Audio::animatePuddles}, // Off 2026-11-28: timer-driven, not tied to the music.
        // Off (owner, 2026-12-02): Puddle Beat captures what Puddle Peak was after.
        {false, "Puddle Peak", &Audio::animatePuddlePeak},
        {true, "Puddle Beat", &Audio::animatePuddleBeat}, // Bursts on every beat (2026-12-02); replaces Puddle Peak.
        {true, "Breathe", &drawBreathe},
        {false, "Attack Monitor", &Audio::animateAttackMonitor},
        {true, "Corner Burst", &drawRandomCornerBurst},
        {true, "Freqwave", &drawRandomFreqwave}, // Related idea: plays just before Corner Burst.
        // Complete (owner, 2026-12-01; on, no further work planned): Crystal, at the back of the new
        // beat-driven cards, right after Audio Rain.
        // Complete (owner, 2026-12-02): Rotating Planes, among the other
        // beat-driven cards, right after Crystal.
        // Complete (owner, 2026-12-02): Tile Planet (the 4x4 Hexoplanet,
        // renamed) plays right after Rotating Planes. Palette Rainbow won and
        // took the name (owner, 2026-12-04): tumbling texture, rising tiles
        // turn one held Rainbow color.
        {true, "Tile Planet", &Audio::tilePlanet},
        {true, "Rotating Planes", &Audio::rotatingPlanes},
        // Complete (owner, 2026-12-03): Vector Arms Audio, "as good as Vector
        // Arms gets" (beat lurch along its path, AA rays swelling with
        // loudness), plays just before Rotating Planes, whose scheme it follows.
        {true, "Vector Arms Audio", &Audio::vectorArms},
        // Elastic since 2026-12-04 (owner retired the shared-beat-count version).
        {true, "Crystal", &Audio::crystal},
        // Complete (owner, 2026-12-01): Audio Rain plays right after Cube Division Beat.
        {true, "Audio Rain", &Audio::audioRain},
        // Complete (owner, 2026-12-01): Static Cartoons plays right after Cube
        // Division Beat (similar cards grouped for evaluation, not final order).
        {true, "Static Cartoons", &Audio::staticCartoons},
        // Complete (owner, 2026-12-01): Cymatics (was "Singing Cube 2"), mostly
        // beat driven, plays right after Cube Division Beat.
        {true, "Cymatics", &Audio::cymatics},
        // Complete (owner, 2026-12-01): Cube Division Beat (wireframe, static
        // Spatial Gradient colors).
        // Elastic since 2026-12-04 (owner retired the shared-beat-count version).
        {true, "Cube Division Beat", &Audio::cubeDivision},
        // Audition (owner, 2026-12-03): Cube Division's pulse on the
        // tetrahedron gap-fill idea, wireframe and static gradient.
        {true, "Tetra Division Beat", &Audio::tetraDivision},
        // Trial (owner, 2026-12-04/05, after the Apotheneum video): Lattice,
        // a calm moving rod lattice below ~100 BPM; above, 4 beats of lattice
        // flips and 4 of a guest card each phrase; plays just before Tetra
        // Division Beat.
        {true, "Lattice", &Audio::lattice},
        // Off (owner, 2026-12-02): judge full-value colors on the full-size cube first.
        {false, "Cube Division Beat Full Value", &drawCubeDivisionFullValue}, // Alternate (2026-12-02).
        {true, "Funky Plank", &Audio::animateFunkyPlank},
        // Music Sheet (Audio::wavyBase, Cube Light "Wavy base" port) removed
        // from the deck (owner, 2026-12-04); the code stays for
        // tools/cube_light_compare.
        // Trial (owner, 2026-12-04): Music Sheet with a beat lurch,
        // anti-aliased as Rocking Sine Wave, at Music Sheet's own loudness
        // and colors (kept over Smooth).
        {true, "Music Sheet Lurch Smooth Calm", &Audio::musicSheetLurchSmoothCalm},
        {true, "Bouncing Balls Audio", &drawBouncingBalls},
        {true, "Bouncing Balls Wave", &Audio::bouncingWave}, // Complete (2026-12-01): plays just before Bouncing Balls Audio. Dim flash (2026-12-03).
        // Complete (owner, 2026-12-03): Air Dancer, tube men on physics after
        // Bouncing Balls Wave's appeal, Pinwheel Arms' colors at full value;
        // promoted among the finished physical cards, plays just before
        // Bouncing Balls Wave (after Fire Audio).
        {true, "Air Dancer", &Audio::airDancer},
        // Complete (owner, 2026-12-03): Fire Audio (the Voice version won over
        // Strong), with the other physical-energy cards: plays just before
        // Bouncing Balls Wave.
        // Voice model since 2026-12-04 (owner retired the mid-band voice cue).
        {true, "Fire Audio", &Audio::fireAudio},
        {true, "PS GEQ", &drawRandomParticleGeq},
        {true, "GEQ", &drawRandomGeq},
        {true, "Frequency Planes / Discs", &drawFrequencyPlanes},
        {true, "Frequency Cubes 8 Bands Corner", &drawFrequencyCubes},
        {true, "Audio Shapes", &drawRandomAudioShape},
        // Trial (2026-11-29): Apotheneum-style tempo grid and loudness on Box shaders; plays first.
        // Trials (2026-11-29, AudioTrials.cpp): the backlog's audio ideas; they play first.
        // Box Music's looks (owner, 2026-11-30; Noise removed 2026-12-01).
        // Fluid versions (trial, 2026-12-02), each right after its look so
        // it plays just before it; Box Music Fluid is new.
        // The four Box Music fluid versions and Box Music Fluid left the deck
        // 2026-12-03 (owner: Soap works better). In git.
        // Tartan, Tartan Cycle and Hiphotic were removed 2026-12-03 (owner:
        // simplify). In git.
        // Music Box: Soap moved to the finished cards (owner, 2026-12-03).
        // The Rainbow shader comparison cards (Soap, Distortion Waves, Fluid)
        // were removed 2026-12-03 (owner: they view alike). In git.
        // Try set (owner, 2026-12-04; protocol v8): voice cards, both off
        // after the try set (owner, 2026-12-04).
        {false, "Syllable Sparks", &Audio::syllableSparks},
        {false, "Voice Fountain", &Audio::voiceFountain},
        // Diagnostic (2026-11-29): beat flash, bar/phrase floor (v7),
        // intensity and presence pillars, the voice column with syllable
        // flashes and drop edges (v8). Off again after the 2026-12-04 try
        // set (owner).
        {false, "Audio Data Monitor", &Audio::animateAudioDataMonitor},
    };
    constexpr size_t AUDIO_ROUTINE_COUNT = sizeof(audioRoutines) / sizeof(audioRoutines[0]);
    TestDemo::Detail::IndexDeck<AUDIO_ROUTINE_COUNT> audioDeck;
    bool audioDeckBuilt = false;
    TestDemo::PlaybackOrder appliedOrder = TestDemo::PlaybackOrder::Sequential;

    // These are playback state, not effect state. A source/mode escape can
    // skip normal stack cleanup, so stopPlayback() explicitly cancels them.
    bool audioRunning = false;
    bool audioAdvanceRequested = false;
    uint32_t audioStartedMs = 0;

    uint16_t pickAudioIndex(uint16_t limit) {
        return uint16_t(random(long(limit)));
    }

    void ensureAudioDeck() {
        const auto order = TestDemo::audioPlayback().order;
        if (audioDeckBuilt && order == appliedOrder) {
            return;
        }
        const int preserve = audioDeckBuilt && !audioDeck.empty() ? int(audioDeck.current()) : -1;
        audioDeck.clear();
        for (size_t offset = 0; offset < AUDIO_ROUTINE_COUNT; ++offset) {
            const size_t i = order == TestDemo::PlaybackOrder::Descending ?
                AUDIO_ROUTINE_COUNT - 1 - offset : offset;
            if (audioRoutines[i].enabled) {
                audioDeck.add(uint8_t(i));
            }
        }
        audioDeck.start(order == TestDemo::PlaybackOrder::Shuffled, pickAudioIndex, preserve);
        appliedOrder = order;
        audioDeckBuilt = true;
    }

    // Forget a routine's random look when playback leaves it, except while
    // stepping between a trial and its existing routine.
    void releaseLooks(void (*previous)()) {
        const auto next = audioRoutines[audioDeck.current()].draw;
        const auto left = [&](void (*a)(), void (*b)()) {
            return (previous == a || previous == b) && (next == previous || (next != a && next != b));
        };
        if (left(&drawWaverly, &drawWaverly)) waverlyLookSelected = false;
        if (left(&drawBreathe, &drawBreathe)) breathePatternSelected = false;
        if (left(&drawFrequencyPlanes, &drawFrequencyPlanes)) frequencyPlaneLook = -1;
        if (left(&drawRandomAudioShape, &drawRandomAudioShape)) audioShapeLook = -1;
    }

    void advanceAudio() {
        ensureAudioDeck();
        if (audioDeck.empty()) return;
        const auto previous = audioRoutines[audioDeck.current()].draw;
        audioDeck.advance(appliedOrder == TestDemo::PlaybackOrder::Shuffled, pickAudioIndex);
        releaseLooks(previous);
    }

    void retreatAudio() {
        ensureAudioDeck();
        if (audioDeck.empty()) return;
        const auto previous = audioRoutines[audioDeck.current()].draw;
        audioDeck.retreat();
        releaseLooks(previous);
    }
}

TestDemo::AudioPlaybackSettings &TestDemo::audioPlayback() {
    static AudioPlaybackSettings settings;
    return settings;
}

const char *TestDemo::currentAudioRoutineName() {
    ensureAudioDeck();
    if (audioDeck.empty()) {
        return "No enabled audio routines";
    }
    if (audioRoutines[audioDeck.current()].draw == &drawWaverly) {
        ensureWaverlyLook();
    }
    if (audioRoutines[audioDeck.current()].draw == &drawBreathe) {
        ensureBreathePattern();
        return breathePatterns[breathePattern].name;
    }
    if (audioRoutines[audioDeck.current()].draw == &drawFrequencyPlanes) {
        return useFrequencyDiscs() ? "Frequency Discs" : "Frequency Planes";
    }
    return audioRoutines[audioDeck.current()].draw == &drawWaverly ?
        waverlyLooks[waverlyLook].name : audioRoutines[audioDeck.current()].name;
}

void TestDemo::requestNext(Deck deck) {
    if (deck == Deck::Animation) {
        Detail::advanceAnimation();
        return;
    }

    // Select immediately so even a source switch immediately after the press
    // preserves the newly selected routine. The returning old effect must NOT
    // cause another automatic advance at the same time as this manual step.
    advanceAudio();
    audioAdvanceRequested = true;
}

void TestDemo::requestPrevious() {
    retreatAudio();
    audioAdvanceRequested = true;
}

bool TestDemo::audioRoutineRunning() {
    Audio::keepAudioState(); // Shared audio state stays warm across cards.
    if (!audioRunning) {
        return true; // Direct experimental Audio:: calls have no managed timer.
    }
    if (audioAdvanceRequested) {
        return false;
    }
    const uint32_t duration = audioPlayback().durationMs;
    return duration == 0 || routineTimeRemaining(uint32_t(millis() - audioStartedMs), duration);
}

void TestDemo::stopPlayback() {
    audioRunning = false;
    audioAdvanceRequested = false;
    Detail::stopAnimation();
}

void TestDemo::runAudio() {
    Detail::stopAnimation();
    for (;;) {
        ensureAudioDeck();
        if (audioDeck.empty()) {
            // An empty approved list is a dark, responsive audio mode, not
            // an out-of-bounds call or a busy loop. showCube services the OS.
            clearAll();
            showCube();
            continue;
        }

        const AudioRoutine &routine = audioRoutines[audioDeck.current()];
        clearAll();
        audioStartedMs = millis();
        audioAdvanceRequested = false;
        audioRunning = true;
        Serial.printf("Audio routine: %s\r\n", currentAudioRoutineName());
        routine.draw();

        const bool manuallyAdvanced = audioAdvanceRequested;
        audioRunning = false;
        audioAdvanceRequested = false;
        if (!manuallyAdvanced) {
            // Expiry or a normal return advances once. No autonomous timing
            // thread exists: everything happens between drawing routines.
            advanceAudio();
        }
    }
}
