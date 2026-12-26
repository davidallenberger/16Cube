#include "Piano.h"
#include "AppMemory.h"
#include "PianoLogic.h"
#include "UARTReceiver.h"
#if CUBINA_WEB_REMOTE
#include "WebRemote.h"
#endif

namespace {
    using namespace PianoLogic;
    static_assert(sizeof(Bars) <= SHARED_APP_MEMORY_BYTES, "Piano fits the app arena");

    // How long a bar takes to rise the whole cube.
#ifdef HARDWARE_BURNCUBE
    constexpr uint32_t RISE_MS = 2200;  // slower there: bigger, seen from farther
#else
    constexpr uint32_t RISE_MS = 1400;
#endif
    constexpr uint32_t LIGHT_MS = RISE_MS / RNDR_Z;
    constexpr int WIDE = 2, DEEP = 2;

    // One color for each of the 12 notes, the same in every octave, all at
    // full value (rule 19): C red, around the rainbow to B pink.
    const CRGB NOTE[12] = {
        CRGB(255, 0, 0), CRGB(255, 80, 0), CRGB(255, 150, 0), CRGB(255, 230, 0),
        CRGB(130, 255, 0), CRGB(0, 255, 0), CRGB(0, 255, 130), CRGB(0, 220, 255),
        CRGB(0, 90, 255), CRGB(40, 0, 255), CRGB(150, 0, 255), CRGB(255, 0, 140)};
    CRGB colorOf(int key) { return NOTE[(key + FIRST) % 12]; }

    // Every side shows the keyboard, low notes on the left for whoever looks
    // at it. u counts rightward along a side, in from its surface.
    void onSides(int u, int in, int z, const CRGB &c) {
        if (z < 0 || z >= RNDR_Z) return;
        if (u >= 0 && u < RNDR_X) {
            setVoxel(u, RNDR_Y - 1 - in, z, c);
            setVoxel(RNDR_X - 1 - u, in, z, c);
        }
        if (u >= 0 && u < RNDR_Y) {
            setVoxel(in, u, z, c);
            setVoxel(RNDR_X - 1 - in, RNDR_Y - 1 - u, z, c);
        }
    }
    // Clear of the corners, where two sides meet.
    int leftOf(uint8_t place) { return 1 + (place * (RNDR_X - WIDE - 2) + 127) / 255; }

    void block(uint8_t place, int bottom, int top, const CRGB &c) {
        const int left = leftOf(place);
        for (int z = max(0, bottom); z <= min(RNDR_Z - 1, top); ++z)
            for (int u = left; u < left + WIDE; ++u)
                for (int in = 0; in < DEEP; ++in) onSides(u, in, z, c);
    }

    // A quiet line along the floor in the colors of the notes above it.
    void floorLine(int low, int high) {
        for (int u = 1; u < RNDR_X - 1; ++u) {
            const int note = low + ((u - 1) * (high - low) + (RNDR_X - 3) / 2) / (RNDR_X - 3);
            CRGB c = NOTE[note % 12];
            c.nscale8_video(50);
            onSides(u, 0, 0, c);
        }
    }

    void draw(const Bars &bars, const Held &keys, uint32_t now) {
        clearAll();
        floorLine(keys.low, keys.high);
        for (int i = 0; i < bars.count; ++i) {
            int bottom, top;
            span(bars.bar[i], now, LIGHT_MS, bottom, top);
            block(bars.bar[i].place, bottom, top, colorOf(bars.bar[i].key));
        }
    }
}

void Piano::run() {
    Serial.println("Starting Piano: palette 12-note rainbow, C red to B pink");
    Bars &bars = *reinterpret_cast<Bars *>(SharedAppMemory);
    bars.clear();
    while (true) {
        const GamepadState pad = RemoteInputs::gamepad(ROLE_MASTER);
        if (pad.connected && pad.miscButtons) return;
        Held down, hit;
#if CUBINA_WEB_REMOTE
        WebRemote::takeKeys(down, hit);
#endif
        const uint32_t now = millis();
        bars.update(down, hit, now, LIGHT_MS, RNDR_Z);
        draw(bars, down, now);
        showCube();
        delay(5);
    }
}

void Piano::renderIcon(TextureState &) {
    // A few notes on their way up.
    floorLine(48, 72);
    const uint8_t keys[4] = {27, 31, 34, 39};
    for (int i = 0; i < 4; ++i) block(uint8_t(i * 85), 2 + i * 2, 6 + i * 2, colorOf(keys[i]));
}
