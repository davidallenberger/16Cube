// StrongBeatTracker on synthetic 120 BPM hops:
//   1. The bass hits harder and the midrange changes on every second beat:
//      those beats are strong, and counting survives a half-tempo blip
//      (which flips the parity; the 16-pair memory takes about 12 s to
//      follow).
//   2. Backbeats (2026-12-04): equal kicks on every beat and a clap on every
//      second one. The clap beats are weak, also when the clap lands 25 ms
//      early, and also when a snare body (180-300 Hz) fools the bass rise.
//      Without the treble cues the last case comes out inverted.
//   3. Silence: unknown at once, then a full reset.
#include "StrongBeatTracker.h"
#include <cassert>
#include <cmath>
#include <cstdio>

namespace {
constexpr float Hop = 256.0f / 31250.0f;

// Equal kicks on every beat, a clap on odd beats.
struct Pattern {
    float clapEarly = 0.0f;  // Seconds the clap lands before the beat.
    bool snareBody = false;  // Clap beats also carry 180-300 Hz energy.
};

// Fills one hop of the backbeat pattern at song time t (seconds).
void backbeatHop(const Pattern &p, float t, float *bands) {
    for (unsigned b = 0; b < 16; ++b) bands[b] = 0.01f;
    const float beats = t * 2.0f; // 120 BPM
    const int whole = int(beats);
    const float since = (beats - whole) * 0.5f; // Seconds since the beat.
    const float kick = expf(-since / 0.06f);
    bands[0] += kick;
    bands[1] += 0.7f * kick;
    // Off-beat hats, the same on every beat.
    const float half = since - 0.25f;
    if (half >= 0.0f) {
        for (unsigned b = 13; b < 16; ++b) bands[b] += 0.05f * expf(-half / 0.04f);
    }
    // The clap on odd beats, possibly early: measured from its own onset.
    const int nextWhole = whole + 1;
    const float toNext = 0.5f - since;
    float clapAge = -1.0f;
    if (whole % 2 == 1) clapAge = since + p.clapEarly;
    if (nextWhole % 2 == 1 && toNext <= p.clapEarly) clapAge = p.clapEarly - toNext;
    if (clapAge >= 0.0f) {
        const float clap = expf(-clapAge / 0.05f);
        for (unsigned b = 9; b < 16; ++b) bands[b] += 0.2f * clap;
        if (p.snareBody) {
            bands[2] += 0.9f * clap;
            bands[3] += 0.6f * clap;
        }
    }
}

// Seconds-long run of the backbeat pattern; share of beats after
// `judgeAfter` that call the even beats strong.
float backbeatRight(const Pattern &p, const StrongBeatTracker::Settings &settings) {
    StrongBeatTracker tracker;
    tracker.settings = settings;
    unsigned right = 0, checked = 0;
    int lastWhole = -1;
    for (unsigned i = 0; i < unsigned(30.0f / Hop); ++i) {
        const float t = i * Hop;
        float bands[16];
        backbeatHop(p, t, bands);
        const float beats = t * 2.0f;
        const int whole = int(beats);
        const auto r = tracker.process(bands, beats - whole, 120.0f, true, Hop);
        if (t > 15.0f && whole != lastWhole) {
            assert(r.known);
            ++checked;
            right += (r.beatInPair == 0) == (whole % 2 == 0);
        }
        lastWhole = whole;
    }
    assert(checked > 25);
    return float(right) / float(checked);
}

void bassAndChords() {
    StrongBeatTracker tracker;
    unsigned strongRight = 0, strongChecked = 0;
    int lastWhole = -1;
    float firstRightAfterBlip = -1.0f;
    for (unsigned i = 0; i < unsigned(45.0f / Hop); ++i) {
        const float t = i * Hop;
        const float beats = t * 2.0f; // 120 BPM
        const int whole = int(beats);
        const float inBeat = beats - whole;
        const bool even = (whole % 2) == 0; // Even beats are the strong ones.
        float bands[16];
        for (unsigned b = 0; b < 16; ++b) bands[b] = 0.01f;
        const float kick = (even ? 1.0f : 0.3f) * expf(-inBeat * 8.0f);
        for (unsigned b = 0; b < 4; ++b) bands[b] += kick;
        // A chord that changes only at even beats: odd beats repeat it.
        const int chord = (whole / 2) % 3;
        for (unsigned b = 4; b < 16; ++b) bands[b] += 0.05f * (1.0f + float((b + chord) % 3));
        // A half-tempo blip from 10 s to 11 s must not freeze beat counting.
        const float bpm = (t > 10.0f && t < 11.0f) ? 60.0f : 120.0f;
        const auto r = tracker.process(bands, inBeat, bpm, true, Hop);
        if (whole != lastWhole && t > 11.0f && r.known) {
            const bool right = (r.beatInPair == 0) == even;
            if (right && firstRightAfterBlip < 0.0f) firstRightAfterBlip = t;
            if (!right) firstRightAfterBlip = -1.0f;
        }
        if (t > 30.0f && whole != lastWhole) {
            assert(r.known);
            ++strongChecked;
            strongRight += (r.beatInPair == 0) == even;
        }
        lastWhole = whole;
    }
    std::printf("Strong beats: bass and chords %u/%u right, steady again %.1f s after the blip\n", strongRight,
                strongChecked, firstRightAfterBlip - 11.0f);
    assert(strongChecked > 25 && strongRight == strongChecked);
    assert(firstRightAfterBlip > 0.0f && firstRightAfterBlip < 25.0f);

    // Silence: unknown at once, and a full reset after 2 s.
    float quiet[16] = {};
    StrongBeatTracker::Result r;
    for (unsigned i = 0; i < unsigned(3.0f / Hop); ++i) r = tracker.process(quiet, 0.0f, 0.0f, false, Hop);
    assert(!r.known);
}
} // namespace

int main() {
    bassAndChords();
    const StrongBeatTracker::Settings now;
    const StrongBeatTracker::Settings old = StrongBeatTracker::bassAndMidOnly();
    const Pattern clap;
    Pattern early = clap;
    early.clapEarly = 0.025f;
    Pattern snare = clap;
    snare.snareBody = true;
    const float clapRight = backbeatRight(clap, now);
    const float earlyRight = backbeatRight(early, now);
    const float snareRight = backbeatRight(snare, now);
    const float snareOld = backbeatRight(snare, old);
    std::printf("Strong beats: backbeat clap %.0f%%, early clap %.0f%%, snare body %.0f%% (bass and midrange "
                "only: %.0f%%)\n",
                clapRight * 100.0f, earlyRight * 100.0f, snareRight * 100.0f, snareOld * 100.0f);
    assert(clapRight == 1.0f && earlyRight == 1.0f && snareRight == 1.0f);
    assert(snareOld < 0.5f); // Why the treble cues exist.
    puts("Strong beats passed: bass and chords, half-tempo blip, backbeat clap (on time and early), "
         "snare body, silence unknown.");
}
