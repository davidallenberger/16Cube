#include "TestDemoAudio.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>

SerialStub Serial;
SerialStub Serial2;
static uint32_t clockMs = 0;
static uint32_t randomState = 1;
static std::vector<unsigned> launches;
static std::vector<uint32_t> durations;
static unsigned animationRequests = 0;
static unsigned normalStops = 0;
static unsigned launchLimit = 0;
static bool manualFirst = false;
static bool toggleHold = false;
static bool buttonAtDeadline = false;

struct StopTest {
};

unsigned long millis() {
    return clockMs;
}

long random(long upper) {
    assert(upper > 0);
    randomState = randomState * 1664525u + 1013904223u;
    return long((randomState >> 8) % uint32_t(upper));
}

void clearAll() {
}

void showCube() {
    assert(false && "The approved deck should not be empty in this fixture");
}

void TestDemo::Detail::advanceAnimation() {
    ++animationRequests;
}

void TestDemo::Detail::stopAnimation() {
    ++normalStops;
}

static void draw(unsigned id) {
    if (launches.size() >= launchLimit) {
        throw StopTest();
    }
    launches.push_back(id);
    const uint32_t start = clockMs;
    bool pressed = false;
    while (TestDemo::audioRoutineRunning()) {
        clockMs += 10;
        if (toggleHold && launches.size() == 1) {
            TestDemo::playbackHeld() = uint32_t(clockMs - start) < 120;
        }
        if (!pressed && launches.size() == 1 &&
            ((manualFirst && uint32_t(clockMs - start) >= 20) ||
             (buttonAtDeadline && uint32_t(clockMs - start) >= TestDemo::audioPlayback().durationMs))) {
            TestDemo::requestNext(TestDemo::Deck::Audio);
            pressed = true;
        }
        assert(uint32_t(clockMs - start) < 1000 && "Player failed to end effect");
    }
    durations.push_back(uint32_t(clockMs - start));
}

void Audio::animatePuddles() {
    draw(2);
}



void Audio::animatePuddlePeak() {
    draw(3);
}



void Audio::animateBpmSphere() {
    draw(4);
}

void Audio::animateBpmCheckerboard() {
    draw(4);
}

void Audio::animateBpmDiagonal() {
    draw(4);
}

void Audio::animateBpmHelix() {
    draw(4);
}

void Audio::animateAttackMonitor() {
    draw(5);
}

void Audio::animateAudioDataMonitor() {
    draw(17);
}

void Audio::boxMusic(uint8_t) {
    draw(18);
}

void Audio::cymatics() { draw(41); }
void Audio::tetraDivision() { draw(57); }
void Audio::vectorArms() { draw(42); }
void Audio::fireAudio() { draw(51); }
void Audio::animatePuddleBeat() { draw(52); }
void Audio::cubeDivision(bool) { draw(53); }
void Audio::frequencyCubes(bool) { draw(15); }
void Audio::rotatingPlanes() { draw(46); }
void Audio::tilePlanet() { draw(45); }
void Audio::crystal() { draw(22); }
void Audio::cubeDivision() { draw(33); }
void Audio::bouncingWave() { draw(36); }
void Audio::airDancer() { draw(65); }
void Audio::boxSoap() { draw(63); }
void Audio::shaderComparison(uint8_t) { draw(64); }
void Audio::staticCartoons() { draw(34); }
void Audio::audioRain() { draw(35); }
void Audio::wavyBase() { draw(29); }
void Audio::keepAudioState() {}

static void reset(TestDemo::PlaybackOrder order = TestDemo::PlaybackOrder::Sequential) {
    TestDemo::stopPlayback();
    audioDeckBuilt = false;
    breathePatternSelected = false;
    waverlyLook = 0;
    waverlyLookSelected = false;
    TestDemo::audioPlayback().order = order;
    TestDemo::audioPlayback().durationMs = 50;
    launches.clear();
    durations.clear();
    clockMs = 0;
    TestDemo::playbackHeld() = false;
    toggleHold = false;
    manualFirst = false;
    buttonAtDeadline = false;
}

static bool selectedOctahedron = false;

static void play(unsigned count) {
    launchLimit = count;
    try {
        TestDemo::runAudio();
        assert(false && "Player returned unexpectedly");
    } catch (const StopTest &) {
    }
}

