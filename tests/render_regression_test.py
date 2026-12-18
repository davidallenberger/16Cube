#!/usr/bin/env python3
"""Host checks for the production bouncing-balls body and animation deck entry.

Only these production functions are extracted into small host harnesses.
This exercises the actual function bodies without stubbing every unrelated
animation in Balls.h/TestDemo.cpp. It does not emulate ESP32 LED timing.
"""

import os
from pathlib import Path
import shutil
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'render-board/src'
COMPILER = os.environ.get('CXX', 'g++')


def function(text, signature):
    start = text.index(signature)
    opening = text.index('{', start)
    depth = 0

    for position in range(opening, len(text)):
        if text[position] == '{':
            depth += 1
        elif text[position] == '}':
            depth -= 1
            if depth == 0:
                return text[start:position + 1]

    raise RuntimeError('Unclosed production function: ' + signature)


BALL_HARNESS = r'''
#include "TestDemo.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
using std::min;
using std::max;
constexpr int RNDR_X = CANVAS;
constexpr int RNDR_Y = CANVAS;
constexpr int RNDR_Z = 16;
constexpr int SHARED_APP_MEMORY_BYTES = 8192;
alignas(16) uint8_t arena[SHARED_APP_MEMORY_BYTES + 32];
uint8_t *SharedAppMemory = arena;
struct CRGB {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    CRGB() {}
    CRGB(int red, int green, int blue): r(red), g(green), b(blue) {}
    CRGB operator+(CRGB other) const {
        return CRGB(min(255, int(r) + other.r), min(255, int(g) + other.g),
                    min(255, int(b) + other.b));
    }
};
struct CRGBPalette16 { CRGB entries[16]; };
CRGBPalette16 RainbowColors_p;
constexpr int LINEARBLEND = 1;
unsigned colorCalls = 0;
CRGB ColorFromPalette(const CRGBPalette16 &pal, uint8_t index, int, int) {
    ++colorCalls;
    // Respect the palette's interpolation contract. On the 8x8 canvas,
    // the ten-ball setting can select positions between palette entries.
    const CRGB first = pal.entries[index / 16];
    const CRGB second = pal.entries[(index / 16 + 1) % 16];
    const unsigned fraction = index % 16;
    return CRGB((first.r * (16 - fraction) + second.r * fraction) / 16,
                (first.g * (16 - fraction) + second.g * fraction) / 16,
                (first.b * (16 - fraction) + second.b * fraction) / 16);
}
constexpr int MODE_SPATIAL_GRADIENT = 2;
struct TextureState { // Same gradient as TextureEngine.h.
    const CRGBPalette16 &palette;
    TextureState(int, const CRGBPalette16 &pal): palette(pal) {}
    CRGB getColor(uint8_t x, uint8_t y, uint8_t z) const {
        return ColorFromPalette(palette, uint8_t(x * 11 + y * 7 + z * 13), 255, LINEARBLEND);
    }
};
struct PaletteUtils {
    static CRGB fullValue(CRGB c) {
        const int peak = max(c.r, max(c.g, c.b));
        return peak ? CRGB(c.r * 255 / peak, c.g * 255 / peak, c.b * 255 / peak) : c;
    }
};
uint32_t nowMs = 0;
unsigned frames = 0;
unsigned lit = 0;
unsigned writes = 0;
uint32_t millis() { return nowMs++; }
void delay(int ms) { nowMs += ms; }
void yield() {}
uint8_t random8(int low, int) { return low; }
int constrain(int value, int low, int high) { return max(low, min(value, high)); }
void clearAll() {}
void showCube() { ++frames; }
CRGB getVoxel(int, int, int) { return CRGB(); }
void setVoxel(int x, int y, int z, CRGB color) {
    assert(x >= 0 && x < RNDR_X);
    assert(y >= 0 && y < RNDR_Y);
    assert(z >= 0 && z < RNDR_Z);
    ++writes;
    if (color.r || color.g || color.b) {
        ++lit;
    }
}
class Balls {
public:
__BALL_CODE__
};
int main() {
    static_assert(sizeof(Balls::BouncingBall) == 12, "Test matches ESP32 ball size");
    const CRGB starts[] = {
        CRGB(0, 0, 0),      // Lava: entry zero black, entry one maroon.
        CRGB(25, 25, 112),  // Ocean.
        CRGB(0, 100, 0),    // Forest.
        CRGB(85, 0, 171),   // Party.
        CRGB(0, 0, 0)       // Intentionally all-black palette.
    };
    unsigned cases = 0;
    for (int palette = 0; palette < 5; ++palette) {
        CRGBPalette16 pal;
        for (int entry = 0; entry < 16; ++entry) {
            pal.entries[entry] = palette == 4 ? CRGB() : CRGB(128, 16, 8);
        }
        pal.entries[0] = starts[palette];
        const uint8_t densities[] = {0, 128, 255};
        for (uint8_t density : densities) {
            memset(arena, 0xA5, sizeof(arena));
            nowMs = 0;
            frames = 0;
            writes = 0;
            lit = 0;
            colorCalls = 0;
            Balls::animateBouncingBalls(200, pal, 128, density);
            assert(frames > 0);
            assert(writes > 0);
            assert(palette == 4 ? lit == 0 : lit == writes);
            const unsigned capacity = 8192 / (RNDR_X * RNDR_Y * 12);
            const unsigned requested = CANVAS == 10 ? 6 : (CANVAS > 10 ? 9 : 10);
            const unsigned maximum = min(capacity, requested);
            const unsigned selected = density * (maximum - 1) / 255 + 1;
            assert(writes == frames * RNDR_X * RNDR_Y * selected);
            for (unsigned byte = 8192; byte < sizeof(arena); ++byte) {
                assert(arena[byte] == 0xA5);
            }
            ++cases;
        }
    }
    printf("Bouncing balls: %u cases on %dx%d; visibility and arena bounds pass.\n",
           cases, RNDR_X, RNDR_Y);
}
'''


