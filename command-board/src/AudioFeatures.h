#pragma once

#include <math.h>
#include <stdint.h>

#include "AudioAnalysis.h"
#include "HitDetector.h"

// Song (section) intensity and per-group presence (2026-11-29).
//
// Both are measured BEFORE the AGC. The AGC lifts quiet breakdowns until
// they look as bright as drops; these values keep the difference.
//
// INTENSITY, 0..1: "how big is this part of the song". Four parts, each
// compared with this song's own memory (0.5 = at the memory):
//   1. Level: short pre-AGC loudness in dB.
//   2. Low share: the low group's share of the spectrum (kicks and bass
//      continuing). A share does not change with volume.
//   3. Onset density: published low+mid hits per second (log2). High-group
//      hits are left out: at 10 dB less input the ADC noise floor removes
//      most of them (In My Place 321 -> 87/min), which would look like a
//      breakdown.
//   4. Fullness: soft count of the 16 bands holding their usual share.
// Each memory is an asymmetric average (rises with `riseSeconds`, falls with
// `fallSeconds`), so it leans toward the song's big parts: a drop reads near
// `offset`, a breakdown well below, and a second drop comes back to the
// same place. Level has a small weight on purpose: turning the phone down
// 10 dB must move intensity less than a breakdown does (replay: about 0.15
// vs 0.5-0.7). The weighted mix is stretched by `gain`, bounded to 0..1 and
// smoothed (`responseSeconds`: 90% of a section change in about 3-10 s).
//
// PRESENCE, 0..1 per group (low 0-3, mid 4-10, high 11-15, as HitGroups):
// how much sustained, pitched sound the group holds (pads, vocals, chords,
// bass lines high; drums low). Two cues, blended per group (`tonalWeight`):
//   1. Sustain: the group's power in 8 blocks over `floorSeconds`; the 3rd
//      quietest block against their average. Drums decay between hits;
//      pads stay. A low rank, not the minimum, so EDM side-chain ducking
//      does not read as "no pad".
//   2. Tonality: 1 - spectral flatness over the group's FFT slots (see
//      groupTonality). Not used for low (only 4 slots).
// Mid matters most (the vocal/pad stand-in). Reference: librosa's
// harmonic/percussive split (see docs/history/AUDIO_ROUTINE_REVIEW.md).
//
// SILENCE (the input silence gate): values hold for `silenceHoldSeconds`,
// then fall to 0 within about 2 s; after `forgetSeconds` the memories
// restart for the next song.
//
// Fixed storage, no heap: about 0.5 KB (+ 0.1 KB settings). Call process() once per hop.
class AudioFeatures {
  public:
    static constexpr unsigned Bands = 16;
    static constexpr unsigned Groups = HitGroups::Count;
    static constexpr unsigned Parts = 4;
    static constexpr unsigned FloorBlocks = 8;

    struct Settings {
        // Intensity.
        float responseSeconds = 5.0f;  // Final smoothing.
        float riseSeconds = 45.0f;     // Memory time constant while a part is above it ...
        float fallSeconds = 90.0f;    // ... and below it: it leans toward the big parts.
        float shortSeconds = 1.5f;     // Window of each part's current value.
        float densitySeconds = 2.0f;   // Hit-rate window.
        float span[Parts] = {16.0f, 9.0f, 3.0f, 0.3f}; // Range of each part (units: see Part).
        float fullnessDb = 4.0f;       // A band counts 0 this far below its usual level
                                       // (relative to the median band's change).
        float fullnessTypical = 0.85f;  // Soft band count that reads as "usual" (0.5).
        float densityFloor = 0.5f;     // Hits/s added to rates (log guard).
        uint8_t densityGroups = 0x3;   // Hit groups counted (bit 0 low, 1 mid, 2 high).
        float weights[Parts] = {0.1f, 0.1f, 0.3f, 0.2f}; // Normalized when mixed.
        float gain = 2.5f;             // Stretch of the mix around a part-typical 0.5.
        float offset = 0.75f;           // Output when every part sits at its memory.
        float silenceHoldSeconds = 0.5f; // Silence shorter than this holds every value.
        float silenceSeconds = 0.6f;   // Then release to 0.
        float forgetSeconds = 5.0f;    // Silence that ends a song (memory restarts).
        // Presence.
        float floorSeconds = 0.5f;     // Floor/mean window (8 blocks of 62 ms).
        unsigned floorRank = 2;        // Floor = the 3rd quietest block (0 = quietest).
        float presenceLow = 0.0f;      // floor/mean that maps to 0 ...
        float presenceHigh = 1.0f;     // ... and to 1.
        float presenceSmoothSeconds = 0.5f;
        float tonalLow = 0.65f;        // Tonality (1 - spectral flatness) that maps to 0 ...
        float tonalHigh = 0.85f;       // ... and to 1.
        float tonalWeight[Groups] = {0.0f, 0.75f, 0.5f}; // Tonality's share of presence.
        // Constants above: automated replay sweeps 2026-11-29 on Levels,
        // Sandstorm and Lay Low; In My Place held out (see the review doc).
    };

