// Scene clock implementation (web remote only). See SceneClock.h.
#include "SceneClock.h"
#if CUBINA_WEB_REMOTE
#undef millis
#undef micros
#undef delay
#include <esp_timer.h>

namespace {
    // Scene time = sceneAnchorUs + (wall - wallAnchorUs) x percent / 100.
    // Both anchors start at 0, so at 100 % scene time equals wall time
    // exactly (Arduino's millis() is esp_timer_get_time() / 1000 too).
    // Written only by the render task (setSpeedPercent at the frame
    // checkpoint) and read by code on that same task.
    int64_t sceneAnchorUs = 0;
    int64_t wallAnchorUs = 0;
    uint16_t currentPercent = 100;

    int64_t sceneMicros64() {
        const int64_t wall = esp_timer_get_time();
        return sceneAnchorUs + (wall - wallAnchorUs) * currentPercent / 100;
    }
}

namespace SceneClock {
    uint32_t millis() { return uint32_t(sceneMicros64() / 1000); }
    uint32_t micros() { return uint32_t(sceneMicros64()); }
    uint32_t wallMillis() { return uint32_t(esp_timer_get_time() / 1000); }

    void delay(uint32_t ms) {
        if (currentPercent == 100) {
            ::delay(ms);
            return;
        }
        // Real wait = ms / speed, rounded; a nonzero step still yields.
        const uint32_t wall = uint32_t((uint64_t(ms) * 100 + currentPercent / 2) / currentPercent);
        ::delay(wall);
    }

    void setSpeedPercent(uint16_t percent) {
        if (percent == currentPercent) return;
        // Re-anchor so scene time continues from where it is: no jump.
        const int64_t wall = esp_timer_get_time();
        sceneAnchorUs = sceneAnchorUs + (wall - wallAnchorUs) * currentPercent / 100;
        wallAnchorUs = wall;
        currentPercent = percent;
    }

    uint16_t speedPercent() { return currentPercent; }

    void excludePause(uint32_t wallMs) {
        sceneAnchorUs -= int64_t(wallMs) * 1000 * currentPercent / 100;
    }

    void syncToWall() {
        sceneAnchorUs = 0;
        wallAnchorUs = 0;
        currentPercent = 100;
    }
}

// FastLED's beat8/beatsin8/beat16 timebase (-DUSE_GET_MILLISECOND_TIMER).
uint32_t get_millisecond_timer() { return SceneClock::millis(); }

#endif
