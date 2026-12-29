#include "AudioDebug.h"
#include "AudioAnalysis.h"
#include "AudioTuning.h"
#include "BoardConfig.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>

bool AudioDebug::enabled = true;

namespace {
    constexpr uint32_t SUMMARY_MS = 500;
    constexpr uint32_t SLOTS_MS = 1000;
    char queued[1024];
    size_t queuedLength = 0;
    size_t sentLength = 0;
    uint32_t lastSummary = 0;
    uint32_t lastSlots = 0;

    // Append one formatted piece. A piece that does not fit is left out whole.
    bool append(const char *format, ...) {
        const size_t room = sizeof(queued) - queuedLength;
        va_list arguments;
        va_start(arguments, format);
        const int n = vsnprintf(queued + queuedLength, room, format, arguments);
        va_end(arguments);
        if (n <= 0 || size_t(n) >= room) {
            return false;
        }
        queuedLength += size_t(n);
        return true;
    }

    // One channel as captured, to check wiring and sample layout.
    void appendSlot(const int32_t *words, size_t frames, size_t stride, size_t slot) {
        int32_t lo = INT32_MAX;
        int32_t hi = INT32_MIN;
        double sum = 0.0;
        double squares = 0.0;
        size_t badPadding = 0;
        for (size_t i = 0; i < frames; ++i) {
            const int32_t word = words[i * stride + slot];
            const int32_t sample = word >> 8;
            lo = min(lo, sample);
            hi = max(hi, sample);
            sum += sample;
            squares += double(sample) * sample;
            if ((uint32_t(word) & 0xffu) != 0) {
                ++badPadding;
            }
        }
        const double mean = sum / frames;
        const double rms = sqrt(max(0.0, squares / frames - mean * mean));
        append("slot%u signed24=[%ld %ld %ld %ld] min=%ld max=%ld AC_RMS=%.1f pad!=0:%u/%u\r\n",
               unsigned(slot), long(words[slot] >> 8), long(words[stride + slot] >> 8),
               long(words[2 * stride + slot] >> 8), long(words[3 * stride + slot] >> 8), long(lo),
               long(hi), rms, unsigned(badPadding), unsigned(frames));
    }
}

void AudioDebug::service() {
    if (sentLength >= queuedLength) {
        return;
    }
    const int space = Serial.availableForWrite();
    if (space <= 0) {
        return;
    }
    size_t chunk = min(size_t(space), queuedLength - sentLength);
    chunk = min(chunk, size_t(128));
    sentLength += Serial.write(reinterpret_cast<uint8_t *>(queued + sentLength), chunk);
}

void AudioDebug::clear() {
    if (sentLength > 0 && sentLength < queuedLength) {
        Serial.println("");
    }
    sentLength = 0;
    queuedLength = 0;
}

bool AudioDebug::due() {
    return COMMAND_AUDIO_DEBUG && enabled && sentLength >= queuedLength &&
           uint32_t(millis() - lastSummary) >= SUMMARY_MS;
}

void AudioDebug::queue(const Report &r) {
    const uint32_t now = millis();
    const AudioPayload &audio = r.audio;
    lastSummary = now;
    queuedLength = 0;
    sentLength = 0;

    bool complete = append(
        "%s: InRMS=%.7f Gain=%.3f Sens=%.2f EQ=%d AGC=%+.1fdB VIn=%.1f VRaw=%u VSm=%u VAvg=%u Beats=%lu "
        "BassRMS=%.5f Attacks=%lu BPM=%.1f Phase=%u Conf=%u Flags=%u Bins:[",
        CubinaWire::modeName(CubinaWire::Mode(audio.mode)), double(r.inputRms), double(r.sourceGain),
        double(uiMasterSensitivity), int((audio.tempoFlags & CubinaWire::SPECTRUM_CORRECTED) != 0),
        double(r.agcDb), double(r.inputLevel), unsigned(audio.volumeRaw), unsigned(audio.volumeSm),
        unsigned(audio.sampleAvg), (unsigned long)r.beatCount, double(r.bassRms),
        (unsigned long)audio.attackCount, double(audio.tempoBpm100) / 100.0, unsigned(audio.tempoPhase),
        unsigned(audio.tempoConfidence), unsigned(audio.tempoFlags));
    for (size_t i = 0; complete && i < 16; ++i) {
        complete = append(i == 15 ? "%u]\r\n" : "%u ", unsigned(audio.fftResult[i]));
    }
    if (!complete) {
        queuedLength = 0;
        return;
    }

    // Work: the worst hop since the previous line; WorkMax: since the input started.
    const uint32_t healthMs = uint32_t(millis() - r.health.startedMs);
    const unsigned samplesPerSecond =
        healthMs ? unsigned(uint64_t(r.health.hops) * AudioAnalysis::HopSamples * 1000 / healthMs) : 0;
    append("Health: samples/s=%u WorkMax=%luus readErrors=%lu Work=%luus\r\n", samplesPerSecond,
           (unsigned long)r.health.maxWorkUs, (unsigned long)r.health.readErrors,
           (unsigned long)r.health.windowWorkUs);

    // The switches and what this hop sends, so a live capture can be checked
    // against replay whatever card the cube shows.
    // Ms: board time of this hop. Pair, Phrase: position/confidence (255 unknown).
    append("Try: pair=%s phrase=%s voice=%s drops=%s Ms=%lu Pair=%u/%u Phrase=%u/%u "
           "Voice=%u Syl=%u Drops=%u\r\n",
           uiPairNew ? "new" : "old", uiPhrase ? "on" : "off", uiVoice ? "on" : "off",
           uiSections ? "on" : "off", (unsigned long)now, unsigned(audio.beatInPair),
           unsigned(audio.pairConfidence), unsigned(audio.beatInPhrase), unsigned(audio.phraseConfidence),
           unsigned(audio.voice), unsigned(audio.syllableCount), unsigned(audio.sectionCount));

    if (COMMAND_AUDIO_SLOT_DEBUG && uint32_t(now - lastSlots) >= SLOTS_MS) {
        lastSlots = now;
        for (size_t slot = 0; slot < r.channels; ++slot) {
            appendSlot(r.words, r.frames, r.channels, slot);
        }
    }
}
