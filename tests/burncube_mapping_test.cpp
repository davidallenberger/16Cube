// BurnCube 10x10x16 mapping check, run on the Mac before any flash.
// Compiles the REAL CubeCore.cpp with the burncube defines and checks every
// voxel against an independent model of the installation. Stage B
// (2026-12-12), four Diff-Adv boxes; strip n is Brainboard output LED(n+1):
//   - poles 4..13 are code X 0..9; runs start at the center and go outward:
//       LED1: poles 8,7   LED2: poles 6,5   LED3: pole 4    LED4: unused
//       LED5: poles 9,10  LED6: poles 11,12 LED7: pole 13   LED8: unused
//   - each pole holds 10 strands; the run snakes pole to pole, so the strand
//     order flips on every other pole of a run (first pole: y 9 -> 0)
//   - each strand is 16 LEDs fed from the top (index 0 = z 15)
// Also: every index is unique, inside the array, and each run is lit
// contiguously from index 0 (nothing lands past the run's real length).
#include <Arduino.h>
#include <cassert>
#include <cstdio>
#include <cstring>

#include "CubeCore.cpp"

SerialStub Serial;
SerialStub Serial2;
FastLEDStub FastLED;
CRGB CRGB::Black(0, 0, 0);
CRGB CRGB::Green(0, 255, 0);
CRGB CRGB::Yellow(255, 255, 0);
CRGB CRGB::Red(255, 0, 0);
CRGB CRGB::White(255, 255, 255);
CRGB CRGB::Blue(0, 0, 255);
CRGB CRGB::Purple(128, 0, 128);

uint32_t clockUs = 100000;
unsigned long millis() { return clockUs / 1000; }
uint32_t micros() { return clockUs++; }
void delay(int ms) { clockUs += ms * 1000; }
void delayMicroseconds(unsigned us) { clockUs += us; }
uint32_t esp_random() { return 1; }
void CubeSystem::frameCheckpoint() {}

#if !defined(HARDWARE_BURNCUBE) || !defined(TARGET_2026_CUBOID)
#error "Build with -DHARDWARE_BURNCUBE -DTARGET_2026_CUBOID"
#endif

struct Run {
    uint8_t strip;
    const char *output;
    uint8_t poles[3];   // physical pole numbers, center first
    uint8_t count;
};

static const Run kRuns[] = {
    {0, "LED1", {8, 7, 0}, 2},
    {1, "LED2", {6, 5, 0}, 2},
    {2, "LED3", {4, 0, 0}, 1},
    {4, "LED5", {9, 10, 0}, 2},
    {5, "LED6", {11, 12, 0}, 2},
    {6, "LED7", {13, 0, 0}, 1},
};
static const uint8_t kUnusedLines[] = {3, 7};  // LED4, LED8: one red pixel, as the old safety ports

static const uint8_t kStrands = 10;   // per pole today
static const uint8_t kLeds = 16;      // per strand
static const uint8_t kFirstPole = 4;  // code X 0

int main() {
    static_assert(RNDR_X == 10 && RNDR_Y == 10 && RNDR_Z == 16, "10x10x16 canvas");
    static const uint16_t kMaxLine = 3 * 10 * 16;
    static bool used[8][kMaxLine];
    std::memset(used, 0, sizeof(used));
    int checked = 0;

    for (const Run &run : kRuns) {
        for (uint8_t k = 0; k < run.count; ++k) {
            uint8_t x = run.poles[k] - kFirstPole;
            for (uint8_t y = 0; y < RNDR_Y; ++y) {
                for (uint8_t z = 0; z < RNDR_Z; ++z) {
                    uint8_t strand = (k % 2 == 0) ? (kStrands - 1 - y) : y;
                    uint16_t expect = k * kStrands * kLeds + strand * kLeds + (kLeds - 1 - z);
                    MappedPixel m = mapXYZ(x, y, z);
                    if (!m.ok || m.strip != run.strip || m.index != expect) {
                        std::printf("FAIL pole %u (x%u) y%u z%u: got strip %u index %u ok %d, "
                                    "want %s strip %u index %u\n", run.poles[k], x, y, z,
                                    m.strip, m.index, m.ok, run.output, run.strip, expect);
                        return 1;
                    }
                    assert(m.index < lineLen(m.strip) && m.index < kMaxLine);
                    assert(!used[m.strip][m.index]);
                    used[m.strip][m.index] = true;
                    ++checked;
                }
            }
        }
        // Lit exactly 0 .. run length - 1, and the array is exactly that long.
        uint16_t length = run.count * kStrands * kLeds;
        assert(lineLen(run.strip) == length);
        for (uint16_t i = 0; i < kMaxLine; ++i) {
            assert(used[run.strip][i] == (i < length));
        }
        std::printf("%s (strip %u): poles", run.output, run.strip);
        for (uint8_t k = 0; k < run.count; ++k) std::printf(" %u", run.poles[k]);
        std::printf(" -> %u LEDs\n", length);
    }

    assert(checked == RNDR_X * RNDR_Y * RNDR_Z);
    for (uint8_t n : kUnusedLines) {
        assert(lineLen(n) == 1 && kBurnLines[n].poles == 0);
        for (uint16_t i = 0; i < kMaxLine; ++i) assert(!used[n][i]);
    }
    // Out-of-range voxels must never map.
    assert(!mapXYZ(RNDR_X, 0, 0).ok && !mapXYZ(0, RNDR_Y, 0).ok && !mapXYZ(0, 0, RNDR_Z).ok);
    std::printf("burncube_mapping_test: %d voxels OK\n", checked);
    return 0;
}
