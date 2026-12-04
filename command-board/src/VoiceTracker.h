#pragma once

#include "AudioAnalysis.h"
#include <math.h>
#include <stdint.h>

// Is someone singing or speaking, and when do syllables start (try set,
// owner 2026-12-04)?
//
// VOICE, 0..1: a logistic model over eleven cues from the board's own FFT
// (61 Hz positions, the NEW input correction applied per display band),
// fitted on 12 songs against Demucs vocal stems (voice present = vocals
// within 12 dB of the accompaniment). Every smoother is a one-pole average,
// so the board matches the host prototype hop for hop. Cues, with the
// weights' sign (+ = voice):
//   harmonicity (+)     harmonic peaks 3-8 positions apart in 300-3000 Hz:
//                       the fine spectral structure correlates with itself
//                       one harmonic spacing over
//   fine flux (+)       those harmonics moving hop to hop (pitch glides)
//   tonality (+)        1 - spectral flatness, 300-3000 Hz
//   sibilance swing (+) the 4-8 kHz level's 1-5 Hz rise and fall
//   vowel-sibilant (-)  vowel and s/t bursts move together: drums, not words
//   bar repetition (-)  the vowel-band envelope repeats one bar later: a loop
//   plus small terms: the vowel and bass bands' swing, band balances.
// Replay vs the stems (2026-12-04): AUC 0.80 pooled; 4 held-out songs 0.61-0.80
// (Fire Audio's old mid-band swing: 0.52, chance). Weak on rock: guitar is
// pitched and glides like a voice (Levee, Stairway: half the guitar passages read
// as voice).
//
// SYLLABLE: a rise of the 300-3000 Hz level (15 ms over 120 ms followers)
// that peaks above its recent mean + 1 spread, while voice > 0.5, at most one
// per 0.15 s; reported one hop (8 ms) after its peak. Replay vs the stems'
// onsets within 70 ms: F 0.34; about 52 a minute in passages without voice
// (159 without the voice gate).
//
// About 1.4 KB: allocate once on the heap on the command board.
// Prototype: scratch `voice/vm.py`, `voice/syll2.py`; model weights below.
class VoiceTracker {
  public:
    static constexpr unsigned Cues = 11;
    struct Settings {
        float outputSeconds = 0.3f;     // Smoothing of the published voice.
        float syllableGate = 0.5f;      // Voice above this lets syllables through.
        float syllableSpread = 1.0f;    // Peak must exceed mean + this many spreads.
        float syllableRefractory = 0.15f;
    };
    struct Result {
        float voice = 0.0f;   // 0..1, smoothed.
        bool syllable = false; // A syllable peaked one hop ago.
        float cue[Cues] = {};  // Debug: the model's inputs this hop.
    };
    Settings settings;

    void reset() {
        const Settings keep = settings;
        *this = VoiceTracker();
        settings = keep;
    }

