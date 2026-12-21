#ifndef ICONS_H
#define ICONS_H

#pragma once
#include <Arduino.h>
#include <FastLED.h>

#define NUMBER_OF_ICONS 103
#define ICON_SIZE 256 

// The art lives in IconArt.cpp.
extern const uint8_t icons[NUMBER_OF_ICONS][ICON_SIZE];
// The color of a picture's color code, 0 to ICON_COLOR_COUNT - 1.
#define ICON_COLOR_COUNT 48
CRGB iconColorOf(uint8_t code);

namespace Icons {
    // Parameter correctly named counterClockwise, defaults to true
    void scrollIcons(const char* iconString, uint32_t durationMs, uint8_t scrollDelayMs, uint16_t animDelayMs, bool counterClockwise = true);
}

#endif