#pragma once
#include <Arduino.h>
#include <driver/i2s.h>
#include "AudioAnalysis.h"

// What differs between two chips on the same I2S wires.
struct I2SConverter {
    static constexpr int NO_MASTER_CLOCK = -1;

    const char *name; // For the log.
    int dataPin;
    int masterClockPin; // Only for the log: the chip's own header starts the clock.
    uint8_t channels;
    i2s_channel_fmt_t slots;
    i2s_comm_format_t format; // The one-bit I2S delay is handled in hardware here.
    bool useApll;             // Chooses the I2S clock source only.
};

// The ESP32's I2S receiver: one converter at a time, always at
// AudioAnalysis::SampleRate. The ESP32 makes the clocks. Acquisition task only.
namespace I2SInput {
    constexpr int WORD_CLOCK_PIN = 23; // LRCK/LRC: 31,250 Hz, shared by both chips.
    constexpr int BIT_CLOCK_PIN = 22;  // BCK: 2 MHz, shared. Not the breakout's SCK.

    // Closes whatever was open first. False if the driver refused.
    bool open(const I2SConverter &converter);
    bool close();
    bool ready();

    // Wait for `frames` new samples per channel: signed 32-bit words, channels
    // interleaved, audio in the upper bits. False on an error or a short read,
    // which must never be used as audio.
    bool read(int32_t *words, size_t frames);
}
