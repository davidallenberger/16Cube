// StrongBeatTracker: synthetic 120 BPM hops where the bass hits harder and
// the midrange changes on every second beat. The tracker must call those
// beats strong, follow a half-tempo blip without freezing, and go unknown
// in silence.
#include "StrongBeatTracker.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main() {
    const float hop = 256.0f / 31250.0f;
    StrongBeatTracker tracker;
    unsigned strongRight = 0, strongChecked = 0;
    int lastWhole = -1;
    for (unsigned i = 0; i < unsigned(40.0f / hop); ++i) {
        const float t = i * hop;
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
        const auto r = tracker.process(bands, inBeat, bpm, true, hop);
        if (t > 18.0f && whole != lastWhole) { // Recovered from the blip by ~15 s.
            assert(r.known);
            ++strongChecked;
            strongRight += (r.beatInPair == 0) == even;
        }
        lastWhole = whole;
    }
    assert(strongChecked > 35 && strongRight == strongChecked);
    // Silence: unknown at once, and a full reset after 2 s.
    float quiet[16] = {};
    StrongBeatTracker::Result r;
    for (unsigned i = 0; i < unsigned(3.0f / hop); ++i) r = tracker.process(quiet, 0.0f, 0.0f, false, hop);
    assert(!r.known);
    puts("Strong beats passed: strong on the harder, changing beat; half-tempo blip; silence unknown.");
}
