#include "Draw3d.h"
#include "AppMemory.h"
#include "DrawLogic.h"
#include "UARTReceiver.h"
#if CUBINA_WEB_REMOTE
#include "WebRemote.h"
#endif

namespace {
    constexpr int CELLS = RNDR_X * RNDR_Y * RNDR_Z;
    const int SIZE[3] = {RNDR_X, RNDR_Y, RNDR_Z};
    // Same order as INK in DrawPage.h. Full-value colors.
    const CRGB INK[DrawLogic::COLORS] = {
        CRGB(255, 255, 255), CRGB(255, 0, 0), CRGB(255, 90, 0), CRGB(255, 200, 0),
        CRGB(130, 255, 0), CRGB(0, 255, 0), CRGB(0, 255, 150), CRGB(0, 200, 255),
        CRGB(0, 0, 255), CRGB(120, 0, 255), CRGB(255, 0, 200), CRGB(255, 90, 110)};
    const CRGB GUIDE(30, 30, 40);

#if CUBINA_WEB_REMOTE
    // The web task writes the canvas only while this exists, so leaving the
    // app by any road (AppExit included) hands the arena back safely.
    struct OpenCanvas {
        OpenCanvas() { WebRemote::openCanvas(SharedAppMemory); }
        ~OpenCanvas() { WebRemote::closeCanvas(); }
    };
#endif
}

void Draw3d::run() {
    Serial.println("Starting Draw 3D...");
    memset(SharedAppMemory, 0, CELLS);
#if CUBINA_WEB_REMOTE
    OpenCanvas open;
#endif
    while (true) {
        const GamepadState pad = RemoteInputs::gamepad(ROLE_MASTER);
        if (pad.connected && pad.miscButtons) return;
        DrawLogic::Guide guide = {};
        int brush = -1;  // the light just drawn, white for a moment
#if CUBINA_WEB_REMOTE
        WebRemote::canvasState(guide, brush);
#endif
        clearAll();
        int cell = 0;
        int at[3];
        for (at[2] = 0; at[2] < RNDR_Z; ++at[2]) {
            for (at[1] = 0; at[1] < RNDR_Y; ++at[1]) {
                for (at[0] = 0; at[0] < RNDR_X; ++at[0], ++cell) {
                    const uint8_t c = SharedAppMemory[cell];
                    if (cell == brush) setVoxel(at[0], at[1], at[2], CRGB::White);
                    else if (c && c <= DrawLogic::COLORS) setVoxel(at[0], at[1], at[2], INK[c - 1]);
                    else if (DrawLogic::onGuide(guide, at, SIZE)) setVoxel(at[0], at[1], at[2], GUIDE);
                }
            }
        }
        showCube();
        delay(5);
    }
}

void Draw3d::renderIcon(TextureState &) {
    // A rising spiral.
    for (int i = 0; i < 64; ++i) {
        const float a = i * 0.3f;
        setVoxel(int(roundf((RNDR_X - 1) / 2.0f + cosf(a) * (RNDR_X / 2 - 2))),
                 int(roundf((RNDR_Y - 1) / 2.0f + sinf(a) * (RNDR_Y / 2 - 2))),
                 i * RNDR_Z / 64, INK[(i / 6) % DrawLogic::COLORS]);
    }
}
