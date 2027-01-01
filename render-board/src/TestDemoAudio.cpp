#include "TestDemo.h"
#include "Audio.h"

namespace {
    // A choice a routine makes when it starts: "Sphere 25%|Helix 75%". Rolled
    // by those chances, kept while the routine stays selected (also over a
    // source or mode restart), forgotten when playback leaves it. The page
    // shows them all, and a tap there takes the place of the roll.
    struct Choice {
        const char *label, *options;
    };
    constexpr int CHOICES = 2;
    int8_t chosen[CHOICES] = {-1, -1};

    int optionCount(const Choice &choice) {
        int count = 1;
        for (const char *c = choice.options; *c; ++c) count += *c == '|';
        return count;
    }

    int chosenOption(const Choice &choice, int line = 0) {
        if (chosen[line] >= 0 && chosen[line] < optionCount(choice)) return chosen[line];
        const auto percent = [](const char *&c) { // Of the option at c; moves on to the next.
            int value = 0;
            for (; *c && *c != '|'; ++c) value = *c >= '0' && *c <= '9' ? value * 10 + (*c - '0') : value;
            if (*c) ++c;
            return value;
        };
        int total = 0, option = 0;
        for (const char *c = choice.options; *c;) total += percent(c);
        int roll = int(random(long(total)));
        for (const char *c = choice.options; *c; ++option) {
            roll -= percent(c);
            if (roll < 0) break;
        }
        return chosen[line] = int8_t(option);
    }

    struct AudioRoutine {
        bool enabled;
        const char *name;
        void (*draw)();
        // New colors, or another picture, at every start.
        bool varies;
        const Choice *choices; // Null: always the same.
    };
    constexpr bool VARIES = true, SAME = false;

    // Waverly: the approved shaders, each with Rainbow or Party; Hiphotic has
    // its own colors. Gradient Cycle runs the palette along each column.
    const Choice waverlyChoices[CHOICES] = {
        {"Paintbrush", "Gradient Cycle 17%|Linear Flow 17%|Noise Field 17%|Distance Field 17%|Distortion Waves 16%|Hiphotic 16%"},
        {"Colors", "Rainbow 50%|Party 50%"},
    };
    const ShaderMode waverlyShaders[] = {MODE_LINEAR_FLOW, MODE_LINEAR_FLOW, MODE_NOISE_FIELD,
                                         MODE_DISTANCE_FIELD, MODE_DISTORTION_WAVES, MODE_HIPHOTIC};

    void drawWaverly() {
        const int look = chosenOption(waverlyChoices[0]);
        const ShaderMode shader = waverlyShaders[look];
        const bool columnGradient = look == 0;
        const bool party = shader != MODE_HIPHOTIC && chosenOption(waverlyChoices[1], 1) == 1;
        CRGBPalette16 palette = RainbowColors_p;
        if (party) palette = PartyColors_p;
        char scheme[80];
        snprintf(scheme, sizeof(scheme), "%s | %s%s", PaletteUtils::shaderName(shader),
                 shader == MODE_HIPHOTIC ? "Native HSV" : party ? "Party" : "Rainbow",
                 columnGradient ? " (cycling column gradient)" : "");
        PaletteUtils::logColor("Waverly", scheme);
        // Use the normal managed duration, Next and Hold policy.
        Audio::waverly(shader, palette, columnGradient);
    }

    const Choice breatheChoices[CHOICES] = {{"Shape", "Sphere 25%|Checkerboard 25%|Diagonal 25%|Helix 25%"}};
    void drawBreathe() {
        void (*const shapes[])() = {&Audio::animateBpmSphere, &Audio::animateBpmCheckerboard,
                                    &Audio::animateBpmDiagonal, &Audio::animateBpmHelix};
        shapes[chosenOption(breatheChoices[0])]();
    }

    const Choice puddleChoices[CHOICES] = {{"Splashes", "Across 34%|Upright 33%|Cubes 33%"}};
    void drawPuddleBeat() { Audio::animatePuddleBeat(Audio::PuddleShape(chosenOption(puddleChoices[0]))); }

    const Choice cornerChoices[CHOICES] = {{"Wave", "Flat 34%|Round 33%|Square 33%"}};
    void drawCornerBurst() { Audio::cornerBurst(uint8_t(chosenOption(cornerChoices[0]))); }

    const Choice freqwaveChoices[CHOICES] = {{"Shape", "Box 50%|Ball 50%"}};
    void drawFreqwave() {
        using Shape = Audio::FreqwaveShape;
        Audio::freqwave(chosenOption(freqwaveChoices[0]) == 0 ? Shape::WireframeBox : Shape::Sphere);
    }

    // The order of tilePlanet's shaders.
    const Choice tileChoices[CHOICES] = {
        {"Paintbrush", "Uniform Cycle 25%|Spatial Gradient 25%|Linear Flow 25%|Hiphotic 25%"}};
    void drawTilePlanet() { Audio::tilePlanet(uint8_t(chosenOption(tileChoices[0]))); }

