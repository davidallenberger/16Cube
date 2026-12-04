#pragma once

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// NEW beat clock (2026-12-03): an online, causal beat tracker in the style of
// BTrack (Stark/Davies/Plumbley: a cumulative beat score plus a tempo comb on
// the onset autocorrelation), fed by the same linear band RMS as TempoTracker.
// Tuned offline on 16 owner songs against beat_this beats
// (tools/audio_replay/rhythm_suite.py): beat F 0.54 -> ~0.80.
//
// Per hop (256 samples, 122 Hz):
//   * Onset strength: positive log-band flux of the 16 bands, minus its 1 s
//     running mean. The beat score also adds the kick-band rise (kicks mark
//     the beat; hats and off-beat bass otherwise pull the grid off it).
//   * Cumulative score: each hop's onset strength plus the best earlier score
//     about one beat back (log-Gaussian window), so beats reinforce beats.
//   * Tempo every 0.5 s: comb over a running (8 s) onset autocorrelation at
//     1x-4x the period plus half the period (separates the beat from 3:2 and
//     4:3 rhythms), a broad prior around 120 BPM, then a smooth tempo path
//     (BPM moves about 2 per update, with a small chance of a jump, so a
//     new song in a mix is followed within seconds) - 60..180 BPM. A new
//     tempo counts only after holding 2 s.
//   * Half a beat after each beat, the score is projected forward and the
//     next beat placed at its best point near one period later. When kicks
//     have landed consistently off our grid for ~6 s (kick-phase arbiter),
//     the next beat is placed on the kicks instead.
// Work: ~500 multiply-adds per hop for the autocorrelation, ~90 for the
// score, ~15k every 0.5 s for the tempo and ~16k per beat for the forecast.
// Memory: ~9 KB, kept OUT of TempoTracker (whose reset copies a temporary).
class BeatTracker {
  public:
    struct Output {
        float bpm = 0.0f;        // 0 until a tempo exists and has settled.
        float phase = 0.0f;      // 0 at a beat, rising to just below 1 before the next.
        uint32_t beatCount = 0;  // Beats since reset; +1 at every phase wrap.
        float confidence = 0.0f; // 0..1 from tempo salience (not a probability).
        bool active = false;     // Audible recently (as TempoTracker).
        bool locked = false;     // Confidence hysteresis, as TempoTracker.
        bool beat = false;       // A beat landed this hop.
    };

    // Exposed for replay sweeps; firmware uses these defaults.
    static inline float KickWeight = 5.0f;        // Kick rise in the beat score.
    static inline float Alpha = 0.9f;             // Cumulative score memory.
    static inline float Tightness = 12.0f;        // Beat-to-beat window sharpness.
    static inline float PriorBpm = 120.0f;        // Tempo prior center ...
    static inline float PriorOctaves = 1.0f;      // ... and spread.
    static inline float HalfWeight = 1.0f;        // Comb weight of the half period.
    static inline float AcfSeconds = 8.0f;        // Autocorrelation memory.
    static inline float PredictWidth = 0.5f;      // Forecast window sd (beats).
    static inline float ArbiterConcentration = 0.5f;
    static inline float ArbiterWidth = 0.15f;     // Forecast window sd on the kicks (beats).
    static inline float ArbiterMemorySeconds = 6.0f;
    static inline float ConfidenceSalience = 0.25f; // Salience that reads as confidence 1.
    // A new tempo (more than 4% from the last settled one) must hold this
    // long before its beats count: while the tempo is still jumping (a
    // beatless intro, an octave correction) the beat is reported unknown.
    // Replay: Still D.R.E.'s piano intro otherwise emits ~40 wrong beats.
    static inline float SettleSeconds = 2.0f;
    // Chance per update of jumping to any tempo. Without it a far tempo can
    // only climb from near zero: in a DJ mix with no silence between songs
    // the tempo took 20-37 s to follow the new song; with it, 2-22 s.
    static inline float TempoJump = 0.01f;