    // magnitudes: the FFT's 256 positive-frequency magnitudes this hop.
    // bandGain: per display band input correction (nullptr = none).
    // bpm: the published tempo (0 when unknown).
    Result process(const float *magnitudes, const float *bandGain, float bpm) {
        // Power per FFT position, with the band's correction.
        float power[LastBin + 1];
        for (unsigned band = 0; band < 16; ++band) {
            const float gain = bandGain ? bandGain[band] : 1.0f;
            for (unsigned slot = AudioAnalysis::BandEdges[band];
                 slot < AudioAnalysis::BandEdges[band + 1] && slot <= LastBin; ++slot) {
                const float m = magnitudes[slot] * gain;
                power[slot] = m * m;
            }
        }
        const float low = db(sum(power, 1, 5)), vowel1 = db(sum(power, 5, 14)), vowel2 = db(sum(power, 14, 50));
        const float vowel = db(sum(power, 5, 50)), sibilant = db(sum(power, 66, 132));

        Result result;
        float *c = result.cue;
        c[0] = swing(vowel, vowelSwing);
        c[1] = swing(sibilant, sibilantSwing);
        c[2] = swing(low, lowSwing);

        // Fine structure of the log spectrum, positions 5-49: log power minus
        // its 7-position average (positions 3-63; zeros outside, as the host's
        // numpy 'same' convolution).
        float logPower[FineSpan];
        for (unsigned i = 0; i < FineSpan; ++i) logPower[i] = logf(power[FineFirst + i] + 1e-12f);
        float fine[FineCount];
        float fineMean = 0.0f;
        for (unsigned j = 0; j < FineCount; ++j) {
            const int center = int(j) + 2;
            float s = 0.0f;
            for (int k = center - 3; k <= center + 3; ++k)
                if (k >= 0 && k < int(FineSpan)) s += logPower[k];
            fine[j] = logPower[center] - s / 7.0f;
            fineMean += fine[j];
        }
        fineMean /= float(FineCount);
        float centered[FineCount];
        float energy = 1e-9f;
        for (unsigned j = 0; j < FineCount; ++j) {
            centered[j] = fine[j] - fineMean;
            energy += centered[j] * centered[j];
        }
        float bestLag = -1e30f;
        for (unsigned lag = 3; lag <= 8; ++lag) {
            float s = 0.0f;
            for (unsigned j = 0; j + lag < FineCount; ++j) s += centered[j] * centered[j + lag];
            bestLag = fmaxf(bestLag, s / energy);
        }
        c[3] = harmonic.update(bestLag, CueA);
        float flux = 0.0f;
        if (hops >= 2) {
            for (unsigned j = 0; j < FineCount; ++j) flux += fabsf(fine[j] - fineHistory[1][j]);
            flux /= float(FineCount);
        }
        for (unsigned j = 0; j < FineCount; ++j) {
            fineHistory[1][j] = fineHistory[0][j];
            fineHistory[0][j] = fine[j];
        }
        c[4] = fineFlux.update(flux, CueA);

        // Tonality, positions 5-49.
        float logSum = 0.0f, linear = 0.0f;
        for (unsigned slot = 5; slot < 50; ++slot) {
            logSum += logf(power[slot] + 1e-20f);
            linear += power[slot];
        }
        c[5] = tonal.update(1.0f - expf(logSum / 45.0f) / (linear / 45.0f + 1e-20f), CueA);
        c[6] = balanceV2V1.update(vowel2 - vowel1, BalanceA);
        c[7] = balanceSV.update(sibilant - vowel, BalanceA);
        c[8] = balanceVL.update(vowel - low, BalanceA);

        // Vowel and sibilant levels moving together (drums) or apart (words).
        const float dVowel = hops ? vowel - lastVowel : 0.0f;
        const float dSibilant = hops ? sibilant - lastSibilant : 0.0f;
        lastVowel = vowel;
        lastSibilant = sibilant;
        const float a = slopeVowel.update(dVowel, SlopeA), b = slopeSibilant.update(dSibilant, SlopeA);
        const float ab = together.update(a * b, CueA), aa = vowelPower.update(a * a, CueA),
                    bb = sibilantPower.update(b * b, CueA);
        c[9] = ab / sqrtf(aa * bb + 1e-12f);

        // Bar repetition: the vowel envelope in 33 ms blocks, last 2 s against
        // the 2 s one bar (4 beats) earlier.
        const float envelope = vowelEnvelope.update(vowel, SlopeA);
        if (hops % 4 == 3) {
            const uint32_t block = hops / 4;
            blocks[block % RingBlocks] = envelope;
            repetition = 0.0f;
            if (bpm >= 40.0f && block >= RepeatBlocks) {
                const long lag = lroundf(4.0f * 60.0f / bpm / (4.0f * HopSeconds));
                if (long(block) - long(RepeatBlocks) - lag + 1 >= 0 && lag + RepeatBlocks <= RingBlocks) {
                    float mx = 0.0f, my = 0.0f;
                    for (unsigned i = 0; i < RepeatBlocks; ++i) {
                        mx += blocks[(block - i) % RingBlocks];
                        my += blocks[(block - i - uint32_t(lag)) % RingBlocks];
                    }
                    mx /= float(RepeatBlocks);
                    my /= float(RepeatBlocks);
                    float xy = 0.0f, xx = 0.0f, yy = 0.0f;
                    for (unsigned i = 0; i < RepeatBlocks; ++i) {
                        const float x = blocks[(block - i) % RingBlocks] - mx;
                        const float y = blocks[(block - i - uint32_t(lag)) % RingBlocks] - my;
                        xy += x * y;
                        xx += x * x;
                        yy += y * y;
                    }
                    repetition = xy / sqrtf(xx * yy + 1e-9f);
                }
            }
        }
        c[10] = hops >= 3 ? repetition : 0.0f;

        // Fitted 2026-12-04 (scratch voice/model.json): z = sum(w * cue) + bias.
        static const float weights[Cues] = {-0.25293f, 0.55738f, -0.00814f, 13.06845f, 11.37070f, 5.13793f,
                                            0.04444f,  0.06755f, 0.04430f,  -1.64507f, -1.15835f};
        float z = -19.291449f;
        for (unsigned i = 0; i < Cues; ++i) z += weights[i] * c[i];
        const float probability = 1.0f / (1.0f + expf(-z));
        result.voice = output.update(probability, alpha(settings.outputSeconds));

        // Syllables: judge the previous hop once this hop's rise is known.
        const float rise = fmaxf(0.0f, syllableFast.update(vowel, alpha(0.015f)) - syllableSlow.update(vowel, alpha(0.12f)));
        const float mean = riseMean.update(rise, alpha(1.0f));
        const float spread = sqrtf(riseSpread.update((rise - mean) * (rise - mean), alpha(1.0f)));
        if (hops >= 2 && previousRise > previousThreshold && previousRise >= olderRise && previousRise > rise &&
            previousVoice > settings.syllableGate &&
            (!anySyllable || float(hops - 1 - lastSyllableHop) * HopSeconds >= settings.syllableRefractory)) {
            result.syllable = true;
            lastSyllableHop = hops - 1;
            anySyllable = true;
        }
        olderRise = previousRise;
        previousRise = rise;
        previousThreshold = mean + settings.syllableSpread * spread;
        previousVoice = result.voice;
        ++hops;
        return result;
    }

