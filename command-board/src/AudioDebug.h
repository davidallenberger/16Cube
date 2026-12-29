#pragma once
#include <Arduino.h>
#include "SharedProtocol.h"

// Health counters belong only to the acquisition task. They report achieved
// throughput and worst processing time, not merely requested sample settings.
struct AudioHealth {
    uint32_t hops = 0;
    uint32_t readErrors = 0;
    uint32_t maxWorkUs = 0;
    uint32_t windowWorkUs = 0; // Worst hop since the last debug line (live checks).
    uint32_t startedMs = 0;
};

// The live audio readout on USB serial, twice a second. Never waits: text is
// queued and drained a little per loop, and skipped if USB is backed up.
// Acquisition task only. Switched off for good by COMMAND_AUDIO_DEBUG.
namespace AudioDebug {
    struct Report {
        const int32_t *words; // The hop as captured.
        size_t frames;
        size_t channels;
        const AudioPayload &audio;
        float sourceGain;
        float agcDb;
        float inputLevel; // Display volume before its 0..255 limit.
        float inputRms;
        float bassRms;
        uint32_t beatCount;
        const AudioHealth &health;
    };

    extern bool enabled; // Serial "debug on|off".
    bool due();          // Worth calling queue() now?
    void queue(const Report &report);
    void service(); // Every loop.
    // Drop the rest of the queued text so another message starts on its own line.
    void clear();
}
