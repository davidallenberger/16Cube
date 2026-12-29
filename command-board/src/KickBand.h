#pragma once
#include <Arduino.h>
#include "AudioAnalysis.h"

// RBJ/W3C lowpass and highpass biquads, Q=1/sqrt(2), transposed direct form II.
struct BassBiquad {
    float b0 = 0;
    float b1 = 0;
    float b2 = 0;
    float a1 = 0;
    float a2 = 0;
    float z1 = 0;
    float z2 = 0;
    void configure(float fs, float hz, bool highpass) {
        const float w = 6.283185307179586f * hz / fs;
        const float c = cosf(w);
        const float alpha = sinf(w) / (2.0f * 0.70710678118f);
        const float invA0 = 1.0f / (1.0f + alpha);
        const float numerator = highpass ? (1.0f + c) : (1.0f - c);
        b0 = 0.5f * numerator * invA0;
        b2 = b0;
        b1 = (highpass ? -numerator : numerator) * invA0;
        a1 = -2.0f * c * invA0;
        a2 = (1.0f - alpha) * invA0;
        z1 = 0.0f;
        z2 = 0.0f;
    }
    float process(float x) {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

// Band-limited power (fast and recent) of one channel. Its rises feed the
// beat clock's kick-phase arbiter.
class BassKickDetector {
  public:
    void begin(float fs, float lowHz, float highHz) {
        sampleRate = fs;
        highpass.configure(fs, lowHz, true);
        lowpass.configure(fs, highHz, false);
        lastRisePower = 0.0f;
        fastAlpha = 1.0f - expf(-1.0f / (fs * 0.020f));
        slowAlpha = 1.0f - expf(-1.0f / (fs * 0.350f));
        fastPower = 0.0f;
        slowPower = 0.0f;
        samplesSeen = 0;
    }

    // Feed continuous normalized samples before per-block mean removal or FFT.
    void processSample(float sample) {
        const float y = lowpass.process(highpass.process(sample));
        const float power = y * y;
        fastPower += fastAlpha * (power - fastPower);
        slowPower += slowAlpha * (power - slowPower);
        ++samplesSeen;
    }

    // Fast (20 ms) band RMS, for the debug line.
    float rms() const { return sqrtf(max(0.0f, fastPower)); }

    // Power rise since the previous call, relative to recent power (0 when
    // steady or falling). Feeds the beat clock's kick-phase arbiter; it does
    // not emit kicks and has no lockout.
    float takeRise(float minRms) {
        const float floorRms = max(0.0000001f, minRms);
        const float reference = max(slowPower, floorRms * floorRms);
        const float rise = max(0.0f, fastPower - lastRisePower) / reference;
        lastRisePower = fastPower;
        return samplesSeen < (uint64_t)(sampleRate * 0.5f) ? 0.0f : min(rise, 50.0f);
    }

  private:
    float lastRisePower = 0.0f;
    BassBiquad highpass, lowpass;
    float sampleRate = AudioAnalysis::SampleRate;
    float fastAlpha = 0.0f;
    float slowAlpha = 0.0f;
    float fastPower = 0.0f;
    float slowPower = 0.0f;
    uint64_t samplesSeen = 0;
};
