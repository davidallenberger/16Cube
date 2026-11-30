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

    void drawBoxMusic() {
        constexpr ShaderMode shaders[] = {MODE_LINEAR_FLOW, MODE_NOISE_FIELD, MODE_DISTANCE_FIELD,
                                          MODE_HIPHOTIC, MODE_DISTORTION_WAVES};
        Audio::boxMusic(shaders[random(5)]);
    }

    void drawMusicSurface() { Audio::musicSurface(uint8_t(random(3))); }

    void drawRandomAudioShape() {
        if (useOctahedron()) Audio::animateOctahedron();
        else Audio::animateCylinder();
    }

    // TRIALS (none active). A trial card sits right after its routine, so
    // descending playback shows it immediately before the existing card, and
    // shares that routine's shape/pattern so Next/Previous compare only the
    // change (see releaseLooks).
    const AudioRoutine audioRoutines[] = {
        {true, "Julia Volume", &Audio::animateJulia},
        {true, "Waverly", &drawWaverly},
        {true, "Ensemble Sheets", &Audio::ensembleSheets},
        // Volume-obvious routines play just before Waverly (owner, 2026-11-28).
        {true, "Drift Rose Volume", &Audio::animateDriftRose},
        {true, "Plasmoid Depth Mirror", &Audio::animatePlasmoidMirrored},

        {false, "Puddles", &Audio::animatePuddles}, // Off 2026-11-28: timer-driven, not tied to the music.
        {true, "Puddle Peak", &Audio::animatePuddlePeak},
        {true, "Breathe", &drawBreathe},
        {false, "Attack Monitor", &Audio::animateAttackMonitor},
        {true, "Corner Burst", &drawRandomCornerBurst},
        {true, "Freqwave", &drawRandomFreqwave}, // Related idea: plays just before Corner Burst.
        {true, "Enso Hoops", &Audio::ensoHoops},
        {true, "Funky Plank", &Audio::animateFunkyPlank},
        {true, "Bouncing Balls Audio", &drawBouncingBalls},
        {true, "PS GEQ", &drawRandomParticleGeq},
        {true, "GEQ", &drawRandomGeq},
        {true, "Frequency Planes / Discs", &drawFrequencyPlanes},
        {true, "Frequency Cubes 8 Bands Corner", &Audio::frequencyCubes},
        {true, "Audio Shapes", &drawRandomAudioShape},
        // Trial (2026-11-29): Apotheneum-style tempo grid and loudness on Box shaders; plays first.
        {true, "Box Music", &drawBoxMusic},
        // Trials (2026-11-29, AudioTrials.cpp): the backlog's audio ideas; they play first.
        {true, "Singing Cube", &Audio::singingCube},
        {true, "Build and Drop", &Audio::buildAndDrop},
        {true, "Rail Ride", &Audio::railRide},
        {true, "Crystal", &Audio::crystal},
        {true, "Beat Builder", &Audio::beatBuilder},
        {true, "Beat Architecture", &Audio::beatArchitecture},
        {true, "Knockout", &Audio::knockout},
        {true, "Music Surface", &drawMusicSurface},
        // Diagnostic for the v6 structure data (2026-11-29). Off: presence and
        // strong beats are shelved; intensity is judged through the section scale.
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