int main() {
    using namespace TestDemo;
    assert(audioPlayback().order == PlaybackOrder::Descending);
    reset(PlaybackOrder::Descending);
    const char *descendingNames[] = {
        "Shader Soap Rainbow", "Shader Distortion Waves Rainbow", "Shader Fluid Rainbow", "Air Dancer", "Box Music Flow", "Box Music Distance", "Box Music Hiphotic Breathe", "Box Music Hiphotic", "Box Music Tartan", "Box Music Soap", "Box Music Fluid", "Audio Shapes", "Frequency Cubes 8 Bands Corner",
    };
    for (const char *name : descendingNames) {
        assert(std::strcmp(currentAudioRoutineName(), name) == 0);
        requestNext(Deck::Audio);
    }
    const char *frequencyLook = currentAudioRoutineName();
    assert(std::strcmp(frequencyLook, "Frequency Planes") == 0 ||
           std::strcmp(frequencyLook, "Frequency Discs") == 0);
    reset(PlaybackOrder::Descending);
    play(37);
    assert(launches == std::vector<unsigned>({64, 64, 64, 65, 18, 18, 18, 18, 18, 63, 18, 16, 15, 12, 11, 14, 51, 36, 9, 29, 10, 57, 33, 41, 34, 35, 22, 42, 46, 45, 13, 6, 4, 52, 8, 7, 1}));
    bool seenShapes[2] = {};
    for (unsigned trial = 0; trial < 32; ++trial) {
        reset(PlaybackOrder::Descending);
        audioShapeLook = -1; // A visit remembers its shape; choose again.
        play(18); // The lead cards play first.
        seenShapes[selectedOctahedron] = true;
    }
    assert(seenShapes[0] && seenShapes[1]);
    reset(); // Julia Volume is off (2026-12-03): playback starts at Waverly.
    assert(std::strncmp(currentAudioRoutineName(), "Waverly ", 8) == 0);
    const unsigned rememberedLook = waverlyLook;
    stopPlayback();
    currentAudioRoutineName();
    assert(waverlyLook == rememberedLook);
    bool seen[WAVERLY_LOOK_COUNT] = {};
    for (unsigned trial = 0; trial < 1000; ++trial) {
        waverlyLookSelected = false;
        ensureWaverlyLook();
        assert(waverlyLook < WAVERLY_LOOK_COUNT);
        seen[waverlyLook] = true;
    }
    for (bool visited : seen) {
        assert(visited);
    }
    // All patterns are available, selection stays fixed through restarts,
    // and leaving the card releases it for the next visit.
    reset();
    for (unsigned i = 0; i < 4; ++i) {
        requestNext(Deck::Audio);
    }
    assert(std::strncmp(currentAudioRoutineName(), "Breathe ", 8) == 0);
    bool patternsSeen[BREATHE_PATTERN_COUNT] = {};
    for (unsigned trial = 0; trial < 200; ++trial) {
        breathePatternSelected = false;
        currentAudioRoutineName();
        patternsSeen[breathePattern] = true;
        const auto chosen = breathePattern;
        stopPlayback();
        currentAudioRoutineName();
        assert(breathePattern == chosen && breathePatternSelected);
    }
    for (bool seen : patternsSeen) {
        assert(seen);
    }
    // Leaving Breathe either way releases its pattern; Corner Burst follows.
    requestPrevious();
    assert(!breathePatternSelected);
    requestNext(Deck::Audio);
    currentAudioRoutineName();
    assert(breathePatternSelected);
    requestNext(Deck::Audio);
    assert(std::strcmp(currentAudioRoutineName(), "Corner Burst") == 0 && !breathePatternSelected);
    requestNext(Deck::Audio);
    assert(std::strcmp(currentAudioRoutineName(), "Freqwave") == 0);
    // A routine with a remembered look releases it on leaving.
    const auto walkTo = [](const char *name) {
        for (unsigned i = 0; i < AUDIO_ROUTINE_COUNT; ++i) {
            if (std::strncmp(currentAudioRoutineName(), name, std::strlen(name)) == 0) return;
            requestNext(Deck::Audio);
        }
        assert(false && "card not found");
    };
    walkTo("Frequency ");
    const int look = frequencyPlaneLook;
    assert(look >= 0);
    requestNext(Deck::Audio);
    assert(frequencyPlaneLook < 0);
    reset();
    std::vector<unsigned> enabled;
    for (unsigned i = 0; i < AUDIO_ROUTINE_COUNT; ++i) {
        if (audioRoutines[i].enabled) {
            enabled.push_back(i);
        }
    }
    const unsigned count = enabled.size();
    play(count + 2);
    // Draw ID per table entry (a trial card would reuse its base routine's).
    const unsigned drawIds[] = {0, 1, 7, 8, 2, 3, 52, 4, 5, 6, 13, 45, 46, 42, 22, 35, 34, 41, 33, 57, 53, 10, 29, 9, 36, 51, 14, 11, 12, 15, 16, 18, 63, 18, 18, 18, 18, 18, 65, 64, 64, 64, 17};
    static_assert(sizeof(drawIds) / sizeof(drawIds[0]) == AUDIO_ROUTINE_COUNT, "draw ID per card");
    const auto drawIdFor = [&](unsigned index) { return drawIds[index]; };
    for (unsigned i = 0; i < launches.size(); ++i) {
        assert(launches[i] == drawIdFor(enabled[i % count]));
        assert(durations[i] == 50);
    }

    // A press is one step, not a step plus another timed advance on return.
    reset();
    manualFirst = true;
    play(3);
    assert(launches == std::vector<unsigned>({1, 7, 8})); // Julia Volume (0) is off.
    assert(durations[0] == 20 && durations[1] == 50);
    reset();
    buttonAtDeadline = true;
    play(3);
    assert(launches == std::vector<unsigned>({1, 7, 8})); // Julia Volume (0) is off.

    // Hold mode has no deadline; the same button still ends the routine.
    reset();
    audioPlayback().durationMs = 0;
    manualFirst = true;
    play(1);
    assert(durations[0] == 20);
    assert(launches[0] == 1);

    // Boolean Hold outlives a deadline while motion continues. Release lets
    // the expired routine finish; manual Next still overrides Hold.
    reset();
    toggleHold = true;
    play(2);
    assert(durations[0] == 120 && durations[1] == 50);
    reset();
    playbackHeld() = true;
    manualFirst = true;
    play(1);
    assert(durations[0] == 20);
    assert(routineTimeRemaining(500, 50));
    playbackHeld() = false;
    assert(!routineTimeRemaining(500, 50));
    assert(routineTimeRemaining(20, 50));

    // A source/mode escape clears timers without rewinding the selection.
    // A just-applied manual step is retained even if a switch follows it.
    reset(); // Starts at Waverly (Julia Volume is off).
    requestNext(Deck::Audio);
    stopPlayback();
    assert(std::strcmp(currentAudioRoutineName(), "Drift Rose Volume") == 0);
    assert(audioRoutineRunning()); // A direct experimental call is untimed.
    play(1);
    assert(launches[0] == 7);
    assert(std::strcmp(currentAudioRoutineName(), "Plasmoid Depth Mirror") == 0 && !waverlyLookSelected);

    reset(PlaybackOrder::Shuffled);
    play(count * 3);
    for (unsigned cycle = 0; cycle < 3; ++cycle) {
        std::vector<unsigned> bag(launches.begin() + cycle * count, launches.begin() + (cycle + 1) * count);
        std::sort(bag.begin(), bag.end());
        std::vector<unsigned> expectedIds;
        for (unsigned index : enabled) expectedIds.push_back(drawIdFor(index));
        std::sort(expectedIds.begin(), expectedIds.end());
        assert(bag == expectedIds);
        // Trial cards share draw IDs with their base routine, so only a
        // unique ID proves the same card did not repeat across cycles.
        const unsigned boundary = cycle > 0 ? launches[cycle * count] : 0;
        if (cycle > 0 && std::count(expectedIds.begin(), expectedIds.end(), boundary) == 1) {
            assert(launches[cycle * count - 1] != boundary);
        }
    }

    // Previous (Game button) steps back one card, wrapping at the start.
    reset();
    requestNext(Deck::Audio);
    assert(std::strcmp(currentAudioRoutineName(), "Drift Rose Volume") == 0);
    requestPrevious();
    assert(std::strncmp(currentAudioRoutineName(), "Waverly ", 8) == 0);
    requestPrevious(); // Disabled Julia Volume is skipped; wraps to the top.
    for (int i = 0; i < 11; ++i) requestPrevious();
    assert(std::strcmp(currentAudioRoutineName(), "Audio Shapes") == 0);
    // Audio Shapes releases its shape on leaving, so the next visit chooses again.
    useOctahedron();
    requestNext(Deck::Audio);
    assert(audioShapeLook < 0);

    // Changing order preserves the selected entry rather than jumping to 0.
    reset();
    requestNext(Deck::Audio);
    audioPlayback().order = PlaybackOrder::Shuffled;
    assert(std::strcmp(currentAudioRoutineName(), "Drift Rose Volume") == 0);
    audioPlayback().order = PlaybackOrder::Sequential;
    assert(std::strcmp(currentAudioRoutineName(), "Drift Rose Volume") == 0);

    // Selector tests use approved IDs 0 and 2 only: disabled/unlisted ID 1
    // cannot leak in. Empty/single-entry/capacity limits stay well defined.
    Detail::IndexDeck<2> approved;
    assert(approved.empty());
    assert(approved.add(0));
    assert(approved.add(2));
    assert(!approved.add(1));
    auto pick = [](uint16_t limit) -> uint16_t { return limit - 1; };
    approved.start(false, pick);
    assert(approved.current() == 0);
    approved.advance(false, pick);
    assert(approved.current() == 2);
    approved.advance(false, pick);
    assert(approved.current() == 0);
    approved.clear();
    approved.advance(true, pick);
    assert(approved.empty());
    approved.add(7);
    approved.start(true, pick);
    approved.advance(true, pick);
    assert(approved.current() == 7);

    // The shared shuffle preserves multiplicities in a weighted normal deck.
    uint8_t weighted[] = {0, 0, 0, 1, 2, 2};
    Detail::shuffleDeck(weighted, 6, [](uint16_t) -> uint16_t { return 0; });
    std::sort(weighted, weighted + 6);
    const uint8_t expected[] = {0, 0, 0, 1, 2, 2};
    assert(std::equal(weighted, weighted + 6, expected));

    // Manual audio selection never requests an animation-deck advance.
    animationRequests = 0;
    requestNext(Deck::Audio);
    assert(animationRequests == 0);
    requestNext(Deck::Animation);
    assert(animationRequests == 1);

    reset();
    clockMs = 0xFFFFFFF0u;
    play(2);
    assert(durations[0] == 50 && durations[1] == 50);
    puts("TestDemo audio deck passed: ordered/shuffled cycles, approved IDs, timers/hold, immediate single-step, deadline collision, source preservation, deck separation, clock wrap.");
}