    void reset() {
        // In place: no large temporary on the acquisition task's stack.
        memset(this, 0, sizeof(*this));
        period = Rate * 60.0f / 120.0f;
        weightsFor = -1.0f;
        acfDecay = expf(-1.0f / (AcfSeconds * Rate));
        arbiterKeep = expf(-1.0f / (Rate * ArbiterMemorySeconds));
        for (int d = -StepRadius; d <= StepRadius; ++d) {
            kernel[d + StepRadius] = expf(-0.5f * (d / StepSd) * (d / StepSd));
        }
        for (unsigned j = 0; j < Candidates; ++j) {
            posterior[j] = 1.0f / Candidates;
            const float octaves = log2f(float(MinBpm + j) / PriorBpm) / PriorOctaves;
            prior[j] = expf(-0.5f * octaves * octaves);
            column[j] = 0.0f;
            for (int d = -StepRadius; d <= StepRadius; ++d) {
                const int i = int(j) + d;
                if (i >= 0 && i < int(Candidates)) column[j] += kernel[d + StepRadius];
            }
        }
        quietSeconds = 1.0f;
        initialized = true;
    }

    Output process(const float *bands, bool audible, float kickRise) {
        if (!initialized) reset();
        const float seconds = 1.0f / Rate;
        quietSeconds = audible ? 0.0f : quietSeconds + seconds;
        if (quietSeconds > 2.0f && !quietReset) {
            // A new recording must not inherit the old one's tempo. Keep only
            // the free-running output clock.
            const float keepPhase = phase;
            const uint32_t keepCount = beatCount;
            const float keepBpm = outputBpm;
            reset();
            phase = keepPhase;
            beatCount = keepCount;
            outputBpm = keepBpm;
            quietReset = true;
        }
        if (audible) quietReset = false;

        // Onset strength: positive log-band flux (the first hop has none).
        float flux = 0.0f;
        for (unsigned b = 0; b < 16; ++b) {
            const float e = log1pf(Compress * fmaxf(0.0f, bands[b]));
            if (started) flux += fmaxf(0.0f, e - previousLog[b]);
            previousLog[b] = e;
        }
        started = true;
        const float rise = fmaxf(0.0f, kickRise);
        arbitrate(rise);
        const bool beat = push(flux, flux + KickWeight * rise);

        if (beat) {
            phase = 0.0f;
            ++beatCount;
        } else {
            // Reach 1 exactly when the forecast beat lands; before the
            // forecast exists, advance at the tempo.
            const float rate = havePrediction && predicted > n
                ? (1.0f - phase) / float(predicted - n)
                : 1.0f / period;
            phase = fminf(0.99998f, phase + rate);
        }
        if (haveTempo) outputBpm = Rate * 60.0f / period;
        const bool settled = haveTempo && float(n - anchorAt) >= SettleSeconds * Rate;
        if (quietSeconds > 0.8f) salienceSmooth *= expf(-seconds / 0.4f);

        Output out;
        out.bpm = settled ? outputBpm : 0.0f;
        out.phase = phase;
        out.beatCount = beatCount;
        out.confidence = fminf(1.0f, fmaxf(0.0f, salienceSmooth / ConfidenceSalience));
        out.active = quietSeconds < 1.2f;
        if (!out.active || out.confidence < 0.30f) {
            lockHeld = false;
        } else if (out.confidence >= 0.45f) {
            lockHeld = true;
        }
        out.locked = out.active && settled && lockHeld;
        out.beat = beat;
        return out;
    }

    // Host replay diagnostics.
    float salience() const { return salienceSmooth; }
    float kickConcentration() const { return concentration; }
    float kickPhase() const { return kickPhaseNow; }