    // Part order and units: level (dB), low share (dB), hit rate (log2 of
    // hits/s), fullness (fraction of the 16 bands).
    enum Part { Level = 0, LowShare, Density, Fullness };

    struct Values {
        float intensity = 0.0f;           // 0..1
        float presence[Groups] = {};      // 0..1, low/mid/high
        // Diagnostics (host replay).
        float part[Parts] = {};           // Each part, 0..1 (0.5 = at its memory).
        float target = 0.0f;              // Intensity before smoothing.
        float ratio[Groups] = {};         // Raw floor/mean per group.
        float tonality[Groups] = {};      // Raw tonality input per group.
        float levelRms = 0.0f;            // Input loudness this hop.
        bool audible = false;             // Input: the silence gate this hop.
    };

    Settings settings;

    void reset() {
        const Settings keep = settings;
        *this = AudioFeatures();
        settings = keep;
    }

    // Tonality per group from one FFT magnitude spectrum (slots as
    // AudioAnalysis::BandEdges): 1 - spectral flatness of the group's power
    // slots. Pitched sound (pads, vocals, chords) puts its power into a few
    // slots (near 1); drums and noise spread it evenly (lower). `bandGain`
    // (16, optional) evens out the input's tilt per band first.
    static void groupTonality(const float *magnitudes, const float *bandGain, float *out) {
        for (unsigned g = 0; g < Groups; ++g) {
            float sum = 0.0f, logSum = 0.0f;
            unsigned count = 0;
            for (unsigned band = HitGroups::First[g]; band <= HitGroups::Last[g]; ++band) {
                const float gain = bandGain ? bandGain[band] : 1.0f;
                for (unsigned slot = AudioAnalysis::BandEdges[band]; slot < AudioAnalysis::BandEdges[band + 1];
                     ++slot) {
                    const float m = magnitudes[slot] * gain;
                    const float p = m * m + 1.0e-20f;
                    sum += p;
                    logSum += fastLog2(p);
                    ++count;
                }
            }
            const float mean = sum / float(count);
            const float geometric = exp2f(logSum / float(count));
            out[g] = 1.0f - fminf(1.0f, geometric / mean);
        }
    }