void Audio::waverly(ShaderMode, CRGBPalette16, bool, uint32_t) {
    draw(1);
}

void Audio::animateInwardGEQ() { draw(11); }
void Audio::animateSurroundGEQ() { draw(11); }

void Audio::animateJulia() { draw(0); }

void Audio::animateCornerBurst() { draw(6); }
void Audio::animateCornerBurstSphere() { draw(6); }
void Audio::animateCornerBurstBox() { draw(6); }
void Audio::animateDriftRose() { draw(7); }
void Audio::animateCylinder() { selectedOctahedron = false; draw(16); }
void Audio::animateOctahedron() { selectedOctahedron = true; draw(16); }
void Audio::animatePlasmoidMirrored() { draw(8); }
void Audio::animateParticleGeqClusters() { draw(14); }
void Audio::animateParticleGeqTiles() { draw(14); }
void Audio::animateParticleGeqPairedBands() { draw(14); }
void Audio::animateFunkyPlank() { draw(10); }
void Audio::freqwave(FreqwaveShape) { draw(13); }
void Audio::frequencyPlanes(bool) { draw(12); }
Audio::Controls &Audio::controls() { static Controls values; return values; }
void Audio::cornerBurst(uint8_t) { draw(6); }
void Audio::bpm(BpmSpatialMode, float) { draw(4); }
void Audio::frequencyCubes() { draw(15); }
void Audio::bouncingBalls(BouncingBallsPattern) { draw(9); }
