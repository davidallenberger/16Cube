// PhraseSteps (elastic 8-beat steps that lock to the phrase):
//   1. The length rule: lengths end on a phrase line, nearest the nominal
//      length, ties longer, within the card's range.
//   2. A card starting at every phrase position locks after one lead-in
//      step and stays locked.
//   3. A drop that moves beat 1 costs one longer or shorter step; nothing
//      skips (the beat in step only ever advances by one).
//   4. A narrow range (Crystal: 6-12 beats) locks in two steps.
//   5. Unknown phrase: nominal steps, then lock within one step once known.
//   6. A drop (v8 section count) restarts the cycle on the next phrase line.
#include "PhraseSteps.h"
#include <cassert>
#include <cstdio>

namespace {
struct Run {
    int lockedAfterSteps = -1; // First step that started on a phrase line (and all after it).
    int offLineSteps = 0;      // Steps after locking that did not start on a line.
    int stretched = 0;         // Steps whose length differs from nominal.
};

// beats: phrase position of each beat (255 unknown); the card starts on beat `startAt`.
Run play(const uint8_t *phrase, int beats, int startAt, const PhraseSteps::Limits &limits) {
    PhraseSteps steps;
    steps.start(phrase[startAt], limits);
    Run run;
    int lastBeat = steps.beat();
    for (int i = startAt + 1; i < beats; ++i) {
        const bool began = steps.update(true, phrase[i], limits);
        // Never skips: the beat in step goes up by one or restarts at 0.
        assert(began ? steps.beat() == 0 : steps.beat() == lastBeat + 1);
        lastBeat = steps.beat();
        if (!began) continue;
        if (steps.length() != limits.nominal) ++run.stretched;
        const bool onLine = phrase[i] == 0;
        if (onLine && run.lockedAfterSteps < 0) run.lockedAfterSteps = int(steps.step());
        else if (!onLine && run.lockedAfterSteps >= 0 && phrase[i] != 255) ++run.offLineSteps;
    }
    return run;
}
} // namespace

int main() {
    const PhraseSteps::Limits eight;
    // 1. The rule for 8-beat steps.
    const uint8_t expect[8] = {8, 7, 6, 5, 12, 11, 10, 9};
    for (uint8_t p = 0; p < 8; ++p) assert(PhraseSteps::lengthFor(p, eight) == expect[p]);
    assert(PhraseSteps::lengthFor(255, eight) == 8);
    PhraseSteps::Limits sixteen;
    sixteen.nominal = 16;
    sixteen.shortest = 12;
    sixteen.longest = 20;
    assert(PhraseSteps::lengthFor(0, sixteen) == 16);
    assert(PhraseSteps::lengthFor(3, sixteen) == 13);
    assert(PhraseSteps::lengthFor(4, sixteen) == 20);

    // 2. Steady music: start at every position.
    uint8_t steady[200];
    for (int i = 0; i < 200; ++i) steady[i] = uint8_t(i % 8);
    for (int start = 0; start < 8; ++start) {
        const Run run = play(steady, 200, start, eight);
        assert(run.lockedAfterSteps == 1 || (start == 0 && run.lockedAfterSteps == 1));
        assert(run.offLineSteps == 0);
        assert(run.stretched == 0); // Only the lead-in (step 0) may differ.
    }

    // 3. A drop moves beat 1 by 3 at beat 100 (on what was beat 5 of a phrase).
    uint8_t moved[200];
    for (int i = 0; i < 200; ++i) moved[i] = uint8_t(i < 100 ? i % 8 : (i - 100) % 8);
    {
        const Run run = play(moved, 200, 0, eight);
        assert(run.stretched == 1);    // The step that starts off the new line is 12 beats ...
        assert(run.offLineSteps == 1); // ... and the one after it starts on the new line.
    }

    // 4. Crystal's range: 6 growth beats + 0-6 rest.
    PhraseSteps::Limits crystal;
    crystal.shortest = 6;
    crystal.longest = 12;
    {
        PhraseSteps steps;
        steps.start(3, crystal); // 3 beats late: wants 5, gets 6.
        assert(steps.length() == 6);
        for (int i = 0; i < 5; ++i) steps.update(true, uint8_t((4 + i) % 8), crystal);
        assert(steps.update(true, 1, crystal)); // Next step starts 1 late: 7 beats, locked after it.
        assert(steps.length() == 7);
    }

    // 5. Unknown for 40 beats, then known: locked within one step.
    uint8_t lost[200];
    for (int i = 0; i < 200; ++i) lost[i] = i < 40 ? 255 : uint8_t((i + 3) % 8);
    {
        const Run run = play(lost, 200, 0, eight);
        assert(run.lockedAfterSteps >= 0 && run.lockedAfterSteps <= 6);
        assert(run.offLineSteps == 0);
    }
    // 6. A drop (section count +1) at beat 50: the cycle restarts on the next
    // phrase line (beat 56), never skipping a beat; other steps unchanged.
    {
        PhraseSteps steps;
        steps.start(0, eight, 3);
        int restartBeat = -1;
        int lastBeat = 0;
        for (int i = 1; i < 120; ++i) {
            const uint8_t sections = i >= 50 ? 4 : 3;
            const bool began = steps.update(true, uint8_t(i % 8), eight, sections);
            assert(began ? steps.beat() == 0 : steps.beat() == lastBeat + 1);
            lastBeat = steps.beat();
            if (began && steps.cycleStep() == 0) restartBeat = i;
            if (began) assert(i % 8 == 0); // Still on phrase lines.
        }
        assert(restartBeat == 56 && steps.restartCount() == 1);
        assert(steps.cycleStep() == (119 - 56) / 8);
    }
    std::puts("Phrase steps passed: length rule, lead-in locks every start, a moved beat 1 costs one step, "
              "narrow range locks in two, unknown phrase runs nominal, a drop restarts the cycle on the next line.");
}
