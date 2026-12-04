// PhraseTracker on synthetic 120 BPM beats (counted as StrongBeatTracker
// would: one index per beat, strong on even indices):
//   1. Before any section change the phrase follows the strong beats.
//   2. Bass returning after a breakdown on an odd beat (a drop the strong/weak
//      beats put on beat 2) sets beat 1 there, from the next bar line it
//      implies, and holds it through steady music.
//   3. A second drop two beats off re-aligns again; with section changes
//      off, the phrase keeps following the strong beats.
//   4. When beats stop being counted the phrase is unknown, then it starts
//      again from the strong beats.
//   5. By default (2026-12-04) strong beats that disagree with a drop's beat 1
//      for 16 beats in a row win it back; 1-3 above run with that off.
//   6. Pickup: a quiet bass note on the beat before the full drop is the
//      biggest rise, but beat 1 is the louder beat after it (off: the
//      pickup beat).
//   7. Bar cue: the spectrum changing every bar on the second strong beat
//      moves beat 1 there (two beats) once 16 bars are heard; a change on a
//      weak beat moves nothing; evidence starts over when counting stops.
#include "PhraseTracker.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace {
constexpr float Hop = 256.0f / 31250.0f;

struct Song {
    // Beat indices where the bass and kicks come back after a breakdown, and
    // where each breakdown starts (no low end until the next drop).
    int drops[2] = {41, 83};
    int breaks[2] = {-1, 75};
    bool pickup = false; // A quiet bass note from the beat before drop 1 on.
};

struct Trace {
    int firstAnchoredBeat = -1;     // First beat reported as anchored.
    int anchoredPosition = -1;      // Its beat in phrase.
    int changes = 0;                // Alignment changes after the first anchor.
    int strongAgainAt = -1;         // First beat after an anchor back on the strong beats.
    bool rightAfter[2] = {true, true}; // Position == (index - drop) mod 8, judged later.
    unsigned judged[2] = {0, 0};
};

bool bassOn(const Song &song, int beat) {
    if (song.drops[1] >= 0 && beat >= song.drops[1]) return true;
    if (song.breaks[1] >= 0 && beat >= song.breaks[1]) return false;
    return beat >= song.drops[0];
}

Trace play(PhraseTracker &tracker, const Song &song, float seconds, float stopAt = -1.0f, float stopFor = 0.0f) {
    Trace trace;
    int lastBeat = -1;
    int lastOffset = -1;
    uint32_t index = 0;
    bool counting = false;
    for (unsigned i = 0; i < unsigned(seconds / Hop); ++i) {
        const float t = i * Hop;
        const int beat = int(t * 2.0f);
        const float since = (t * 2.0f - float(beat)) * 0.5f;
        const bool stopped = stopAt >= 0.0f && t >= stopAt && t < stopAt + stopFor;
        float bands[16];
        for (float &b : bands) b = 0.01f;
        if (bassOn(song, beat)) {
            const float kick = expf(-since / 0.06f);
            bands[0] += kick;
            bands[1] += 0.7f * kick;
            bands[2] += 0.2f;
        }
        if (song.pickup && beat >= song.drops[0] - 1) bands[0] += 0.15f;
        bool started = false;
        if (stopped) {
            counting = false;
        } else if (beat != lastBeat) {
            if (counting) ++index;
            counting = true;
            started = true;
        }
        lastBeat = beat;
        // Index parity follows the song's beats: even song beats are strong.
        if (started && (index % 2) != uint32_t(beat % 2)) ++index;
        const PhraseTracker::Result r = tracker.process(bands, Hop, counting, index, started, counting,
                                                        uint8_t(index % 2), 120.0f);
        if (!counting) {
            assert(!r.known);
            continue;
        }
        if (!started) continue;
        assert(r.known);
        assert(r.beatInPhrase % 2 == uint8_t(index % 2) || r.anchored);
        const int offset = int((index + 8 - r.beatInPhrase) % 8);
        if (r.anchored && trace.firstAnchoredBeat < 0) {
            trace.firstAnchoredBeat = beat;
            trace.anchoredPosition = r.beatInPhrase;
        } else if (r.anchored && offset != lastOffset) {
            ++trace.changes;
            // A new alignment starts on a bar line.
            assert(r.beatInPhrase % 4 == 0);
        }
        lastOffset = offset;
        if (trace.firstAnchoredBeat >= 0 && !r.anchored && trace.strongAgainAt < 0) trace.strongAgainAt = beat;
        for (int d = 0; d < 2; ++d) {
            const bool window = d == 0 ? (beat >= song.drops[0] + 8 && (song.breaks[1] < 0 || beat < song.breaks[1]))
                                       : (song.drops[1] >= 0 && beat >= song.drops[1] + 8);
            if (window && (stopAt < 0.0f || t < stopAt)) {
                ++trace.judged[d];
                trace.rightAfter[d] = trace.rightAfter[d] && r.anchored &&
                                      r.beatInPhrase == uint8_t((beat - song.drops[d] + 64) % 8);
            }
        }
    }
    return trace;
}
} // namespace

