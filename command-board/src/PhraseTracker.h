#pragma once

#include <math.h>
#include <stdint.h>

// Where the current beat sits in an 8-beat phrase (two 4/4 bars), so that
// 8-beat animation cycles start on beat 1 (owner, 2026-12-03/04).
//
// Beats are counted by StrongBeatTracker (one index per beat, by elapsed
// time). Position 0 of the phrase is set by, in order of trust:
//   1. A section change: low-band (0-3, 61-245 Hz) power over the last 1 s
//      at least 6 dB above the 4 s before it (the bass back after a
//      breakdown, a drop). Once the jump stops growing, its onset (the
//      biggest 33 ms rise near the start of that second) is matched to the
//      nearest counted beat, which becomes beat 1. Replay: such onsets land
//      on beat 1 in 22 of 27 cases (chance 25%).
//   2. Until the first section change: the strong/weak beats, with beat 1
//      on a strong beat. Which strong beat is arbitrary, except that
//      counting usually starts with the song, on beat 1.
// A new position 0 takes effect at the next bar line it implies, never
// mid-bar. After a section change, single strong/weak flips no longer move
// it, but 16 strong/weak beats in a row against it do (2026-12-04): a song
// that starts after silence often anchors on its first entry, which is not
// always beat 1 (live: Still D.R.E. a beat off for a whole song).
// Replay vs beat_this downbeats, 9 songs where the bar can be judged
// (2026-12-04): beat 1 right on 82% of beats (strong/weak alone, with an
// arbitrary bar: about 50%); about 0.8 re-alignments a minute.
// Prototype: scratch `bars/anchor_proto.py`; flags in tools/audio_replay.
//
// About 0.8 KB: allocate once on the heap on the command board.
class PhraseTracker {
  public:
    struct Settings {
        bool enabled = true;
        float jumpDb = 6.0f;            // Section change: rise of the last `afterSeconds` ...
        float afterSeconds = 1.0f;
        float beforeSeconds = 4.0f;     // ... over this long before it.
        float refractorySeconds = 8.0f; // Between section changes.
        float onsetSeconds = 0.3f;      // Onset search also reaches this far before the jump window.
        float waitSeconds = 2.0f;       // Longest wait for the jump to stop growing.
        // Strong/weak beats that disagree with a section change's beat 1 for
        // this many beats in a row move it after all (0: never).
        // Replay, 16 songs after 8 s of silence (as live), bar right on the
        // 11 with reliable bars: 53% -> 64% (Still D.R.E. 0 -> 94%, New
        // Religion 30 -> 64%; Tidal Wave 66 -> 58%). 8 and 32 score the same.
        unsigned overrideBeats = 16;
    };
    struct Result {
        bool known = false;
        uint8_t beatInPhrase = 0; // 0..7; 0 and 4 start a bar (valid when known).
        bool anchored = false;    // The position in effect came from a section change.
    };
    Settings settings;

    void reset() {
        const Settings keep = settings;
        *this = PhraseTracker();
        settings = keep;
    }

    // bands: linear band RMS (16). counting/beatIndex/beatStarted and the
    // strong/weak result come from StrongBeatTracker on the same hop; bpm is
    // the published tempo.
    Result process(const float *bands, float seconds, bool counting, uint32_t beatIndex, bool beatStarted,
                   bool pairKnown, uint8_t beatInPair, float bpm) {
        time += seconds;
        if (!counting) clearPhrase();
        if (beatStarted) {
            ticks[tickWrite] = Tick{time, beatIndex};
            tickWrite = (tickWrite + 1) % MaxTicks;
            if (tickCount < MaxTicks) ++tickCount;
            if (havePending && mod(int64_t(beatIndex) - pendingOrigin, 4) == 0) {
                origin = pendingOrigin;
                originFromEvent = pendingFromEvent;
                havePending = false;
            }
        }

        float low = 0.0f;
        for (unsigned b = 0; b < 4; ++b) low += bands[b] * bands[b];
        blockSum += low;
        if (++blockHops == BlockHops) {
            pushBlock(blockSum / float(BlockHops));
            blockSum = 0.0f;
            blockHops = 0;
            if (settings.enabled) sectionChange(bpm);
        }

        if (beatStarted && pairKnown) {
            const int64_t want = beatInPair == 0 ? int64_t(beatIndex) : int64_t(beatIndex) - 1;
            if (!haveOrigin) {
                origin = want;
                haveOrigin = true;
            }
            const bool disagrees = mod(int64_t(beatIndex) - origin, 2) != beatInPair;
            if (!fromEvent && disagrees && !havePending) {
                pendingOrigin = want;
                pendingFromEvent = false;
                havePending = true;
            }
            if (fromEvent && settings.overrideBeats > 0) {
                disagreeBeats = disagrees ? disagreeBeats + 1 : 0;
                if (disagreeBeats >= settings.overrideBeats && !havePending) {
                    pendingOrigin = want;
                    pendingFromEvent = false;
                    havePending = true;
                    fromEvent = false;
                    disagreeBeats = 0;
                }
            }
        }

        Result result;
        if (counting && haveOrigin) {
            result.known = true;
            result.beatInPhrase = uint8_t(mod(int64_t(beatIndex) - origin, 8));
            result.anchored = originFromEvent;
        }
        return result;
    }

    // Section changes placed on a beat so far (v8 sends it as a wrapping
    // count: cards may restart a cycle on a drop).
    uint32_t sections() const { return sectionChanges; }

