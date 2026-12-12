// Ambient deck on the Mac (2026-12-12): runs the REAL TestDemo animation deck
// (shapes and scenes, no audio) with the real engines and FastLED's host stub,
// and logs every frame's mean red/green/blue next to the card that drew it.
// Used for BurnCube power estimates (tools/render_replay/power.py).
//
//   ambient_power out.csv [--minutes M] [--ordered]
//     default: the normal shuffled show (what plays unattended), M minutes
//     --ordered: every card and every motion variant once, in deck order
//
// Columns: red,green,blue (mean channel value 0..1 over the canvas), t, card
// (the card's own Serial banner).

// Built with -include ambient_extras.h (PROGMEM, bit macros); see build_ambient.sh.
#include "UARTReceiver.cpp"
#include "Audio.cpp"
#include "TestDemoAudio.cpp"
#include "TestDemo.cpp"

#include <cstdio>
#include <cstdlib>
#include <string>

// ---------------------------------------------------------------- platform
static uint32_t clockUs = 0;
extern "C" {
uint32_t millis(void) { return clockUs / 1000; }
uint32_t micros(void) { return clockUs; }
void delay(int ms) { clockUs += uint32_t(ms) * 1000; }
void delayMicroseconds(int us) { clockUs += uint32_t(us); }
void yield(void) { clockUs += 1000; }
}
static uint32_t lcg = 12345;
long random(long upper) {
    if (upper <= 0) return 0;
    lcg = lcg * 1664525u + 1013904223u;
    return long((lcg >> 8) % uint32_t(upper));
}
long random(long lower, long upper) { return upper > lower ? lower + random(upper - lower) : lower; }
uint32_t esp_random() { lcg = lcg * 1664525u + 1013904223u; return lcg; }

static std::string serialLine;
static std::string card = "(start)";
static unsigned cards = 0;
static uint32_t cardStartUs = 0;
size_t ReplaySerial::write(const uint8_t *data, size_t length) {
    for (size_t i = 0; i < length; ++i) {
        const char c = char(data[i]);
        if (c == '\n' || c == '\r') {
            if (serialLine.find("Concept:") != std::string::npos ||
                serialLine.rfind("Palette audition", 0) == 0) {
                card = serialLine;
                ++cards;
                cardStartUs = clockUs;
            }
            serialLine.clear();
        } else {
            serialLine += c;
        }
    }
    return length;
}
int ReplaySerial::printf(const char *format, ...) {
    char text[1024];
    va_list args;
    va_start(args, format);
    const int n = vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    if (n > 0) write(reinterpret_cast<const uint8_t *>(text), size_t(std::min(n, int(sizeof(text) - 1))));
    return n;
}
ReplaySerial Serial;
ReplaySerial Serial2;

// ---------------------------------------------------------------- canvas
static CRGB canvas[RNDR_X * RNDR_Y * RNDR_Z];
static inline unsigned idx(unsigned x, unsigned y, unsigned z) { return x + RNDR_X * (y + RNDR_Y * z); }
void setVoxel(uint8_t x, uint8_t y, uint8_t z, const CRGB &c) {
    if (x < RNDR_X && y < RNDR_Y && z < RNDR_Z) canvas[idx(x, y, z)] = c;
}
CRGB getVoxel(uint8_t x, uint8_t y, uint8_t z) {
    return (x < RNDR_X && y < RNDR_Y && z < RNDR_Z) ? canvas[idx(x, y, z)] : CRGB::Black;
}
void clearAll() { for (auto &c : canvas) c = CRGB::Black; }
void fadeAll(uint8_t amount) { for (auto &c : canvas) c.nscale8(255 - amount); }
void initCube() {}
void seedAllRng() {}
void debugVoxel(uint8_t, uint8_t, uint8_t) {}
void getPerimeterCoords(uint8_t p, uint8_t &u, uint8_t &w) {
    const uint8_t side = RNDR_X - 1;
    if (p < side) { u = p; w = 0; }
    else if (p < 2 * side) { u = side; w = p - side; }
    else if (p < 3 * side) { u = side - (p - 2 * side); w = side; }
    else { u = 0; w = side - (p - 3 * side); }
}
void setVoxelByAxis(uint8_t u, uint8_t w, uint8_t h, uint8_t axis, CRGB color) {
    if (axis == 1) setVoxel(u, h, w, color);
    else if (axis == 0) setVoxel(h, u, w, color);
    else setVoxel(u, w, h, color);
}

// ---------------------------------------------------------------- frame loop
struct StopRun {};
static FILE *out = nullptr;
static double endSeconds = 0;
static uint32_t lastShowUs = 0;
// Like the ESP32's micros(), clockUs wraps every 71.6 minutes; the run's
// length and the log's t use this 64-bit total instead.
static uint64_t totalUs = 0;
constexpr uint32_t FRAME_US = 16667;  // showCube's 60 Hz cap on the board.
static unsigned stopAfterCards = 0;   // --ordered: stop after one lap.

static void csvEscape(FILE *f, const std::string &s) {
    fputc('"', f);
    for (char c : s) { if (c == '"') fputc('"', f); fputc(c, f); }
    fputc('"', f);
}

void showCube() {
    const unsigned count = RNDR_X * RNDR_Y * RNDR_Z;
    double r = 0, g = 0, b = 0;
    for (const CRGB &c : canvas) { r += c.r; g += c.g; b += c.b; }
    fprintf(out, "%.5f,%.5f,%.5f,%.3f,", r / (255.0 * count), g / (255.0 * count), b / (255.0 * count),
            totalUs / 1e6);
    csvEscape(out, card);
    fputc('\n', out);
    // Watch-only cards (palette audition/review) hold until Next; release
    // them after 30 s so the run moves on.
    if (clockUs - cardStartUs > 30000000u) TestDemo::Detail::animationDurationHeld() = false;
    if (uint32_t(clockUs - lastShowUs) < FRAME_US) clockUs = lastShowUs + FRAME_US;
    totalUs += uint32_t(clockUs - lastShowUs);
    lastShowUs = clockUs;
    if (totalUs / 1e6 >= endSeconds) throw StopRun();
    if (stopAfterCards && cards > stopAfterCards) throw StopRun();
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: ambient_power out.csv [--minutes M] [--ordered]\n");
        return 2;
    }
    double minutes = 60;
    bool ordered = false;
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--minutes" && i + 1 < argc) minutes = atof(argv[++i]);
        else if (a == "--ordered") ordered = true;
    }
    out = fopen(argv[1], "w");
    if (!out) return 1;
    fprintf(out, "red,green,blue,t,card\n");
    endSeconds = minutes * 60;
    // Unattended show: cards end on their own timer (the firmware's
    // development default holds each card until Next).
    TestDemo::animationHoldUntilNext() = false;
    initAppMemory();
    random16_set_seed(1234);
    if (ordered) {
        // One lap: every enabled card and its motion variants.
        int laps = 0;
        int playable = 0;
        for (int i = 0; i < TOTAL_CONCEPTS; ++i) {
            const ConceptType c = orderedConcepts[i];
            if (c < NUM_SHAPES ? SHAPE_RULES[c].enabled : SCENE_RULES[c - NUM_SHAPES].enabled) ++playable;
        }
        (void)laps;
        stopAfterCards = 0;  // the clock bound ends it; banners count variants
    }
    try {
        for (;;) TestDemo::runEngine(ordered);
    } catch (const StopRun &) {
    }
    fclose(out);
    fprintf(stderr, "cards played: %u, seconds: %.0f\n", cards, totalUs / 1e6);
    return 0;
}
