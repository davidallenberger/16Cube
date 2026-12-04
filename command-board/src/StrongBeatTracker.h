#pragma once

#include <math.h>
#include <stdint.h>

// Which beats are strong (beats 1 and 3 of a 4/4 bar) and which are weak
// (2 and 4). Owner decision 2026-11-29: ship strong/weak only. Telling
// beat 1 from beat 3 needs phrase-length context; in replay a four-slot
// version landed on beat 3 about as often as on beat 1, and the reference
// (beat_this) was unsure there too.
//
// Each predicted beat (a wrap of the tempo phase) is scored by four
// level-independent cues, in log units:
//   1. Bass rise at the beat: low-band (0-3) power in the first 100 ms
//      after the beat over the 100 ms before it (kicks and bass notes
//      usually start strongest on 1 and 3). Counts for strong.
//   2. Midrange change from the previous beat: RMS difference of the
//      bands 4-15 log power averaged over each beat (chords change there).
//      Counts for strong.
//   3. Air rise (2026-12-04): bands 14-15 (7-16 kHz) in the first 100 ms
//      after the beat over the 100 ms before it. Claps and snares on the
//      backbeat (2 and 4) make it rise there. Counts for weak.
//   4. Bright centre (2026-12-04): bands 11-15 (2.6-16 kHz) within 60 ms of
//      the beat over the beat's own average. Catches a clap that lands a
//      little before the beat (Strobe), which cue 3 misses. Counts for weak.
// Cues 3 and 4 fix songs where the bass rise points the wrong way: a snare
// body (180-300 Hz) inside the bass bands (Superstition), or a bass line
// that moves on 2 and 4 (In My Place).
// Each cue is standardized against its own recent beats, and their
// weighted sum adds to the evidence for that beat's slot (beat index mod
// 2). The slot with more evidence is "strong"; it switches only past a
// margin.
// Replay vs beat_this downbeats, 13 songs with reliable bars (2026-12-04,
// strong beat right): mean 66% -> 83%; Superstition 24% -> 100%, In My
// Place 17% -> 91%, New Religion 73% -> 91%, Still D.R.E. 84% -> 100%.
// Songs at double tempo (Levee, Lose Yourself) stay at 50% by construction.
// Dubstep's snare on beat 3 still reads as weak (Scary Monsters).
// Prototype: scratch `bars/pair_proto.py`; flags in tools/audio_replay.
class StrongBeatTracker {
  public:
    struct Settings {
        float memoryPairs = 16.0f;       // Evidence memory, in two-beat pairs.
        float switchMargin = 0.3f;       // Relative evidence margin needed to swap.
        float riseSeconds = 0.1f;        // Bass- and air-rise window on each side of a beat.
        float nearSeconds = 0.06f;       // Bright-centre window on each side of a beat.
        float airRiseWeight = 1.0f;      // Cue 3 (backbeat).
        float brightCenterWeight = 1.0f; // Cue 4 (backbeat, early claps).
    };
    // Before 2026-12-04: bass rise and midrange change only, 4-pair memory.
    static Settings bassAndMidOnly() {
        Settings s;
        s.memoryPairs = 4.0f;
        s.airRiseWeight = 0.0f;
        s.brightCenterWeight = 0.0f;
        return s;
    }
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

    // Beat counting shared with PhraseTracker: whether beats are being
    // counted, the current beat's index, and whether it began on this hop.
    bool counting() const { return inBeat; }
    uint32_t beatIndex() const { return index; }
    bool beatStarted() const { return startedNow; }

