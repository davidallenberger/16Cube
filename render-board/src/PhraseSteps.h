#pragma once

#include <stdint.h>

// Elastic steps (owner, 2026-12-04): a card's multi-beat steps run on the
// card's own beat count, from step 1 the moment the card starts, and lock to
// the music's 8-beat phrase by making single steps a little longer or
// shorter, never by jumping.
//
// At every step start the helper reads where that beat sits in the phrase
// (AudioFrame::beatInPhrase(), 0..7 or 255 unknown) and picks the step's
// length so that it ENDS on a phrase line (beat 1 of a phrase): the length
// closest to the step's nominal one that does, ties going to the longer
// (an extra rest beat looks gentler than a cut). For 8-beat steps:
//   phrase position at the step start   0   1   2   3   4   5   6   7
//   step length                         8   7   6   5  12  11  10   9
// The length is kept within the card's range for that step (where its spare
// rest/repeat beats are); whatever is left is fixed at the next step start.
// So the first step after the card starts is a lead-in, a drop that moves
// beat 1 costs one longer or shorter step, and a lost beat (unknown phrase)
// just runs nominal steps until the phrase is back. Nothing ever skips.
//
// Drops (v8 sectionCount): when the command board places a section change
// (a drop that sets beat 1), the cycle restarts: at the next phrase line the
// current step ends (early if need be) and cycleStep() starts again from 0,
// so a card's big first stage lands with the new section. A restart that
// finds no phrase line within 16 beats is dropped.
//
// Use: call start() when the card starts, then update() once per frame with
// that frame's beat tick (a new beat began), beatInPhrase() and
// sectionCount. Before a step starts, the card names its range through the
// `limits` argument (the range for step number nextStep()).
class PhraseSteps {
  public:
    struct Limits {
        uint8_t nominal = 8;
        uint8_t shortest = 4;
        uint8_t longest = 12;
    };

    // Begin step 0 on the beat now playing (mid-beat is fine: the card
    // starts at once).
    void start(uint8_t beatInPhrase, const Limits &limits, uint8_t sectionCount = 0) {
        stepCount = 0;
        cycleOrigin = 0;
        beatInStep = 0;
        lastSections = sectionCount;
        restartPending = false;
        restarts = 0;
        begin(beatInPhrase, limits);
    }

    // Returns true on the frame a new step begins.
    bool update(bool tick, uint8_t beatInPhrase, const Limits &limits, uint8_t sectionCount = 0) {
        if (sectionCount != lastSections) {
            lastSections = sectionCount;
            restartPending = true;
            restartWait = 0;
        }
        if (!tick) return false;
        ++beatInStep;
        if (restartPending && beatInPhrase == 0) {
            // A drop: end this step here and start the cycle again.
            restartPending = false;
            ++restarts;
            ++stepCount;
            cycleOrigin = stepCount;
            beatInStep = 0;
            begin(beatInPhrase, limits);
            return true;
        }
        if (restartPending && ++restartWait > 16) restartPending = false;
        if (beatInStep < stepLength) return false;
        ++stepCount;
        beatInStep = 0;
        begin(beatInPhrase, limits);
        return true;
    }

    uint32_t step() const { return stepCount; }        // Steps since the card started.
    uint32_t cycleStep() const { return stepCount - cycleOrigin; } // Steps since the start or the last drop.
    uint32_t restartCount() const { return restarts; }  // Drops that restarted the cycle (debug).
    uint32_t nextStep() const { return stepCount + 1; } // The step `limits` describe.
    uint8_t beat() const { return beatInStep; }         // 0 .. length()-1.
    uint8_t length() const { return stepLength; }
    int8_t stretch() const { return int8_t(int(stepLength) - int(nominal)); } // Debug: + longer, - shorter.
    bool lastBeat() const { return beatInStep + 1 >= stepLength; }
    float progress(float fraction) const { return (float(beatInStep) + fraction) / float(stepLength); }

    // The length rule alone (tests and debug lines).
    static uint8_t lengthFor(uint8_t beatInPhrase, const Limits &limits) {
        uint8_t length = limits.nominal;
        if (beatInPhrase < 8) {
            // Lengths that end on a phrase line: L = -p (mod 8). The two
            // nearest the nominal one; ties to the longer.
            const int p = beatInPhrase;
            const int up = int(limits.nominal) + ((8 - (int(limits.nominal) + p) % 8) % 8);
            const int down = up - 8;
            const bool longer = down < 1 || (up - int(limits.nominal)) <= (int(limits.nominal) - down);
            length = uint8_t(longer ? up : down);
        }
        if (length < limits.shortest) length = limits.shortest;
        if (length > limits.longest) length = limits.longest;
        return length ? length : 1;
    }

  private:
    void begin(uint8_t beatInPhrase, const Limits &limits) {
        nominal = limits.nominal;
        stepLength = lengthFor(beatInPhrase, limits);
    }

    uint32_t stepCount = 0;
    uint32_t cycleOrigin = 0;
    uint32_t restarts = 0;
    uint8_t lastSections = 0;
    bool restartPending = false;
    uint8_t restartWait = 0;
    uint8_t beatInStep = 0;
    uint8_t stepLength = 8;
    uint8_t nominal = 8;
};
