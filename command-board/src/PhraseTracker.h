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
//      on beat 1 in 22 of 27 cases (chance 25%). Pickup (2026-12-04): when
//      the next beat's bass is clearly louder, the onset was a bass hit on
//      beat 4 before the full drop (Don't You Worry Child, C.R.E.A.M.), so
//      beat 1 is the next beat; placing waits until that beat is heard.
//   2. Until the first section change: the strong/weak beats, with beat 1
//      on a strong beat.
//   3. Bar cue (2026-12-04): which strong beat is beat 1, not 3. Spectral
//      change at each beat (16 log bands, the beat before vs the beat
//      after: drums, bass and chords change at the bar line) is averaged
//      per beat slot (index mod 4) over about 32 bars. Once every slot has
//      16 bars, when the slot with the most change is the other strong slot
//      and leads the current one by 10%, beat 1 moves two beats, also after
//      a section change. The evidence starts over when counting stops (the
//      count restarts from 0). A top
//      slot on a weak beat decides nothing: Still D.R.E.'s most changed
//      beat is 4, which would move a right beat 1.
// A new position 0 takes effect at the next bar line it implies, never
// mid-bar. After a section change, single strong/weak flips no longer move
// it, but 16 strong/weak beats in a row against it do (2026-12-04): a song
// that starts after silence often anchors on its first entry, which is not
// always beat 1 (live: Still D.R.E. a beat off for a whole song).
// Replay vs beat_this downbeats, 9 songs where the bar can be judged
// (2026-12-04): beat 1 right on 82% of beats (strong/weak alone, with an
// arbitrary bar: about 50%); about 0.8 re-alignments a minute. Pickup and
// bar cue (2026-12-04, 15 songs with reliable bars at our tempo, after
// silence): bar right +9 points on the 9 tuning songs (Lay Low +39, New
// Religion +19, Don't You Worry Child +16), +16 on the 6 held out
// (C.R.E.A.M. +81, Superstition +18, Veridis Quo +10), worst song -1; at
// 6 dB louder or quieter it still beats the old rules by 5-12 points (held
// out about 20). Beats unchanged.
// Flags in tools/audio_replay (pickup 0 and cue off give the rules before).
//
// About 1 KB: allocate once on the heap on the command board.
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
        // Pickup: the beat after a section change's onset this much louder
        // (low bands, one beat each) makes it beat 1. 0: off. Replay: 4-6 dB
        // score the same; 3 dB moves a right Levels drop.
        float pickupDb = 4.0f;
        // Bar cue (beat 1 vs 3). Memory 24-48 bars and margins 0.05-0.2
        // score within a point of each other.
        bool barCue = true;
        float cueBars = 32.0f;  // Memory per beat slot, in bars.
        float cueMargin = 0.1f; // Lead the other strong slot needs ...
        float cueMinLead = 0.001f; // ... and at least this much change (real songs' top slot: 0.002-0.07).
        // Bars seen in every slot before it decides (16: about 30 s after the
        // count starts; 4 and 8 decide on too little and cost Children 11).
        unsigned cueMinBars = 16;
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
        barCueEvidence(bands, counting, beatIndex, beatStarted);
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

        if (beatStarted && settings.barCue) barCueDecide();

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
    static constexpr float PlaceSeconds = 3.0f;  // Longest wait to place an onset.
    static constexpr float CueScale = 1.0e4f;    // log(1 + CueScale x band RMS).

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
        placing = false;
        for (unsigned s = 0; s < 4; ++s) {
            cueSlot[s] = 0.0f;
            cueSeen[s] = 0;
        }
        cueHops = 0;
        haveCueIndex = false;
        havePrevSpectrum = false;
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
        if (placing) placeOnset(bpm);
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
            findOnset(after);
        } else if (ratio >= settings.jumpDb && time - lastJump > settings.refractorySeconds) {
            pendingJump = true;
            peakRatio = ratio;
            peakBlock = jumpStart = blockCount;
            lastJump = time;
        }
    }

    void findOnset(unsigned after) {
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
        onsetTime = time - float(blockCount - best) * BlockSeconds;
        placing = true;
        placingSince = time;
    }

    // Mean block power over [from, from + seconds), once that has been heard
    // and while it is still in the ring.
    bool level(float from, float seconds, float &out) const {
        const float ageStart = time - from, ageEnd = time - (from + seconds);
        if (ageEnd < 0.0f) return false;
        const long first = long(blockCount) - lroundf(ageStart / BlockSeconds);
        const long last = long(blockCount) - 1 - lroundf(ageEnd / BlockSeconds);
        if (first < 1 || first < long(blockCount) - long(MaxBlocks) || last < first) return false;
        float sum = 0.0f;
        for (long i = first; i <= last; ++i) sum += block(uint32_t(i));
        out = sum / float(last - first + 1);
        return true;
    }

    // Called every block while an onset waits to be placed.
    void placeOnset(float bpm) {
        const float onset = onsetTime;
        if (tickCount == 0 || time - placingSince > PlaceSeconds) {
            placing = false;
            return;
        }
        const float period = 60.0f / fmaxf(bpm, 1.0f);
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
        if (distance >= 0.6f * period) {
            placing = false;
            return;
        }
        const Tick &chosen = ticks[(tickWrite + MaxTicks - tickCount + nearest) % MaxTicks];
        int64_t start = chosen.index;
        if (settings.pickupDb > 0.0f) {
            float here = 0.0f, next = 0.0f;
            if (!level(chosen.time + period, period, next)) return; // Next beat not heard yet.
            if (!level(chosen.time, period, here)) {
                placing = false;
                return;
            }
            if (10.0f * log10f((next + 1e-12f) / (here + 1e-12f)) > settings.pickupDb) ++start;
        }
        placing = false;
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

    // Bar cue: on each counted beat, the mean log spectrum of the beat that
    // just ended; its distance from the beat before is the change at its
    // start, averaged into that beat's slot.
    void barCueEvidence(const float *bands, bool counting, uint32_t beatIndex, bool beatStarted) {
        if (!counting) return; // clearPhrase() has reset it.
        if (beatStarted) {
            if (cueHops > 0 && haveCueIndex && beatIndex == cueIndex + 1) {
                float now[16];
                for (unsigned b = 0; b < 16; ++b) now[b] = cueSum[b] / float(cueHops);
                if (havePrevSpectrum && prevSpectrumIndex + 1 == cueIndex) {
                    float dot = 0.0f, a = 0.0f, c = 0.0f;
                    for (unsigned b = 0; b < 16; ++b) {
                        dot += prevSpectrum[b] * now[b];
                        a += prevSpectrum[b] * prevSpectrum[b];
                        c += now[b] * now[b];
                    }
                    const float change = 1.0f - dot / (sqrtf(a * c) + 1e-12f);
                    const unsigned slot = cueIndex % 4;
                    // Running mean until the memory is full, then a leaky one.
                    const float memory = fmaxf(settings.cueBars, 1.0f);
                    const float rate = float(cueSeen[slot]) < memory ? 1.0f / float(cueSeen[slot] + 1) : 1.0f / memory;
                    cueSlot[slot] += (change - cueSlot[slot]) * rate;
                    ++cueSeen[slot];
                }
                for (unsigned b = 0; b < 16; ++b) prevSpectrum[b] = now[b];
                prevSpectrumIndex = cueIndex;
                havePrevSpectrum = true;
            } else {
                havePrevSpectrum = false; // The count jumped: start over.
            }
            for (float &v : cueSum) v = 0.0f;
            cueHops = 0;
            cueIndex = beatIndex;
            haveCueIndex = true;
        }
        for (unsigned b = 0; b < 16; ++b) cueSum[b] += logf(1.0f + CueScale * bands[b]);
        ++cueHops;
    }

    // Beat 1 vs 3: move beat 1 two beats when the slot with the most change
    // is the other strong slot and leads the current one clearly.
    void barCueDecide() {
        if (!haveOrigin || havePending) return;
        for (unsigned s = 0; s < 4; ++s)
            if (cueSeen[s] < settings.cueMinBars) return;
        const unsigned one = unsigned(mod(origin, 4)), three = (one + 2) % 4;
        unsigned top = 0;
        for (unsigned s = 1; s < 4; ++s)
            if (cueSlot[s] > cueSlot[top]) top = s;
        if (top != three) return;
        const float lead = cueSlot[three] - cueSlot[one];
        if (lead <= settings.cueMargin * (cueSlot[one] + cueSlot[three]) || lead <= settings.cueMinLead) return;
        pendingOrigin = origin + 2;
        pendingFromEvent = false;
        havePending = true;
        fromEvent = false; // Strong/weak flips move it again, as before a drop.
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
    // Onset waiting to be placed on a beat.
    bool placing = false;
    float onsetTime = 0.0f;
    float placingSince = 0.0f;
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
    // Bar cue.
    float cueSum[16] = {};
    unsigned cueHops = 0;
    uint32_t cueIndex = 0;
    bool haveCueIndex = false;
    float prevSpectrum[16] = {};
    uint32_t prevSpectrumIndex = 0;
    bool havePrevSpectrum = false;
    float cueSlot[4] = {};
    unsigned cueSeen[4] = {};
};