    void drawBouncingBalls() {
        // The paired 4x4 inward layout.
        Audio::bouncingBalls(Audio::BouncingBallsPattern::OrbitInward);
    }

    const Choice geqChoices[CHOICES] = {{"Bars", "Around the sides 67%|All over 33%"}};
    void drawGeq() {
        if (chosenOption(geqChoices[0]) == 0) Audio::animateSurroundGEQ();
        else Audio::animateInwardGEQ();
    }

    const Choice particleGeqChoices[CHOICES] = {
        {"Fountains", "Four small sets 34%|Sixteen patches 33%|Eight big patches 33%"}};
    void drawParticleGeq() {
        void (*const layouts[])() = {
            &Audio::animateParticleGeqClusters,
            &Audio::animateParticleGeqTiles,
            &Audio::animateParticleGeqPairedBands
        };
        layouts[chosenOption(particleGeqChoices[0])]();
    }

    const Choice planesChoices[CHOICES] = {{"Sheets", "Square 50%|Round 50%"}};
    void drawFrequencyPlanes() { Audio::frequencyPlanes(chosenOption(planesChoices[0]) == 1); }

    const Choice cubesChoices[CHOICES] = {{"Grow from", "The center 50%|The corners 50%"}};
    void drawFrequencyCubes() { Audio::frequencyCubes(chosenOption(cubesChoices[0]) == 1); }

    const Choice shapeChoices[CHOICES] = {{"Shape", "Drum 50%|Diamond 50%"}};
    void drawAudioShape() {
        if (chosenOption(shapeChoices[0]) == 1) Audio::animateOctahedron();
        else Audio::animateCylinder();
    }

    // Alternate, right after its routine.
    void drawCubeDivisionFullValue() { Audio::cubeDivision(true); }

    // Box Music's looks as separate cards.
    void drawBoxFlow() { Audio::boxMusic(0); }
    void drawBoxDistance() { Audio::boxMusic(1); }