PLAYBACK_HARNESS = r'''
#include <cassert>
#include "TestDemo.h"
struct EndTest {};
unsigned engineCalls = 0;
unsigned stopCalls = 0;
namespace TestDemo {
    void stopPlayback() {
        ++stopCalls;
    }

    PlaybackOrder &animationOrder() {
        static PlaybackOrder order = PlaybackOrder::Shuffled;
        return order;
    }

    void runEngine(bool sequential) {
        assert(sequential == (animationOrder() != PlaybackOrder::Shuffled));
        ++engineCalls;

        // Return twice to verify that playback keeps advancing through the
        // normal deck. The third call ends this deliberately infinite player.
        if (engineCalls == 3) {
            throw EndTest();
        }
    }
__PLAYBACK_CODE__
}
int main() {
    const TestDemo::PlaybackOrder orders[] = {
        TestDemo::PlaybackOrder::Shuffled,
        TestDemo::PlaybackOrder::Sequential,
        TestDemo::PlaybackOrder::Descending
    };

    for (TestDemo::PlaybackOrder order : orders) {
        TestDemo::animationOrder() = order;
        engineCalls = 0;
        stopCalls = 0;

        try {
            TestDemo::runAnimation();
        } catch (EndTest) {
        }

        assert(stopCalls == 1);
        assert(engineCalls == 3);
    }
}
'''


def compile_and_run(folder, name, content, *flags):
    source = folder / (name + '.cpp')
    binary = folder / name
    source.write_text(content)
    subprocess.run([COMPILER, '-std=c++11', '-fsanitize=address,undefined', '-g',
                    '-I', str(SOURCE), *flags, str(source), '-o', str(binary)], check=True)
    subprocess.run([str(binary)], check=True,
                   env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'))


def main():
    if not shutil.which(COMPILER):
        raise SystemExit('Install a C++ compiler or set CXX to its executable.')

    balls = (SOURCE / 'Balls.h').read_text()
    beginning = balls.index('    struct BouncingBall {')
    ball_code = (balls[beginning:balls.index('    static void animateBouncingBalls(', beginning)]
                 + function(balls, '    static void animateBouncingBalls('))
    demo = (SOURCE / 'TestDemo.cpp').read_text()
    playback_code = function(demo, 'void runAnimation()')

    with tempfile.TemporaryDirectory(prefix='cubina-render-regression-') as temp:
        folder = Path(temp)
        for canvas in (16, 10, 8):
            compile_and_run(folder, 'balls_' + str(canvas),
                            BALL_HARNESS.replace('__BALL_CODE__', ball_code),
                            '-DCANVAS=' + str(canvas))
        compile_and_run(folder, 'playback',
                        PLAYBACK_HARNESS.replace('__PLAYBACK_CODE__', playback_code))
        print('Animation entry: shuffled and sequential deck playback pass.')


if __name__ == '__main__':
    main()
