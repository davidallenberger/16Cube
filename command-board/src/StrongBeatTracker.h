#pragma once

#include <math.h>
#include <stdint.h>

// Which beats are strong (beats 1 and 3 of a 4/4 bar) and which are weak
// (2 and 4). Owner decision 2026-11-29: ship strong/weak only. Telling
// beat 1 from beat 3 needs phrase-length context; in replay a four-slot
// version landed on beat 3 about as often as on beat 1, and the reference
// (beat_this) was unsure there too.
//
// Each predicted beat (a wrap of the tempo phase) is scored by two
// level-independent cues, in log units:
//   1. Bass rise at the beat: low-band (0-3) power in the first 100 ms
//      after the beat over the 100 ms before it (kicks and bass notes
//      usually start strongest on 1 and 3).
//   2. Midrange change from the previous beat: RMS difference of the
//      bands 4-15 log power averaged over each beat (chords change there).
// Each cue is standardized against its own recent beats, and their sum
// adds to the evidence for that beat's slot (beat index mod 2). The slot
// with more evidence is "strong"; it switches only past a margin.
// Replay vs beat_this downbeats (2026-11-29, strong beat right): Levels
// 87%, Sandstorm 58% (its reference is mostly 1-beat bars), Lay Low 94%,
// In My Place 87% (held out). Prototype: scratch `strong_proto.py`.
class StrongBeatTracker {
  public:
    struct Settings {
        float memoryPairs = 4.0f;  // Evidence memory, in two-beat pairs.
        float switchMargin = 0.3f; // Relative evidence margin needed to swap.
        float riseSeconds = 0.1f;  // Bass-rise window on each side of a beat.
    };
    struct Result {
        bool known = false;
        uint8_t beatInPair = 0;    // 0 strong, 1 weak (valid when known).
        float confidence = 0.0f;   // 0..1.
    };
    Settings settings;

    void reset() {
        const Settings keep = settings;
        *this = StrongBeatTracker();
        settings = keep;
    }

    // bands: linear band RMS (16). phase/bpm/active: the published tempo.
    Result process(const float *bands, float phase, float bpm, bool active, float seconds) {
        time += seconds;
        float low = 0.0f;
        for (unsigned b = 0; b < 4; ++b) low += bands[b] * bands[b];
        const unsigned window = riseHops(seconds);

        if (!active || bpm <= 0.0f) {
            inactiveSeconds += seconds;
            if (inactiveSeconds > 2.0f) {
                const Settings keep = settings;
                *this = StrongBeatTracker();
                settings = keep;
            }
            pushLow(low, window);
            lastPhase = phase;
            return Result();
        }
        inactiveSeconds = 0.0f;

        const bool wrapped = havePhase && phase < lastPhase - 0.5f;
        lastPhase = phase;
        havePhase = true;
        if (wrapped) beatTick(bpm, window);

        // Accumulate the beat in progress.
        if (inBeat) {
            for (unsigned b = 4; b < 16; ++b) midSum[b - 4] += bands[b] * bands[b];
            ++beatHops;
            if (earlyHops < window) {
                earlySum += low;
                ++earlyHops;
            }
        }
        pushLow(low, window);

        Result result;
        if (inBeat && choiceMade && scoredBeats >= 8) {
            result.known = true;
            result.beatInPair = uint8_t((index + 2u - choice) % 2u);
            result.confidence = confidence;
        }
        return result;
    }

  private:
    static constexpr unsigned MaxWindow = 32;

    unsigned riseHops(float seconds) const {
        const unsigned n = seconds > 0.0f ? unsigned(lroundf(settings.riseSeconds / seconds)) : 1u;
        return n < 1 ? 1 : (n > MaxWindow ? MaxWindow : n);
    }

    void pushLow(float low, unsigned window) {
        ring[ringWrite] = low;
        ringWrite = (ringWrite + 1) % MaxWindow;
        if (ringCount < window) ++ringCount;
    }

