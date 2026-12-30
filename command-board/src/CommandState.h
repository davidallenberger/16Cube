#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "SharedProtocol.h"
struct CommandSnapshot {
    CubinaWire::Mode mode = CubinaWire::Mode::Animation;
    uint32_t session = 0;
    uint32_t revision = 1;
    uint32_t capturedMs = 0;
    uint32_t beats = 0;
    bool ready = false;
    bool playbackHeld = false;
    CubinaWire::InputId input = CubinaWire::InputId::Unknown; // SoundInput.h
    bool inputMeasured = false;
    bool stepBack = false; // The latest revision step was "previous routine".
    AudioPayload audio = {};
    uint8_t depth[CubinaWire::DEPTH_BYTES] = {};
};
namespace CommandState {
    void begin();
    // Increments the demand revision, clears stale data. The input goes with it,
    // so that no packet has the new demand and the old input.
    void selectMode(CubinaWire::Mode mode, CubinaWire::InputId input, bool measured);
    // Request the next visual in the same mode, preserving live acquisition data,
    // readiness and capture time. Acquisition task only.
    // back = previous routine instead of next.
    void repeatModeDemand(bool back = false);
    void setReady(bool ready);
    void setInput(CubinaWire::InputId input, bool measured); // Not a demand: nothing restarts.
    void togglePlaybackHold(); // Keeps the selected source and demand revision.
    void publishAudio(const AudioPayload &, uint32_t beatCount);
    void publishDepth(const uint8_t *bits);
    CommandSnapshot snapshot();
    CommandSnapshot takeForSend(bool consumeAudio = false); // atomic copy; consumeAudio takes the pending attack
} // namespace CommandState