  private:
    static constexpr float Rate = 31250.0f / 256.0f;        // Hops per second.
    static constexpr float Compress = 1.0e4f;               // log(1 + C x) band compression.
    static constexpr unsigned MinBpm = 60;
    static constexpr unsigned MaxBpm = 180;
    static constexpr unsigned Candidates = MaxBpm - MinBpm + 1; // 1 BPM steps.
    static constexpr unsigned MeanSamples = 122;            // 1 s running mean.
    static constexpr unsigned MaxLag = 491;                 // 4 x the 60 BPM period, +2.
    static constexpr unsigned XRing = 512;                  // >= MaxLag + 1.
    static constexpr unsigned ScoreRing = 256;              // >= 2 x the 60 BPM period.
    static constexpr unsigned FutureMax = 192;              // >= 1.5 x the 60 BPM period.
    static constexpr unsigned TempoEvery = 61;              // Hops between tempo updates (0.5 s).
    static constexpr int StepRadius = 8;                    // Tempo transition support (4 sd).
    static constexpr float StepSd = 2.0f;                   // BPM per update (sd).

    bool initialized = false;
    bool started = false;
    float previousLog[16];
    float meanRing[2][MeanSamples];
    float meanSum[2];
    float xRing[XRing];          // Mean-removed tempo onset strength.
    float xMean;
    float acf[MaxLag + 1];       // Running autocorrelation.
    float score[ScoreRing];      // Cumulative beat score.
    float weights[ScoreRing];    // Log-Gaussian window for the current period.
    float weightsFor;
    float future[FutureMax];
    float posterior[Candidates];
    float scratch[Candidates];
    float prior[Candidates];
    float column[Candidates];    // Transition normalization per source tempo.
    float kernel[2 * StepRadius + 1];
    float acfDecay;
    float arbiterKeep;
    uint32_t n;                  // Hops pushed.
    uint32_t nextTempo;
    uint32_t lastBeat;
    uint32_t predicted;
    uint32_t predictAt;
    bool haveBeat;
    bool havePrediction;
    bool havePredictAt;
    bool haveTempo;
    bool lockHeld;
    bool quietReset;
    float period;                // Samples per beat.
    float salienceSmooth;
    float quietSeconds;
    float phase;
    uint32_t beatCount;
    float outputBpm;
    float anchorBpm;             // Last settled tempo candidate ...
    uint32_t anchorAt;           // ... and when it was adopted.
    // Kick-phase arbiter: decaying phasor of kick rises at our beat phase.
    float arbiterReal, arbiterImaginary, arbiterWeight, evidenceSeconds;
    float concentration, kickPhaseNow;

    static float lagFor(unsigned candidate) {
        return Rate * 60.0f / float(MinBpm + candidate);
    }

    float window(int back) {
        if (weightsFor != period) {
            const int hi = int(lroundf(2.0f * period));
            for (int b = 1; b <= hi && b < int(ScoreRing); ++b) {
                const float x = Tightness * logf(float(b) / period);
                weights[b] = expf(-0.5f * x * x);
            }
            weightsFor = period;
        }
        return weights[back];
    }

    void arbitrate(float rise) {
        const float keep = arbiterKeep;
        const float beatPhase = haveBeat ? float(n - lastBeat) / period : 0.0f;
        const float angle = 6.28318530718f * beatPhase;
        arbiterReal = arbiterReal * keep + rise * cosf(angle);
        arbiterImaginary = arbiterImaginary * keep + rise * sinf(angle);
        arbiterWeight = arbiterWeight * keep + rise;
        evidenceSeconds += 1.0f / Rate;
        concentration = sqrtf(arbiterReal * arbiterReal + arbiterImaginary * arbiterImaginary) /
                        fmaxf(arbiterWeight, 1.0e-9f);
        kickPhaseNow = atan2f(arbiterImaginary, arbiterReal) / 6.28318530718f;
    }