int main() {
    {
        // Drops only: strong/weak never overrides a drop (before 2026-12-04).
        PhraseTracker tracker;
        tracker.settings.overrideBeats = 0;
        Song song;
        const Trace trace = play(tracker, song, 60.0f);
        std::printf("Phrase: drop on beat %d anchored from beat %d (position %d), right after drop 1: %d (%u beats), "
                    "drop 2: %d (%u beats), %d re-alignment(s)\n",
                    song.drops[0], trace.firstAnchoredBeat, trace.anchoredPosition, int(trace.rightAfter[0]),
                    trace.judged[0], int(trace.rightAfter[1]), trace.judged[1], trace.changes);
        assert(trace.firstAnchoredBeat > song.drops[0] && trace.firstAnchoredBeat <= song.drops[0] + 8);
        assert(trace.anchoredPosition % 4 == 0); // Takes effect on a bar line.
        assert(trace.rightAfter[0] && trace.judged[0] > 20);
        assert(trace.rightAfter[1] && trace.judged[1] > 20);
        assert(trace.changes == 1); // Only the second drop moves it.
    }
    {
        // Section changes off: strong beats only, never anchored.
        PhraseTracker tracker;
        tracker.settings.enabled = false;
        tracker.settings.overrideBeats = 0;
        Song song;
        const Trace trace = play(tracker, song, 60.0f);
        assert(trace.firstAnchoredBeat < 0);
    }
    {
        // Beats stop being counted for 3 s: unknown, then strong beats again.
        PhraseTracker tracker;
        Song song;
        song.drops[1] = -1;
        song.breaks[1] = -1;
        const Trace trace = play(tracker, song, 50.0f, 30.0f, 3.0f);
        assert(trace.firstAnchoredBeat > song.drops[0]);
    }
    {
        // Default: the drop on a weak beat sets beat 1 at once, then the
        // strong beats, disagreeing for 16 beats, win it back on a bar line.
        PhraseTracker tracker;
        Song song;
        const Trace trace = play(tracker, song, 60.0f);
        std::printf("Phrase override: drop on beat %d anchored from beat %d, strong beats again from beat %d\n",
                    song.drops[0], trace.firstAnchoredBeat, trace.strongAgainAt);
        assert(trace.firstAnchoredBeat > song.drops[0] && trace.firstAnchoredBeat <= song.drops[0] + 8);
        assert(trace.strongAgainAt >= trace.firstAnchoredBeat + 16);
        assert(trace.strongAgainAt <= trace.firstAnchoredBeat + 16 + 4);
    }
    {
        // Pickup on beat 40 before the drop on 41: beat 1 is 41, not 40.
        for (const bool pickupRule : {true, false}) {
            PhraseTracker tracker;
            tracker.settings.overrideBeats = 0;
            tracker.settings.barCue = false;
            if (!pickupRule) tracker.settings.pickupDb = 0.0f;
            Song song;
            song.pickup = true;
            song.drops[1] = -1;
            song.breaks[1] = -1;
            const int expected = pickupRule ? song.drops[0] : song.drops[0] - 1;
            const Trace trace = play(tracker, song, 50.0f);
            std::printf("Phrase pickup rule %s: anchored from beat %d (position %d), beat 1 on beat %d\n",
                        pickupRule ? "on" : "off", trace.firstAnchoredBeat, trace.anchoredPosition,
                        trace.firstAnchoredBeat - trace.anchoredPosition);
            assert(trace.firstAnchoredBeat > song.drops[0]);
            assert((trace.firstAnchoredBeat - trace.anchoredPosition - expected) % 8 == 0);
        }
    }
    {
        // Bar cue: steady drums (no section changes), strong beats on even
        // indices; the "chord" changes every bar at index 4k + slot. A
        // change on slot 2 (strong) moves beat 1 there after 16 bars; on
        // slot 1 (weak) nothing moves. Then counting stops for 3 s and
        // restarts from index 0 with the change on slot 0: no stale move.
        for (const unsigned slot : {2u, 1u}) {
            PhraseTracker tracker;
            uint32_t index = 0;
            int lastBeat = -1, movedAt = -1, firstBad = -1;
            const float stop = 70.0f, resume = 73.0f;
            uint32_t offset = 0; // Index of the first beat after the restart.
            for (unsigned i = 0; i < unsigned(110.0f / Hop); ++i) {
                const float t = i * Hop;
                const bool counting = t < stop || t >= resume;
                const int beat = int(t * 2.0f);
                const float since = (t * 2.0f - float(beat)) * 0.5f;
                bool started = false;
                if (!counting) {
                    lastBeat = -1;
                    index = 0;
                    offset = 0;
                } else if (beat != lastBeat) {
                    if (lastBeat >= 0) ++index;
                    else if (t >= resume) offset = 1; // Restarted: the change moves to slot 0.
                    started = true;
                }
                if (counting) lastBeat = beat;
                const unsigned changeSlot = offset ? 0u : slot;
                const bool chord = ((index + 4u - changeSlot) / 4u) % 2u == 1u;
                float bands[16];
                for (float &b : bands) b = 0.001f;
                const float kick = expf(-since / 0.06f);
                bands[0] += 0.3f * kick;
                for (unsigned b = 6; b < 10; ++b) bands[b] += chord ? 0.01f : 0.0005f;
                for (unsigned b = 10; b < 14; ++b) bands[b] += chord ? 0.0005f : 0.01f;
                const PhraseTracker::Result r =
                    tracker.process(bands, Hop, counting, index, started, counting, uint8_t(index % 2), 120.0f);
                if (!started || !r.known) continue;
                if (t < stop && slot == 2 && movedAt < 0 && r.beatInPhrase % 4 == 0 && index % 4 == 2) movedAt = beat;
                if (t >= resume && r.beatInPhrase % 4 == 0 && index % 4 != 0 && firstBad < 0) firstBad = beat;
                // A weak-beat change never moves beat 1 off the first strong beat.
                if (slot == 1 && t < stop && r.beatInPhrase % 4 == 0) assert(index % 4 == 0);
            }
            if (slot == 2) {
                std::printf("Phrase bar cue: change on the second strong beat moves beat 1 there from beat %d\n", movedAt);
                assert(movedAt > 64 && movedAt < 64 + 12); // Once every slot has 16 bars, on a bar line.
            }
            assert(firstBad < 0); // After the restart, no move from the old song's evidence.
        }
    }
    std::puts("Phrase tracker passed: strong beats first, drop sets beat 1 on a bar line, second drop re-aligns, "
              "events off, counting stops, strong beats win back a weak-beat drop after 16 beats, pickup, bar cue.");
}