    // The audio deck. Set enabled=false to leave a work-in-progress
    // routine out of unattended playback. Its Audio:: method can still exist
    // and be called directly. These entries never mix with the normal deck.
    // Descending playback starts at the last enabled card after a flash.
    // A trial card sits right after its routine, so descending playback shows
    // it immediately before the existing card. Similar cards are grouped to be
    // judged together; this is not a final play order.
    const AudioRoutine audioRoutines[] = {
        {false, "Julia Volume", &Audio::animateJulia}, // Off: not enough going on.
        {true, "Waverly", &drawWaverly, SAME, waverlyChoices},
        // Volume-obvious routines play just before Waverly.
        {true, "Drift Rose Volume", &Audio::animateDriftRose},
        {true, "Plasmoid Depth Mirror", &Audio::animatePlasmoidMirrored},
        // Soap's carried dye on a musical clock, full-value Rainbow.
        {true, "Music Box: Soap", &Audio::boxSoap},
        // Rock 8 beats, lurching travel 8, freeze 8 flipping to the opposite
        // colors each beat; any palette reads well.
        {true, "Music Box: Linear Flow", &drawBoxFlow, VARIES},
        // Balls rock 8 beats, travel 8, freeze 8 with 1/8 color steps; legible
        // palettes only (PaletteUtils::paletteBlockedFor).
        {true, "Music Box: Distance Field", &drawBoxDistance, VARIES},

        {false, "Puddles", &Audio::animatePuddles}, // Off: timer-driven, not tied to the music.
        // Off: Puddle Beat captures what Puddle Peak was after.
        {false, "Puddle Peak", &Audio::animatePuddlePeak},
        {true, "Puddle Beat", &drawPuddleBeat, SAME, puddleChoices}, // Bursts on every beat.
        {true, "Breathe", &drawBreathe, SAME, breatheChoices},
        {false, "Attack Monitor", &Audio::animateAttackMonitor},
        {true, "Corner Burst", &drawCornerBurst, SAME, cornerChoices},
        {true, "Freqwave", &drawFreqwave, SAME, freqwaveChoices},
        // Tumbling texture; rising tiles turn one held Rainbow color.
        {true, "Tile Planet", &drawTilePlanet, VARIES, tileChoices},
        {true, "Rotating Planes", &Audio::rotatingPlanes},
        // Lurches along its path on the beat, after Rotating Planes' scheme.
        {true, "Vector Arms Audio", &Audio::vectorArms},
        {true, "Crystal", &Audio::crystal, VARIES},
        {true, "Audio Rain", &Audio::audioRain, VARIES},
        {true, "Static Cartoons", &Audio::staticCartoons, VARIES},
        {true, "Cymatics", &Audio::cymatics, VARIES},
        {true, "Cube Division Beat", &Audio::cubeDivision, VARIES},
        // Cube Division's pulse on the tetrahedron gap-fill idea.
        {true, "Tetra Division Beat", &Audio::tetraDivision, VARIES},
        // A calm moving rod lattice below ~100 BPM; above, 4 beats of lattice
        // flips and 4 of a guest card each phrase.
        {true, "Lattice", &Audio::lattice, VARIES},
        // Off: judge full-value colors on the full-size cube first.
        {false, "Cube Division Beat Full Value", &drawCubeDivisionFullValue}, // Alternate.
        {true, "Funky Plank", &Audio::animateFunkyPlank},
        // Music Sheet with a beat lurch, anti-aliased as Rocking Sine Wave.
        {true, "Music Sheet Lurch Smooth Calm", &Audio::musicSheetLurchSmoothCalm, VARIES},
        {true, "Bouncing Balls Audio", &drawBouncingBalls},
        {true, "Bouncing Balls Wave", &Audio::bouncingWave, VARIES},
        // Tube men on physics, in Pinwheel Arms' colors at full value.
        {true, "Air Dancer", &Audio::airDancer},
        {true, "Fire Audio", &Audio::fireAudio},
        {true, "PS GEQ", &drawParticleGeq, SAME, particleGeqChoices},
        {true, "GEQ", &drawGeq, SAME, geqChoices},
        {true, "Frequency Planes / Discs", &drawFrequencyPlanes, SAME, planesChoices},
        {true, "Frequency Cubes 8 Bands Corner", &drawFrequencyCubes, SAME, cubesChoices},
        {true, "Audio Shapes", &drawAudioShape, VARIES, shapeChoices},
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

    // Another routine: it makes its own choices.
    void releaseChoices(uint8_t previous) {
        if (audioDeck.current() != previous) chosen[0] = chosen[1] = -1;
    }

    // Hiphotic is Waverly's one shader without a palette.
    bool choiceApplies(const AudioRoutine &routine, int line) {
        return routine.choices && routine.choices[line].label &&
               !(routine.choices == waverlyChoices && line == 1 && waverlyShaders[chosenOption(waverlyChoices[0])] == MODE_HIPHOTIC);
    }

    void advanceAudio() {
        ensureAudioDeck();
        if (audioDeck.empty()) return;
        const uint8_t previous = audioDeck.current();
        audioDeck.advance(appliedOrder == TestDemo::PlaybackOrder::Shuffled, pickAudioIndex);
        releaseChoices(previous);
    }

    void retreatAudio() {
        ensureAudioDeck();
        if (audioDeck.empty()) return;
        const uint8_t previous = audioDeck.current();
        audioDeck.retreat();
        releaseChoices(previous);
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
    // With what it chose: "Waverly: Linear Flow, Party".
    const AudioRoutine &routine = audioRoutines[audioDeck.current()];
    if (!routine.choices) return routine.name;
    static char text[96];
    int n = snprintf(text, sizeof(text), "%s", routine.name);
    for (int line = 0; line < CHOICES; ++line) {
        if (!choiceApplies(routine, line)) continue;
        const char *option = routine.choices[line].options;
        for (int skip = chosenOption(routine.choices[line], line); skip; ++option) skip -= *option == '|';
        const int length = int(strcspn(option, "0123456789")) - 1; // Up to " 25%".
        n += snprintf(text + n, sizeof(text) - n, "%s%.*s", line ? ", " : ": ", length, option);
    }
    return text;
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
    const uint8_t previous = audioDeck.current();
    for (size_t i = 0; i < AUDIO_ROUTINE_COUNT; ++i) {
        if (!strcmp(kAudioCards[card - 1].routine, audioRoutines[i].name) && audioDeck.select(uint8_t(i))) {
            releaseChoices(previous);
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

void TestDemo::audioRemix() {
    ensureAudioDeck();
    const AudioRoutine &routine = audioRoutines[audioDeck.current()];
    if (!routine.varies && !routine.choices) return;
    if (routine.choices) {
        chosen[0] = int8_t((chosenOption(routine.choices[0]) + 1) % optionCount(routine.choices[0]));
        chosen[1] = -1;
    }
    audioAdvanceRequested = true; // It ends at its next loop and starts again.
}

void TestDemo::audioPick(uint8_t line, uint8_t option) {
    ensureAudioDeck();
    const AudioRoutine &routine = audioRoutines[audioDeck.current()];
    if (line >= CHOICES || !choiceApplies(routine, line) || option >= optionCount(routine.choices[line])) return;
    chosen[line] = int8_t(option);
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
#if CUBINA_WEB_REMOTE
        audioPlayback().durationMs = uint32_t(showSettings().musicSeconds) * 1000;
        {
            const int card = audioCard();
            const char *group, *title = routine.name, *text;
            audioCardText(card, group, title, text);
            WebRemote::publishMusicCard(title, routine.varies || routine.choices);
            for (int line = 0; line < CHOICES; ++line)
                if (choiceApplies(routine, line))
                    WebRemote::publishVariant(uint8_t(line), routine.choices[line].label, routine.choices[line].options,
                                              chosenOption(routine.choices[line], line));
        }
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
            // The owner's page: at random, or down the Music app's list.
            if (showSettings().musicInOrder) audioStep(1);
            else audioGoRandom();
            continue;
#endif
            // Expiry or a normal return advances once. No autonomous timing
            // thread exists: everything happens between drawing routines.
            advanceAudio();
        }
    }
}