    float recentLow(unsigned window) const {
        const unsigned n = ringCount < window ? ringCount : window;
        if (n == 0) return 0.0f;
        float sum = 0.0f;
        for (unsigned i = 0; i < n; ++i) sum += ring[(ringWrite + MaxWindow - 1 - i) % MaxWindow];
        return sum / float(n);
    }

    void beatTick(float bpm, unsigned window) {
        // A correction backwards across a beat can wrap twice in quick
        // succession; count beats by elapsed time, not by raw wraps.
        if (inBeat) {
            // The CURRENT tempo sets the beat length: a remembered length can
            // stick at double after a brief half-tempo reading (replay, Lay
            // Low at -10 dB) and then count only every second beat.
            const float dt = time - tickTime;
            const float ratio = dt * bpm / 60.0f;
            if (ratio < 0.6f) return;
            const long steps = lroundf(ratio);
            finishBeat();
            index += uint32_t(steps < 1 ? 1 : steps);
        }
        tickTime = time;
        inBeat = true;
        beforeLow = recentLow(window);
        earlySum = 0.0f;
        earlyHops = 0;
        beatHops = 0;
        for (float &m : midSum) m = 0.0f;
    }

    void finishBeat() {
        if (beatHops == 0) return;
        const float early = earlyHops ? earlySum / float(earlyHops) : 0.0f;
        const float rise = fmaxf(0.0f, logf((early + 1e-12f) / (beforeLow + 1e-12f)));
        float mid[12];
        for (unsigned i = 0; i < 12; ++i) mid[i] = logf(midSum[i] / float(beatHops) + 1e-12f);
        float change = 0.0f;
        if (havePreviousMid) {
            for (unsigned i = 0; i < 12; ++i) change += (mid[i] - previousMid[i]) * (mid[i] - previousMid[i]);
            change = sqrtf(change / 12.0f);
        }
        for (unsigned i = 0; i < 12; ++i) previousMid[i] = mid[i];
        havePreviousMid = true;

        // Standardize each cue against recent beats (stats before update).
        const float cues[2] = {rise, change};
        const float statsKeep = expf(-1.0f / 32.0f);
        float z = 0.0f;
        for (unsigned c = 0; c < 2; ++c) {
            z += (cues[c] - mean[c]) / sqrtf(variance[c] + 1e-9f);
            mean[c] = mean[c] * statsKeep + cues[c] * (1.0f - statsKeep);
            variance[c] = variance[c] * statsKeep +
                          (cues[c] - mean[c]) * (cues[c] - mean[c]) * (1.0f - statsKeep);
        }
        const float keep = expf(-1.0f / (2.0f * settings.memoryPairs));
        evidence[0] *= keep;
        evidence[1] *= keep;
        evidence[index % 2u] += z;
        const unsigned best = evidence[0] >= evidence[1] ? 0u : 1u;
        const float margin = fabsf(evidence[0] - evidence[1]) /
                             (fabsf(evidence[0]) + fabsf(evidence[1]) + 1e-9f);
        if (!choiceMade || (best != choice && margin > settings.switchMargin)) {
            choice = best;
            choiceMade = true;
        }
        confidence = fminf(1.0f, margin / 0.5f);
        ++scoredBeats;
    }

    float time = 0.0f;
    float inactiveSeconds = 0.0f;
    float lastPhase = 0.0f;
    bool havePhase = false;
    bool inBeat = false;
    float tickTime = 0.0f;
    uint32_t index = 0;
    float ring[MaxWindow] = {};
    unsigned ringWrite = 0;
    unsigned ringCount = 0;
    float beforeLow = 0.0f;
    float earlySum = 0.0f;
    unsigned earlyHops = 0;
    unsigned beatHops = 0;
    float midSum[12] = {};
    float previousMid[12] = {};
    bool havePreviousMid = false;
    float mean[2] = {0.0f, 0.0f};
    float variance[2] = {1.0f, 1.0f};
    float evidence[2] = {0.0f, 0.0f};
    unsigned choice = 0;
    bool choiceMade = false;
    float confidence = 0.0f;
    unsigned scoredBeats = 0;
};
