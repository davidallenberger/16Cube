#include "BeatTracker.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

// Synthetic music for the NEW beat clock: kick-band hits on every beat (with a
// kick rise), optional louder off-beat treble, and a quiet floor elsewhere.
namespace {
constexpr float Dt = 256.0f / 31250.0f;

struct Song {
    float bpm = 120.0f;
    bool offbeatHats = false; // Treble on every off-beat, louder than the kick.
    bool missing = false;     // Every fifth kick missing.
};

struct Stats {
    unsigned beats = 0;
    unsigned onBeat = 0;
    float lastBpm = 0.0f;
    bool lastLocked = false;
};

// Plays `seconds` of `song` starting at song time `start`; checks the clock
// invariants every hop and scores beats after `judgeAfter` seconds.
Stats play(BeatTracker &tracker, const Song &song, float start, float seconds, float judgeAfter) {
    Stats stats;
    float previousPhase = -1.0f;
    uint32_t previousCount = 0;
    bool first = true;
    for (unsigned i = 0; i < unsigned(seconds / Dt); ++i) {
        const float time = start + i * Dt;
        const float position = time * song.bpm / 60.0f;
        const unsigned beat = unsigned(position);
        const float within = position - float(beat);
        const bool kick = within < song.bpm * Dt / 60.0f && (!song.missing || beat % 5 != 3);
        const float half = within - 0.5f;
        const bool hat = song.offbeatHats && half >= 0.0f && half < song.bpm * Dt / 60.0f;
        float bands[16];
        for (float &band : bands) band = 0.00002f;
        if (kick) {
            bands[0] = 0.02f;
            bands[1] = 0.01f;
        }
        if (hat) {
            for (unsigned b = 10; b < 16; ++b) bands[b] = 0.03f;
        }
        const BeatTracker::Output out = tracker.process(bands, true, kick ? 1.0f : 0.0f);
        assert(std::isfinite(out.bpm) && std::isfinite(out.phase));
        assert(out.phase >= 0.0f && out.phase < 1.0f);
        assert(out.confidence >= 0.0f && out.confidence <= 1.0f);
        if (!first) {
            // Phase only rises within a beat; it wraps exactly when the
            // counter advances, one beat at a time.
            if (out.beatCount == previousCount) {
                assert(out.phase >= previousPhase);
            } else {
                assert(out.beatCount == previousCount + 1);
                assert(out.beat && out.phase == 0.0f);
            }
        }
        first = false;
        previousPhase = out.phase;
        previousCount = out.beatCount;
        if (out.beat && i * Dt >= judgeAfter && out.bpm > 0.0f) {
            ++stats.beats;
            float error = within;
            error -= std::floor(error + 0.5f);
            stats.onBeat += std::fabs(error) < 0.08f;
        }
        stats.lastBpm = out.bpm;
        stats.lastLocked = out.locked;
    }
    return stats;
}

void steady(float bpm, bool hats, bool missing) {
    BeatTracker tracker;
    Song song;
    song.bpm = bpm;
    song.offbeatHats = hats;
    song.missing = missing;
    const Stats stats = play(tracker, song, 0.0f, 30.0f, 15.0f);
    const float expectedBeats = 15.0f * bpm / 60.0f;
    std::printf("Beat clock %.0f BPM%s%s -> %.1f BPM, %u/%u beats on, locked %d\n", bpm,
                hats ? " +off-beat hats" : "", missing ? " +missing kicks" : "", stats.lastBpm,
                stats.onBeat, stats.beats, int(stats.lastLocked));
    assert(std::fabs(stats.lastBpm - bpm) < bpm * 0.03f);
    assert(stats.lastLocked);
    assert(std::fabs(float(stats.beats) - expectedBeats) <= 2.0f);
    assert(stats.onBeat >= stats.beats * 9 / 10);
}

void silenceAndNewSong() {
    BeatTracker tracker;
    Song song;
    song.bpm = 128.0f;
    play(tracker, song, 0.0f, 20.0f, 20.0f);
    // Three seconds of silence: inactive, then the old tempo is forgotten.
    float bands[16];
    for (float &band : bands) band = 0.0f;
    BeatTracker::Output out;
    for (unsigned i = 0; i < unsigned(3.0f / Dt); ++i) out = tracker.process(bands, false, 0.0f);
    assert(!out.active && !out.locked);
    assert(out.bpm == 0.0f);
    song.bpm = 95.0f;
    const Stats stats = play(tracker, song, 0.0f, 25.0f, 12.0f);
    assert(std::fabs(stats.lastBpm - 95.0f) < 3.0f);
    assert(stats.onBeat >= stats.beats * 9 / 10);
}

void mixWithoutSilence() {
    // A DJ mix: 124 BPM straight into 140 BPM. The tempo must follow.
    BeatTracker tracker;
    Song song;
    song.bpm = 124.0f;
    play(tracker, song, 0.0f, 25.0f, 25.0f);
    song.bpm = 140.0f;
    const Stats stats = play(tracker, song, 0.0f, 25.0f, 15.0f);
    std::printf("Beat clock mix 124 -> 140 BPM: %.1f BPM after 25 s, %u/%u beats on\n", stats.lastBpm,
                stats.onBeat, stats.beats);
    assert(std::fabs(stats.lastBpm - 140.0f) < 4.0f);
    assert(stats.onBeat >= stats.beats * 8 / 10);
}

void unknownUntilSettled() {
    BeatTracker tracker;
    Song song;
    const Stats stats = play(tracker, song, 0.0f, 2.5f, 0.0f);
    assert(stats.lastBpm == 0.0f && !stats.lastLocked); // Too early for a settled tempo.
}
} // namespace

int main() {
    for (const float bpm : {90.0f, 110.0f, 120.0f, 128.0f, 140.0f, 160.0f, 174.0f}) {
        steady(bpm, false, false);
    }
    steady(124.0f, true, false);  // Louder off-beat hats: the kicks keep the beat.
    steady(128.0f, true, true);   // ... and with every fifth kick missing.
    silenceAndNewSong();
    mixWithoutSilence();
    unknownUntilSettled();
    std::printf("Beat clock tests passed: synthetic tempos, off-beat hats, missing kicks, "
                "silence reset, DJ mix, settling.\n");
    return 0;
}
