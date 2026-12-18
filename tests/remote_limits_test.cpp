// Phone web remote limits (render-board/src/RemoteLimits.h). Whatever a
// page sends, brightness must stay within 0..ceiling (the build's
// BRIGHTNESS, never raised) and speed within 25..400 %.
#include "../render-board/src/RemoteLimits.h"
#include <cstdio>
#include <cstdlib>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

int main() {
    using RemoteLimits::brightnessFromPercent;
    for (int ceiling = 0; ceiling <= 255; ++ceiling) {
        int previous = -1;
        for (long pct = -1000; pct <= 100000; pct += (pct < -10 || pct > 200) ? 97 : 1) {
            const int b = brightnessFromPercent(pct, uint8_t(ceiling));
            CHECK(b >= 0 && b <= ceiling);
            if (pct >= 0 && pct <= 100) {
                CHECK(b >= previous);  // monotonic across the slider
                previous = b;
            }
        }
        CHECK(brightnessFromPercent(0, uint8_t(ceiling)) == 0);
        CHECK(brightnessFromPercent(100, uint8_t(ceiling)) == ceiling);
    }
    // The real ceilings (CubeCore.cpp): BurnCube 64, desktop 32.
    CHECK(brightnessFromPercent(100, 64) == 64);
    CHECK(brightnessFromPercent(50, 64) == 32);
    CHECK(brightnessFromPercent(1, 64) == 1);
    CHECK(brightnessFromPercent(100, 32) == 32);

    using RemoteLimits::clampSpeedPercent;
    CHECK(clampSpeedPercent(-5) == 25);
    CHECK(clampSpeedPercent(0) == 25);
    CHECK(clampSpeedPercent(100) == 100);
    CHECK(clampSpeedPercent(400) == 400);
    CHECK(clampSpeedPercent(99999) == 400);

    if (failures) return EXIT_FAILURE;
    std::printf("Remote limits: brightness never above ceiling, speed 25..400 %%: OK\n");
    return 0;
}