    // The grid moved by `fraction` of a beat: keep the evidence relative to it.
    void rotate(float fraction) {
        const float angle = -6.28318530718f * fraction;
        const float c = cosf(angle), s = sinf(angle);
        const float real = arbiterReal * c - arbiterImaginary * s;
        arbiterImaginary = arbiterReal * s + arbiterImaginary * c;
        arbiterReal = real;
    }

    bool push(float tempoValue, float beatValue) {
        const float T = period;
        // Adaptive threshold: subtract the 1 s running mean, clip at zero.
        const unsigned slot = n % MeanSamples;
        meanSum[0] += tempoValue - meanRing[0][slot];
        meanRing[0][slot] = tempoValue;
        meanSum[1] += beatValue - meanRing[1][slot];
        meanRing[1][slot] = beatValue;
        const float onsetTempo = fmaxf(0.0f, tempoValue - meanSum[0] / MeanSamples);
        const float onsetBeat = fmaxf(0.0f, beatValue - meanSum[1] / MeanSamples);

        // Running autocorrelation of the mean-removed tempo onset strength.
        xMean += (onsetTempo - xMean) / (2.0f * Rate);
        const float x = onsetTempo - xMean;
        xRing[n % XRing] = x;
        if (n >= MaxLag) {
            const float decay = acfDecay;
            for (unsigned lag = 0; lag <= MaxLag; ++lag) {
                acf[lag] = acf[lag] * decay + x * xRing[(n - lag) % XRing];
            }
        }

        // Cumulative beat score.
        const int lo = int(lroundf(T / 2.0f));
        const int hi = int(lroundf(2.0f * T));
        window(lo); // Refresh the weights once, not per step.
        float best = 0.0f;
        for (int back = lo; back <= hi; ++back) {
            if (uint32_t(back) > n) break;
            const float c = score[(n - back) % ScoreRing] * weights[back];
            if (c > best) best = c;
        }
        const float value = (1.0f - Alpha) * onsetBeat + Alpha * best;
        score[n % ScoreRing] = value < 1.0e-20f ? 0.0f : value; // No denormals in silence.
        ++n;

        if (n >= nextTempo) {
            nextTempo = n + TempoEvery;
            updateTempo();
        }

        bool beat = false;
        if (havePrediction && n >= predicted) {
            if (haveBeat) rotate((float(n - lastBeat) - T) / T);
            beat = true;
            lastBeat = n;
            haveBeat = true;
            havePrediction = false;
            predictAt = n + uint32_t(lroundf(T / 2.0f));
            havePredictAt = true;
        }
        if (!havePredictAt) {
            predictAt = n + uint32_t(lroundf(T / 2.0f));
            havePredictAt = true;
        }
        if (n >= predictAt && !havePrediction) predict();
        return beat;
    }

    float acfAt(float q, float inverse) const {
        const unsigned i = unsigned(q);
        const float f = q - float(i);
        return fmaxf(0.0f, ((1.0f - f) * acf[i] + f * acf[i + 1]) * inverse);
    }