  private:
    static constexpr unsigned BlockHops = 4;   // 33 ms blocks.
    static constexpr unsigned MaxBlocks = 160; // Over 5 s plus the onset look-back.
    static constexpr unsigned MaxTicks = 16;
    static constexpr float HopSeconds = 256.0f / 31250.0f;
    static constexpr float BlockSeconds = BlockHops * HopSeconds;

    struct Tick {
        float time;
        uint32_t index;
    };

    static int64_t mod(int64_t x, int64_t m) {
        const int64_t r = x % m;
        return r < 0 ? r + m : r;
    }

    static unsigned blocksFor(float seconds) {
        const long n = lroundf(seconds / BlockSeconds);
        return n < 1 ? 1u : unsigned(n);
    }

    void clearPhrase() {
        tickCount = 0;
        haveOrigin = false;
        havePending = false;
        fromEvent = false;
        originFromEvent = false;
        disagreeBeats = 0;
    }

    void pushBlock(float value) {
        blocks[blockWrite] = value;
        blockWrite = (blockWrite + 1) % MaxBlocks;
        ++blockCount;
    }

    // Block by absolute number (0 = first ever); must be within the ring.
    float block(uint32_t number) const {
        const uint32_t age = blockCount - 1 - number;
        return blocks[(blockWrite + MaxBlocks - 1 - age % MaxBlocks) % MaxBlocks];
    }

    float meanBlocks(uint32_t first, unsigned n) const {
        float sum = 0.0f;
        for (unsigned i = 0; i < n; ++i) sum += block(first + i);
        return sum / float(n);
    }

    void sectionChange(float bpm) {
        const unsigned after = blocksFor(settings.afterSeconds);
        const unsigned before = blocksFor(settings.beforeSeconds);
        if (after + before >= MaxBlocks || blockCount <= after + before) return;
        const float aft = meanBlocks(blockCount - after, after);
        const float bef = meanBlocks(blockCount - after - before, before);
        const float ratio = 10.0f * log10f((aft + 1e-12f) / (bef + 1e-12f));
        if (pendingJump) {
            // Wait for the jump to stop growing, then place its onset.
            if (ratio >= peakRatio && blockCount - jumpStart < blocksFor(settings.waitSeconds)) {
                peakRatio = ratio;
                peakBlock = blockCount;
                return;
            }
            pendingJump = false;
            placeOnset(after, bpm);
        } else if (ratio >= settings.jumpDb && time - lastJump > settings.refractorySeconds) {
            pendingJump = true;
            peakRatio = ratio;
            peakBlock = jumpStart = blockCount;
            lastJump = time;
        }
    }

    void placeOnset(unsigned after, float bpm) {
        // Biggest block-to-block rise from a little before the jump window
        // to the peak (block numbers lo-1 .. peakBlock-1).
        const long lowest = long(peakBlock) - long(after) - long(blocksFor(settings.onsetSeconds));
        const uint32_t lo = uint32_t(lowest < 1 ? 1 : lowest);
        if (blockCount - (lo - 1) > MaxBlocks || peakBlock < lo + 1) return;
        uint32_t best = lo;
        float bestRise = -1e30f;
        for (uint32_t i = lo; i < peakBlock; ++i) {
            const float rise = logf((block(i) + 1e-12f) / (block(i - 1) + 1e-12f));
            if (rise > bestRise) {
                bestRise = rise;
                best = i;
            }
        }
        const float onset = time - float(blockCount - best) * BlockSeconds;
        if (tickCount == 0) return;
        // Nearest counted beat (oldest first on ties).
        unsigned nearest = 0;
        float distance = 1e30f;
        for (unsigned i = 0; i < tickCount; ++i) {
            const Tick &tick = ticks[(tickWrite + MaxTicks - tickCount + i) % MaxTicks];
            const float d = fabsf(tick.time - onset);
            if (d < distance) {
                distance = d;
                nearest = i;
            }
        }
        if (distance >= 0.6f * 60.0f / fmaxf(bpm, 1.0f)) return;
        const int64_t start = ticks[(tickWrite + MaxTicks - tickCount + nearest) % MaxTicks].index;
        ++sectionChanges;
        if (!haveOrigin) {
            origin = start;
            haveOrigin = true;
            originFromEvent = true;
        } else if (mod(origin - start, 8) != 0) {
            pendingOrigin = start;
            pendingFromEvent = true;
            havePending = true;
        } else {
            originFromEvent = true; // Already right: now confirmed.
        }
        fromEvent = true;
        disagreeBeats = 0;
    }

    float time = 0.0f;
    // Low-band power in 33 ms blocks.
    float blocks[MaxBlocks] = {};
    unsigned blockWrite = 0;
    uint32_t blockCount = 0;
    float blockSum = 0.0f;
    unsigned blockHops = 0;
    // Section change in progress.
    bool pendingJump = false;
    float peakRatio = 0.0f;
    uint32_t peakBlock = 0;
    uint32_t jumpStart = 0;
    float lastJump = -1e9f;
    // Recent beats.
    Tick ticks[MaxTicks] = {};
    unsigned tickWrite = 0;
    unsigned tickCount = 0;
    // Phrase position 0.
    bool haveOrigin = false;
    int64_t origin = 0;
    bool havePending = false;
    int64_t pendingOrigin = 0;
    bool pendingFromEvent = false;
    bool fromEvent = false;       // A section change has set the phrase: strong/weak flips no longer move it.
    bool originFromEvent = false; // The origin in effect came from a section change.
    unsigned disagreeBeats = 0;   // Strong/weak beats in a row against a section change's beat 1.
    uint32_t sectionChanges = 0;
};