    // bands: linear band RMS (16). phase/bpm/active: the published tempo.
    Result process(const float *bands, float phase, float bpm, bool active, float seconds) {
        time += seconds;
        startedNow = false;
        float low = 0.0f, air = 0.0f, bright = 0.0f;
        for (unsigned b = 0; b < 4; ++b) low += bands[b] * bands[b];
        for (unsigned b = 11; b < 16; ++b) bright += bands[b] * bands[b];
        for (unsigned b = 14; b < 16; ++b) air += bands[b] * bands[b];
        const unsigned window = hops(settings.riseSeconds, seconds);
        const unsigned near = hops(settings.nearSeconds, seconds);

        if (!active || bpm <= 0.0f) {
            inactiveSeconds += seconds;
            if (inactiveSeconds > 2.0f) {
                const Settings keep = settings;
                *this = StrongBeatTracker();
                settings = keep;
            }
            push(low, air, bright);
            lastPhase = phase;
            return Result();
        }
        inactiveSeconds = 0.0f;

        const bool wrapped = havePhase && phase < lastPhase - 0.5f;
        lastPhase = phase;
        havePhase = true;
        if (wrapped) beatTick(bpm, window, near);

        // Accumulate the beat in progress.
        if (inBeat) {
            for (unsigned b = 4; b < 16; ++b) midSum[b - 4] += bands[b] * bands[b];
            brightSum += bright;
            ++beatHops;
            if (earlyHops < window) {
                earlySum += low;
                earlyAir += air;
                ++earlyHops;
            }
            if (nearAfterHops < near) {
                nearAfter += bright;
                ++nearAfterHops;
            }
        }
        push(low, air, bright);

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
    static constexpr unsigned Cues = 4;

    static unsigned hops(float windowSeconds, float seconds) {
        const unsigned n = seconds > 0.0f ? unsigned(lroundf(windowSeconds / seconds)) : 1u;
        return n < 1 ? 1 : (n > MaxWindow ? MaxWindow : n);
    }

    void push(float low, float air, float bright) {
        lowRing[ringWrite] = low;
        airRing[ringWrite] = air;
        brightRing[ringWrite] = bright;
        ringWrite = (ringWrite + 1) % MaxWindow;
        if (ringCount < MaxWindow) ++ringCount;
    }

    // Sum of the last `window` hops of `ring` (fewer at startup); `count`
    // receives how many.
    float recentSum(const float *ring, unsigned window, unsigned &count) const {
        count = ringCount < window ? ringCount : window;
        float sum = 0.0f;
        for (unsigned i = 0; i < count; ++i) sum += ring[(ringWrite + MaxWindow - 1 - i) % MaxWindow];
        return sum;
    }

    float recentMean(const float *ring, unsigned window) const {
        unsigned count = 0;
        const float sum = recentSum(ring, window, count);
        return count ? sum / float(count) : 0.0f;
    }

    void beatTick(float bpm, unsigned window, unsigned near) {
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
        startedNow = true;
        beforeLow = recentMean(lowRing, window);
        beforeAir = recentMean(airRing, window);
        nearBefore = recentSum(brightRing, near, nearBeforeHops);
        earlySum = 0.0f;
        earlyAir = 0.0f;
        earlyHops = 0;
        nearAfter = 0.0f;
        nearAfterHops = 0;
        brightSum = 0.0f;
        beatHops = 0;
        for (float &m : midSum) m = 0.0f;
    }

    void finishBeat() {
        if (beatHops == 0) return;
        const float early = earlyHops ? earlySum / float(earlyHops) : 0.0f;
        const float rise = fmaxf(0.0f, logf((early + 1e-12f) / (beforeLow + 1e-12f)));
        const float earlyAirMean = earlyHops ? earlyAir / float(earlyHops) : 0.0f;
        const float airRise = logf((earlyAirMean + 1e-12f) / (beforeAir + 1e-12f));
        const unsigned nearHops = nearBeforeHops + nearAfterHops;
        const float nearMean = nearHops ? (nearBefore + nearAfter) / float(nearHops) : 0.0f;
        const float brightCenter = logf((nearMean + 1e-12f) / (brightSum / float(beatHops) + 1e-12f));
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
        // Positive weights count for a strong beat, negative for a weak one.
        const float cues[Cues] = {rise, change, airRise, brightCenter};
        const float weights[Cues] = {1.0f, 1.0f, -settings.airRiseWeight, -settings.brightCenterWeight};
        const float statsKeep = expf(-1.0f / 32.0f);
        float z = 0.0f;
        for (unsigned c = 0; c < Cues; ++c) {
            z += weights[c] * (cues[c] - mean[c]) / sqrtf(variance[c] + 1e-9f);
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
    bool startedNow = false;
    float tickTime = 0.0f;
    uint32_t index = 0;
    float lowRing[MaxWindow] = {};
    float airRing[MaxWindow] = {};
    float brightRing[MaxWindow] = {};
    unsigned ringWrite = 0;
    unsigned ringCount = 0;
    float beforeLow = 0.0f;
    float beforeAir = 0.0f;
    float nearBefore = 0.0f;
    unsigned nearBeforeHops = 0;
    float earlySum = 0.0f;
    float earlyAir = 0.0f;
    unsigned earlyHops = 0;
    float nearAfter = 0.0f;
    unsigned nearAfterHops = 0;
    float brightSum = 0.0f;
    unsigned beatHops = 0;
    float midSum[12] = {};
    float previousMid[12] = {};
    bool havePreviousMid = false;
    float mean[Cues] = {0.0f, 0.0f, 0.0f, 0.0f};
    float variance[Cues] = {1.0f, 1.0f, 1.0f, 1.0f};
    float evidence[2] = {0.0f, 0.0f};
    unsigned choice = 0;
    bool choiceMade = false;
    float confidence = 0.0f;
    unsigned scoredBeats = 0;
};
