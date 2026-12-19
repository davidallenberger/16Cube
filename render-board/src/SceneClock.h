#pragma once
// Scene clock: one runtime speed factor for every effect (web remote only).
//
// Built only with CUBINA_WEB_REMOTE=1, where platformio.ini force-includes
// this header at the top of every project source file. Effects keep their
// own time with millis()/micros() and pace with delay(); here those three
// names are redirected to a clock that runs at the remote's speed setting:
//
//   scene time = anchor + (wall time - wall anchor) x speed
//   delay(ms)  = waits ms / speed of real time
//
// At 100 % (the boot value) the scene clock IS the wall clock, so motion is
// exactly the tuned speed. No effect source changes. FastLED's beat8 and
// beatsin8 follow too (USE_GET_MILLISECOND_TIMER, SceneClock.cpp).
//
// Files that need real time (frame pacing, link timeouts, the web server)
// start with #include "SceneClock.h" and then
//     #if CUBINA_WEB_REMOTE
//     #undef millis
//     #undef micros
//     #undef delay
//     #endif
// which removes the redirects for the rest of that file. Put that AFTER the
// file's effect includes: an inline effect function must compile the same
// way in every file (one copy survives linking), or the slider could stop
// working. Only files whose includes hold no effect code opt out at the top.

#if CUBINA_WEB_REMOTE && defined(__cplusplus)

#include <Arduino.h>
// Same order as CubeCore.h: the I2S driver define precedes FastLED. FastLED
// must be read before the redirects (it declares a member named delay).
#ifndef FASTLED_ESP32_I2S
#define FASTLED_ESP32_I2S 1
#endif
#include <FastLED.h>

namespace SceneClock {
    uint32_t millis();
    uint32_t micros();
    void delay(uint32_t ms);
    // Real time, unaffected by speed, for code that is compiled with the
    // redirects (for example the card timer in TestDemo.h).
    uint32_t wallMillis();
    // Render task only: the frame checkpoint applies the remote's setting.
    void setSpeedPercent(uint16_t percent);
    uint16_t speedPercent();
    // Render task: take a pause of this many real ms out of scene time, so a
    // paused game's timers resume where they stopped.
    void excludePause(uint32_t wallMs);
    // Render task: 100 % with no offset, so scene time equals wall time
    // again (used whenever the ambient deck is not the running app).
    void syncToWall();
}

#define millis() SceneClock::millis()
#define micros() SceneClock::micros()
#define delay(ms) SceneClock::delay(ms)

#endif
