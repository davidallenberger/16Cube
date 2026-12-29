#pragma once
#include "I2SInput.h"

// The INMP441 digital microphone. It shares the PCM1808's bit and word clocks
// but has its own data wire, and needs no master clock.
namespace Inmp441 {
    constexpr int DATA_PIN = 21;

    // One channel. The microphone's L/R pin must be high to match ONLY_RIGHT
    // (low requires ONLY_LEFT).
    static const I2SConverter Converter = {
        "INMP441 right slot", DATA_PIN, I2SConverter::NO_MASTER_CLOCK, 1, I2S_CHANNEL_FMT_ONLY_RIGHT,
        I2S_COMM_FORMAT_STAND_I2S, false};
}