    void updateTempo() {
        if (float(n) < 3.0f * Rate || acf[0] <= 0.0f) return;
        const float inverse = 1.0f / acf[0];
        float bestObservation = 0.0f;
        unsigned bestCandidate = 0;
        for (unsigned j = 0; j < Candidates; ++j) {
            const float lag = lagFor(j);
            float comb = 0.0f;
            for (unsigned k = 1; k <= 4; ++k) {
                const float q = lag * k;
                if (q + 1.0f >= float(MaxLag + 1)) break;
                comb += acfAt(q, inverse) / float(k);
            }
            comb += HalfWeight * acfAt(lag * 0.5f, inverse);
            scratch[j] = comb * prior[j];
            if (scratch[j] > bestObservation) {
                bestObservation = scratch[j];
                bestCandidate = j;
            }
        }
        if (bestObservation <= 0.0f) return;
        const float salience = acfAt(lagFor(bestCandidate), inverse);
        salienceSmooth += 0.25f * (salience - salienceSmooth); // ~2 s at 0.5 s updates.

        // Tempo path: diffuse the posterior (column-normalized Gaussian
        // steps), then weigh by the normalized observation.
        float next[Candidates];
        for (unsigned i = 0; i < Candidates; ++i) next[i] = 0.0f;
        for (int j = 0; j < int(Candidates); ++j) {
            const float share = posterior[j] / column[j];
            for (int d = -StepRadius; d <= StepRadius; ++d) {
                const int i = j + d;
                if (i >= 0 && i < int(Candidates)) next[i] += share * kernel[d + StepRadius];
            }
        }
        float total = 0.0f;
        unsigned best = 0;
        for (unsigned i = 0; i < Candidates; ++i) {
            next[i] = (1.0f - TempoJump) * next[i] + TempoJump / Candidates;
            next[i] *= scratch[i] / bestObservation;
            total += next[i];
        }
        if (total <= 0.0f) return;
        for (unsigned i = 0; i < Candidates; ++i) {
            posterior[i] = fmaxf(1.0e-20f, next[i] / total); // Stays a normal float.
            if (posterior[i] > posterior[best]) best = i;
        }
        period = lagFor(best);
        haveTempo = true;
        const float bpm = float(MinBpm + best);
        if (fabsf(bpm - anchorBpm) > anchorBpm * 0.04f) {
            anchorBpm = bpm;
            anchorAt = n;
        }
    }

    // Project the score forward (no new onsets) and place the next beat at
    // its best point near one period after the last beat.
    //
    // This runs once per beat and costs (1.5 x period)^2 steps: ~14,000 at
    // 93 BPM, the worst hop of slow songs (live 2026-12-04: Still D.R.E.
    // over the 8,192 us hop budget on 66% of lines). The loop is split where
    // it moves from the forecast to the score history, so neither half
    // branches per step; the result is bit-identical to the one loop.
    void predict() {
        const float T = period;
        const int count = int(lroundf(T * 1.5f));
        const int lo = int(lroundf(T / 2.0f));
        const int hi = int(lroundf(2.0f * T));
        window(lo); // Refresh the weights once, not per step.
        const float *w = weights;
        const int steps = count < int(FutureMax) ? count : int(FutureMax);
        for (int f = 0; f < steps; ++f) {
            float best = 0.0f;
            // back <= f: the forecast so far.
            const int split = f < hi ? f : hi;
            for (int back = lo; back <= split; ++back) {
                const float c = future[f - back] * w[back];
                if (c > best) best = c;
            }
            // back > f: the score history, back - f hops ago (none before n).
            int last = hi;
            if (int64_t(last) - f > int64_t(n)) last = int(int64_t(n) + f);
            for (int back = (f + 1 > lo ? f + 1 : lo); back <= last; ++back) {
                const float c = score[(n - uint32_t(back - f)) % ScoreRing] * w[back];
                if (c > best) best = c;
            }
            future[f] = Alpha * best;
        }
        float target = haveBeat ? T - float(n - lastBeat) : T / 2.0f;
        float width = PredictWidth;
        if (haveBeat && evidenceSeconds >= 4.0f && concentration > ArbiterConcentration) {
            // Kicks land consistently off our grid: aim at the kicks.
            target += kickPhaseNow * T;
            if (target < 1.0f) target += T;
            width = ArbiterWidth;
        }
        int best = 0;
        float bestValue = -1.0f;
        const float sd = T * width;
        for (int f = 0; f < count && f < int(FutureMax); ++f) {
            const float z = (float(f) - target) / sd;
            const float value = future[f] * expf(-0.5f * z * z);
            if (value > bestValue) {
                bestValue = value;
                best = f;
            }
        }
        predicted = n + uint32_t(best < 1 ? 1 : best);
        havePrediction = true;
        havePredictAt = false;
    }
};