  private:
    static constexpr float HopSeconds = AudioAnalysis::HopSeconds;
    static constexpr unsigned LastBin = 131;
    static constexpr unsigned FineFirst = 3, FineSpan = 61, FineCount = 45; // Positions 3-63; fine 5-49.
    static constexpr unsigned RingBlocks = 256, RepeatBlocks = 60;

    static float alpha(float seconds) { return fminf(1.0f, HopSeconds / seconds); }
    static constexpr float CueA = HopSeconds / 0.25f;
    static constexpr float BalanceA = HopSeconds / 0.5f;
    static constexpr float SlopeA = HopSeconds / 0.03f;

    // One-pole average that starts at its first input (as scipy lfilter with zi).
    struct Average {
        float value = 0.0f;
        bool started = false;
        float update(float x, float a) {
            if (!started) {
                value = x;
                started = true;
            } else {
                value += (x - value) * a;
            }
            return value;
        }
    };
    struct Swing {
        Average fast, slow, size;
    };

    static float sum(const float *p, unsigned first, unsigned end) {
        float s = 0.0f;
        for (unsigned i = first; i < end; ++i) s += p[i];
        return s;
    }
    static float db(float p) { return 10.0f * log10f(p + 1e-12f); }
    // 1-5 Hz rise and fall of a level in dB.
    static float swing(float level, Swing &s) {
        const float difference = s.fast.update(level, HopSeconds / 0.04f) - s.slow.update(level, HopSeconds / 0.2f);
        return s.size.update(fabsf(difference), CueA);
    }

    uint32_t hops = 0;
    Swing vowelSwing, sibilantSwing, lowSwing;
    Average harmonic, fineFlux, tonal, balanceV2V1, balanceSV, balanceVL;
    Average slopeVowel, slopeSibilant, together, vowelPower, sibilantPower, vowelEnvelope;
    float lastVowel = 0.0f, lastSibilant = 0.0f;
    float fineHistory[2][FineCount] = {};
    float blocks[RingBlocks] = {};
    float repetition = 0.0f;
    Average output;
    Average syllableFast, syllableSlow, riseMean, riseSpread;
    float previousRise = 0.0f, olderRise = 0.0f, previousThreshold = 0.0f, previousVoice = 0.0f;
    uint32_t lastSyllableHop = 0;
    bool anySyllable = false;
};
