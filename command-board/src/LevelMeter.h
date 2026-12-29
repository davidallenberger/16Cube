#pragma once
#include <stdint.h>

// The command board's own strip of 15 LEDs: the smoothed volume, and a short
// white flash on the last LED for each kick.
namespace LevelMeter {
    void begin();
    void show(uint8_t volume, bool kick);
}
