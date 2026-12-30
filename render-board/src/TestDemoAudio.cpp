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

    // The audio deck. Set enabled=false to leave a work-in-progress
    // routine out of unattended playback. Its Audio:: method can still exist
    // and be called directly. These entries never mix with the normal deck.
    // Descending playback starts at the last enabled card after a flash.
    void drawRandomCornerBurst() {
        Audio::cornerBurst(uint8_t(random(3))); // Plane, sphere or box.
    }

    void drawBouncingBalls() {
        // The paired 4x4 inward layout.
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

    // Alternate, right after its routine.
    void drawCubeDivisionFullValue() { Audio::cubeDivision(true); }
    // Frequency Cubes: a coin flip per visit grows the cubes from the center
    // outward or from the 8 corners inward.
    void drawFrequencyCubes() { Audio::frequencyCubes(random(2) != 0); }

    // Box Music's looks as separate cards.
    void drawBoxFlow() { Audio::boxMusic(0); }
    void drawBoxDistance() { Audio::boxMusic(1); }

    void drawRandomAudioShape() {
        if (useOctahedron()) Audio::animateOctahedron();
        else Audio::animateCylinder();
    }

    // A trial card sits right after its routine, so descending playback shows
    // it immediately before the existing card. Similar cards are grouped to be
    // judged together; this is not a final play order.
    const AudioRoutine audioRoutines[] = {
        {false, "Julia Volume", &Audio::animateJulia}, // Off: not enough going on.
        {true, "Waverly", &drawWaverly},
        // Volume-obvious routines play just before Waverly.
        {true, "Drift Rose Volume", &Audio::animateDriftRose},
        {true, "Plasmoid Depth Mirror", &Audio::animatePlasmoidMirrored},
        // Soap's carried dye on a musical clock, full-value Rainbow.
        {true, "Music Box: Soap", &Audio::boxSoap},
        // Rock 8 beats, lurching travel 8, freeze 8 flipping to the opposite
        // colors each beat; any palette reads well.
        {true, "Music Box: Linear Flow", &drawBoxFlow},
        // Balls rock 8 beats, travel 8, freeze 8 with 1/8 color steps; legible
        // palettes only (PaletteUtils::paletteBlockedFor).
        {true, "Music Box: Distance Field", &drawBoxDistance},

        {false, "Puddles", &Audio::animatePuddles}, // Off: timer-driven, not tied to the music.
        // Off: Puddle Beat captures what Puddle Peak was after.
        {false, "Puddle Peak", &Audio::animatePuddlePeak},
        {true, "Puddle Beat", &Audio::animatePuddleBeat}, // Bursts on every beat.
        {true, "Breathe", &drawBreathe},
        {false, "Attack Monitor", &Audio::animateAttackMonitor},
        {true, "Corner Burst", &drawRandomCornerBurst},
        {true, "Freqwave", &drawRandomFreqwave},
        // Tumbling texture; rising tiles turn one held Rainbow color.
        {true, "Tile Planet", &Audio::tilePlanet},
        {true, "Rotating Planes", &Audio::rotatingPlanes},
        // Lurches along its path on the beat, after Rotating Planes' scheme.
        {true, "Vector Arms Audio", &Audio::vectorArms},
        {true, "Crystal", &Audio::crystal},
        {true, "Audio Rain", &Audio::audioRain},
        {true, "Static Cartoons", &Audio::staticCartoons},
        {true, "Cymatics", &Audio::cymatics},
        {true, "Cube Division Beat", &Audio::cubeDivision},
        // Cube Division's pulse on the tetrahedron gap-fill idea.
        {true, "Tetra Division Beat", &Audio::tetraDivision},
        // A calm moving rod lattice below ~100 BPM; above, 4 beats of lattice
        // flips and 4 of a guest card each phrase.
        {true, "Lattice", &Audio::lattice},
        // Off: judge full-value colors on the full-size cube first.
        {false, "Cube Division Beat Full Value", &drawCubeDivisionFullValue}, // Alternate.
        {true, "Funky Plank", &Audio::animateFunkyPlank},
        // Music Sheet with a beat lurch, anti-aliased as Rocking Sine Wave.
        {true, "Music Sheet Lurch Smooth Calm", &Audio::musicSheetLurchSmoothCalm},
        {true, "Bouncing Balls Audio", &drawBouncingBalls},
        {true, "Bouncing Balls Wave", &Audio::bouncingWave},
        // Tube men on physics, in Pinwheel Arms' colors at full value.
        {true, "Air Dancer", &Audio::airDancer},
        {true, "Fire Audio", &Audio::fireAudio},
        {true, "PS GEQ", &drawRandomParticleGeq},
        {true, "GEQ", &drawRandomGeq},
        {true, "Frequency Planes / Discs", &drawFrequencyPlanes},
        {true, "Frequency Cubes 8 Bands Corner", &drawFrequencyCubes},
        {true, "Audio Shapes", &drawRandomAudioShape},
        // Voice cards, off.
        {false, "Syllable Sparks", &Audio::syllableSparks},
        {false, "Voice Fountain", &Audio::voiceFountain},
        // Diagnostic: beat flash, bar/phrase floor (v7), intensity and presence
        // pillars, the voice column with syllable flashes and drop edges (v8).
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
    // preserves the newly selected routine. The returning old effect must not
    // cause another automatic advance at the same time as this manual step.
    advanceAudio();
    audioAdvanceRequested = true;
}

#if CUBINA_WEB_REMOTE
#include "AudioCardText.h"
#include "ShowMode.h"

bool TestDemo::audioCardText(int card, const char *&group, const char *&name, const char *&text) {
    if (card < 1 || card > kAudioCardCount) return false;
    group = kAudioCards[card - 1].group;
    name = kAudioCards[card - 1].name;
    text = kAudioCards[card - 1].text;
    return true;
}

int TestDemo::audioCard() {
    ensureAudioDeck();
    for (int i = 0; i < kAudioCardCount; ++i) {
        if (!strcmp(kAudioCards[i].routine, audioRoutines[audioDeck.current()].name)) return i + 1;
    }
    return 0;
}

void TestDemo::audioGoTo(int card) {
    if (card < 1 || card > kAudioCardCount) return;
    ensureAudioDeck();
    const auto previous = audioRoutines[audioDeck.current()].draw;
    for (size_t i = 0; i < AUDIO_ROUTINE_COUNT; ++i) {
        if (!strcmp(kAudioCards[card - 1].routine, audioRoutines[i].name) && audioDeck.select(uint8_t(i))) {
            releaseLooks(previous);
            audioAdvanceRequested = true;
        }
    }
}

void TestDemo::audioStep(int direction) {
    audioGoTo((audioCard() - 1 + direction + kAudioCardCount) % kAudioCardCount + 1);
}

void TestDemo::audioGoRandom() {
    static ShuffleDeal deal;
    audioGoTo(1 + deal.next(kAudioCardCount, kAudioCardCount, uint8_t(audioCard() - 1), [] { return esp_random(); }));
}
#endif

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
#if CUBINA_WEB_REMOTE
        WebRemote::cardStarted(audioStartedMs, audioPlayback().durationMs);
#endif
        audioAdvanceRequested = false;
        audioRunning = true;
        Serial.printf("Audio routine: %s\r\n", currentAudioRoutineName());
        routine.draw();

        const bool manuallyAdvanced = audioAdvanceRequested;
        audioRunning = false;
        audioAdvanceRequested = false;
        if (!manuallyAdvanced) {
#if CUBINA_WEB_REMOTE
            if (remoteShuffle()) {
                audioGoRandom();
                continue;
            }
#endif
            // Expiry or a normal return advances once. No autonomous timing
            // thread exists: everything happens between drawing routines.
            advanceAudio();
        }
    }
}
