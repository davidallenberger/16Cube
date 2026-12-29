#include "LevelMeter.h"
#include <Arduino.h>
#define FASTLED_INTERNAL
#include <FastLED.h>

namespace {
    constexpr int LED_PIN = 12;
    constexpr int NUM_LEDS = 15;
    CRGB leds[NUM_LEDS];
}

void LevelMeter::begin() {
    FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(100);
    FastLED.clear();
    FastLED.show();
}

void LevelMeter::show(uint8_t volume, bool kick) {
    FastLED.clear();
    constexpr int volumeLeds = NUM_LEDS - 1;
    const int lit = min(int(map(volume, 0, 255, 0, volumeLeds)), int(volumeLeds));
    // Fixed color zones: 1-4 blue, 5-8 green, 9-11 yellow, 12-14 red.
    for (int i = 0; i < lit; ++i) {
        if (i < 4) {
            leds[i] = CRGB::Blue;
        } else if (i < 8) {
            leds[i] = CRGB::Green;
        } else if (i < 11) {
            leds[i] = CRGB::Yellow;
        } else {
            leds[i] = CRGB::Red;
        }
    }
    if (kick) {
        leds[NUM_LEDS - 1] = CRGB::White;
    }
    FastLED.show();
}