    // bands: 16 linear band RMS. tonality: 3 values from groupTonality, or
    // nullptr (presence then uses only the sustain cue). levelRms: input
    // loudness before the AGC. audible: the silence gate (not the rhythm's
    // activity floor, which shuts quiet passages off at low volume).
    // hitGroups: HitDetector::Result::groups.
    const Values &process(const float *bands, const float *tonality, float levelRms, bool audible,
                          uint8_t hitGroups, float seconds) {
        const Settings &s = settings;
        values.levelRms = levelRms;
        values.audible = audible;
        for (unsigned g = 0; g < Groups; ++g) values.tonality[g] = tonality ? tonality[g] : 0.0f;
        if (!audible) {
            silentFor += seconds;
            if (silentFor < s.silenceHoldSeconds) return values;
            if (silentFor >= s.forgetSeconds) forget();
            if (!fading) {
                intensityBeforeSilence = values.intensity;
                fading = true;
            }
            values.intensity *= expf(-seconds / s.silenceSeconds);
            values.target = 0.0f;
            for (unsigned g = 0; g < Groups; ++g) {
                presenceSmooth[g] *= expf(-seconds / (0.5f * s.silenceSeconds));
                presenceTarget[g] = 0.0f;
                tonalSmooth[g] = 0.0f;
                values.presence[g] = presenceSmooth[g];
                values.ratio[g] = 0.0f;
            }
            return values;
        }
        silentFor = 0.0f;
        // Music resumes (2026-11-29, render-side section scale): a new song
        // starts at the typical value instead of rising from 0 over ~5-10 s,
        // and a short gap returns to where the song was. Otherwise every
        // song's opening and every pause would read as a breakdown.
        if (!started) values.intensity = s.offset;
        else if (fading) values.intensity = fmaxf(values.intensity, intensityBeforeSilence);
        fading = false;
        heard += seconds;
        const float keepShort = expf(-seconds / s.shortSeconds);
        const float keepDensity = expf(-seconds / s.densitySeconds);
        // Memories warm up: a new song is compared with what was heard so far.
        const float warm = fminf(1.0f, fmaxf(s.shortSeconds, heard) / s.fallSeconds);
        const float keepBand = expf(-seconds / (warm * 0.5f * (s.riseSeconds + s.fallSeconds)));

        float total = 0.0f, low = 0.0f;
        float groupPower[Groups] = {};
        for (unsigned b = 0; b < Bands; ++b) {
            const float p = bands[b] * bands[b];
            bandShort[b] = started ? bandShort[b] * keepShort + p * (1.0f - keepShort) : p;
            total += bandShort[b];
            if (b <= HitGroups::Last[0]) low += bandShort[b];
            for (unsigned g = 0; g < Groups; ++g) {
                if (b >= HitGroups::First[g] && b <= HitGroups::Last[g]) groupPower[g] += p;
            }
        }
        const float tiny = 1.0e-20f;
        const float power = levelRms * levelRms;
        levelShort = started ? levelShort * keepShort + power * (1.0f - keepShort) : power;
        const uint8_t counted = hitGroups & s.densityGroups;
        const unsigned hits = (counted & 1u) + ((counted >> 1) & 1u) + ((counted >> 2) & 1u);
        allRate = allRate * keepDensity + (float(hits) / seconds) * (1.0f - keepDensity);

        // Fullness: each band's level against its own memory, minus the
        // median of those changes. A volume change moves every band alike
        // (the median cancels it); a breakdown drops some bands far more.
        // (Shares of the total were tried first: when the bass leaves, every
        // other share jumps, and they then read "below usual" for minutes.)
        float change[Bands], sorted[Bands];
        for (unsigned b = 0; b < Bands; ++b) {
            const float bandDb = 10.0f * log10f(bandShort[b] + tiny);
            if (!started) bandMemory[b] = bandDb;
            bandMemory[b] = bandMemory[b] * keepBand + bandDb * (1.0f - keepBand);
            change[b] = bandDb - bandMemory[b];
            unsigned j = b;
            for (; j > 0 && sorted[j - 1] > change[b]; --j) sorted[j] = sorted[j - 1];
            sorted[j] = change[b];
        }
        const float median = 0.5f * (sorted[Bands / 2 - 1] + sorted[Bands / 2]);
        float full = 0.0f;
        for (unsigned b = 0; b < Bands; ++b) full += clamp01(1.0f + (change[b] - median) / s.fullnessDb);

        float x[Parts];
        x[Level] = 10.0f * log10f(levelShort + tiny);
        x[LowShare] = 10.0f * log10f((low + tiny) / (total + tiny));
        x[Density] = log2f(allRate + s.densityFloor);
        x[Fullness] = full / float(Bands);
        const float keepRise = expf(-seconds / (warm * s.riseSeconds));
        const float keepFall = expf(-seconds / (warm * s.fallSeconds));
        float mix = 0.0f, weight = 0.0f;
        for (unsigned i = 0; i < Parts; ++i) {
            // Fullness is already relative (each band against its own usual
            // share), so it is compared with a fixed typical count instead
            // of a second memory: two memories fight after a breakdown.
            if (i == Fullness) memory[i] = s.fullnessTypical;
            else if (!started) memory[i] = x[i];
            const float keep = x[i] > memory[i] ? keepRise : keepFall;
            if (i != Fullness) memory[i] = memory[i] * keep + x[i] * (1.0f - keep);
            values.part[i] = clamp01(0.5f + (x[i] - memory[i]) / s.span[i]);
            mix += s.weights[i] * values.part[i];
            weight += s.weights[i];
        }
        started = true;
        mix = weight > 0.0f ? mix / weight : 0.5f;
        values.target = clamp01(s.offset + s.gain * (mix - 0.5f));
        const float keepResponse = expf(-seconds / s.responseSeconds);
        values.intensity = values.intensity * keepResponse + values.target * (1.0f - keepResponse);

        // Presence: per group, mean power of each block (1/8 of the window),
        // then a low rank of the last 8 block means against their average.
        const float keepPresence = expf(-seconds / s.presenceSmoothSeconds);
        const float blockSeconds = s.floorSeconds / float(FloorBlocks);
        blockElapsed += seconds;
        ++blockHops;
        for (unsigned g = 0; g < Groups; ++g) blockSum[g] += groupPower[g];
        if (blockElapsed >= blockSeconds) {
            blockElapsed -= blockSeconds;
            if (blocksFilled < FloorBlocks) ++blocksFilled;
            const unsigned rank = s.floorRank < blocksFilled ? s.floorRank : blocksFilled - 1;
            for (unsigned g = 0; g < Groups; ++g) {
                blockMean[g][block] = blockSum[g] / float(blockHops);
                blockSum[g] = 0.0f;
                // Sort a copy (8 values) to read the rank; average them all.
                float sorted[FloorBlocks];
                float sum = 0.0f;
                for (unsigned k = 0; k < blocksFilled; ++k) {
                    float v = blockMean[g][k];
                    sum += v;
                    unsigned j = k;
                    for (; j > 0 && sorted[j - 1] > v; --j) sorted[j] = sorted[j - 1];
                    sorted[j] = v;
                }
                // Until a full window has been heard, the floor is not yet known.
                values.ratio[g] = blocksFilled == FloorBlocks
                    ? sorted[rank] / (sum / float(blocksFilled) + tiny) : 0.0f;
                presenceTarget[g] =
                    clamp01((values.ratio[g] - s.presenceLow) / (s.presenceHigh - s.presenceLow));
            }
            block = (block + 1) % FloorBlocks;
            blockHops = 0;
        }
        for (unsigned g = 0; g < Groups; ++g) {
            float target = presenceTarget[g];
            if (tonality) {
                tonalSmooth[g] = heard <= seconds ? tonality[g]
                    : tonalSmooth[g] * keepPresence + tonality[g] * (1.0f - keepPresence);
                const float tonal = clamp01((tonalSmooth[g] - s.tonalLow) / (s.tonalHigh - s.tonalLow));
                target += s.tonalWeight[g] * (tonal - target);
            }
            presenceSmooth[g] = presenceSmooth[g] * keepPresence + target * (1.0f - keepPresence);
            values.presence[g] = presenceSmooth[g];
        }
        return values;
    }

    const Values &latest() const { return values; }

  private:
        static float clamp01(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }
    // log2 to about 1e-4 (cubic on the mantissa): ~4x cheaper than log2f.
    static float fastLog2(float x) {
        int exponent;
        const float m = frexpf(x, &exponent);  // m in [0.5, 1)
        return ((1.23149591f * m - 4.11852516f) * m + 6.02197014f) * m - 3.13396450f + float(exponent);
    }

    void forget() {
        // Keep the decaying outputs; restart every memory for the next song.
        const Values keepValues = values;
        float keepPresence[Groups];
        for (unsigned g = 0; g < Groups; ++g) keepPresence[g] = presenceSmooth[g];
        reset();
        values = keepValues;
        for (unsigned g = 0; g < Groups; ++g) presenceSmooth[g] = keepPresence[g];
    }

    Values values;
    bool started = false;
    bool fading = false;
    float intensityBeforeSilence = 0.0f;
    float heard = 0.0f;
    float silentFor = 0.0f;
    float bandShort[Bands] = {};
    float bandMemory[Bands] = {};
    float levelShort = 0.0f;
    float allRate = 0.0f;
    float memory[Parts] = {};
    float blockSum[Groups] = {};
    float blockMean[Groups][FloorBlocks] = {};
    float presenceTarget[Groups] = {};
    float tonalSmooth[Groups] = {};
    float presenceSmooth[Groups] = {};
    float blockElapsed = 0.0f;
    unsigned block = 0;
    unsigned blockHops = 0;
    unsigned blocksFilled = 0;
};
