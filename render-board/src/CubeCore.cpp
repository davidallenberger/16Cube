#include "CubeCore.h"
#include "CubeSystem.h"
#include "SpacerCheck.h"
#if CUBINA_WEB_REMOTE
// Frame pacing and LED timing stay in real time (SceneClock.h).
#undef millis
#undef micros
#undef delay
#include "RemoteLimits.h"
#include "WebRemote.h"
#endif

// ========================================================
//                 Wiring & pins configuration
// ========================================================
#define LED_TYPE      WS2812

#ifdef HARDWARE_BURNCUBE
    // --- BurnCube (QuinLED Dig-Octa Brainboard32-8L v2) ---
    // ===== Electrical protection: brightness ceiling + power cap =====
    // BRIGHTNESS_CEILING and the cap protect the supplies and the AC circuit.
    // BRIGHTNESS is the viewing level: tune it by eye, at or under the ceiling.
    //
    // Installation: 4096 bulbs, 24 V, 1.44 W = 60 mA each at full white; four
    // Mean Well HLG-480H-24 (20 A each), all on one 15 A / 120 V circuit.
    //
    // Ceiling 64 of 255: full white = 4096 x 60 mA x 64/255 = 61.7 A DC.
    // Do not raise it without redoing this arithmetic.
    #define BRIGHTNESS_CEILING 64
    // Viewing level: 64, or the burncube_half env's 32 (64 looked too bright
    // under the backyard pavilion, where reflected light showed up the unlit
    // bulbs). Full white at 32 = 30.8 A, under the cap.
    #ifdef BURNCUBE_VIEW_BRIGHTNESS
        #define BRIGHTNESS BURNCUBE_VIEW_BRIGHTNESS
    #else
        #define BRIGHTNESS 64
    #endif
    static_assert(BRIGHTNESS <= BRIGHTNESS_CEILING, "BurnCube electrical ceiling");
    //
    // Power cap: FastLED dims any frame that would draw more than this, for
    // that frame only. At the ceiling, replayed content stays at or under it
    // (replay of both decks, ~1.4M frames: worst lit-LED frame 44.8 A, the Box
    // card, trimmed under 1% at most); it guards against full-white frames,
    // bugs and a raised BRIGHTNESS.
    //   15 A circuit x 80% continuous      = 12 A AC
    //   120 V x 12 A x 0.95 power factor   = 1368 W AC
    //   x 0.94 supply efficiency           = 1286 W DC = 53.6 A at 24 V
    //   margin for line sag / estimates    -> 50 A DC total
    //   minus dark chips (~1 mA x 4096, which FastLED barely counts)
    //                                      -> 46 A for lit LEDs
    #define POWER_CAP_AMPS 46
    // FastLED's limiter models 5 V WS2812 pixels: full white = 16+11+15 mA x
    // 5 V = 210 mW. Our bulb is 1440 mW at full white, 6.86x that, so the cap
    // is expressed in FastLED's units:
    //   46 A x 24 V = 1,104,000 mW real  x 210/1440  = 161,000 mW (FastLED)
    // At the ceiling, full white is then dimmed from brightness 64 to 46: 44.3 A lit
    // + ~4.1 A dark = ~48.4 A total.
    #define POWER_CAP_FASTLED_MW (uint32_t(POWER_CAP_AMPS) * 24u * 1000u * 210u / 1440u)
    static_assert(POWER_CAP_FASTLED_MW == 161000u, "power cap arithmetic");
    // ================================================================
    #define COLOR_ORDER   RGB

    // A "line" is one Brainboard LED output (LED1..LED8 = GPIO 0,1,2,3,4,5,12,
    // 13), carried by a Diff-Adv box to a run of whole poles. A run starts at
    // the pole nearest the center and works outward, snaking pole to pole.
    // Poles are numbered 1-16 left to right; code X 0..15 is poles 1..16.
    // Each pole: RNDR_Y strands packed from the operative side (y = RNDR_Y-1
    // is the operative end), each RNDR_Z LEDs fed from the top. Strands not
    // hung yet simply stay dark; the data ends where the wiring does.
    struct BurnLine {
        uint8_t firstX;
        int8_t step;
        uint8_t poles;
    };

    // Full 16x16x16: four Diff-Adv boxes (1-4 left to right), two lines each,
    // two poles per line = 512 LEDs per output.
    static constexpr BurnLine kBurnLines[8] = {
        { 7, -1, 2},  // LED1, box 2 line 1: poles 8,7
        { 5, -1, 2},  // LED2, box 2 line 2: poles 6,5
        { 3, -1, 2},  // LED3, box 1 line 1: poles 4,3
        { 1, -1, 2},  // LED4, box 1 line 2: poles 2,1
        { 8, +1, 2},  // LED5, box 3 line 1: poles 9,10
        {10, +1, 2},  // LED6, box 3 line 2: poles 11,12
        {12, +1, 2},  // LED7, box 4 line 1: poles 13,14
        {14, +1, 2},  // LED8, box 4 line 2: poles 15,16
    };
    static_assert(RNDR_X == 16 && RNDR_Y == 16 && RNDR_Z == 16,
                  "kBurnLines is the 16x16x16 layout");
    static constexpr uint16_t LEDS_PER_POLE = uint16_t(RNDR_Y) * RNDR_Z;
    // An unused line still gets one pixel (held red, as the old safety ports).
    static constexpr uint16_t lineLen(int n) {
        return kBurnLines[n].poles ? uint16_t(kBurnLines[n].poles * LEDS_PER_POLE) : 1;
    }

    CRGB line0[lineLen(0)];
    CRGB line1[lineLen(1)];
    CRGB line2[lineLen(2)];
    CRGB line3[lineLen(3)];
    CRGB line4[lineLen(4)];
    CRGB line5[lineLen(5)];
    CRGB line6[lineLen(6)];
    CRGB line7[lineLen(7)];
    CRGB *const kLinePixels[8] = {line0, line1, line2, line3, line4, line5, line6, line7};

    // X -> (line, pole position along the line), built once from the table.
    struct BurnXMap {
        uint8_t line[RNDR_X];
        uint8_t pos[RNDR_X];
        BurnXMap() {
            for (uint8_t x = 0; x < RNDR_X; ++x) {
                line[x] = 0xFF;
                pos[x] = 0;
            }
            for (uint8_t n = 0; n < 8; ++n) {
                for (uint8_t k = 0; k < kBurnLines[n].poles; ++k) {
                    int x = kBurnLines[n].firstX + kBurnLines[n].step * k;
                    if (x >= 0 && x < RNDR_X) {
                        line[x] = n;
                        pos[x] = k;
                    }
                }
            }
        }
    };
    static const BurnXMap kBurnXMap;

#else
    // --- Desktop prototype (Sacrificial Pixels) ---
    #define BRIGHTNESS 32
    #define COLOR_ORDER   GRB
   
    #define PIN_0 23   
    #define PIN_1 19   
    #define PIN_2 22   
    #define PIN_3 21   
    #define PIN_4 4    
    #define PIN_5 5    
    #define PIN_6 2    
    #define PIN_7 18   
    
    #define STRIP0_LEN 544   
    #define STRIP1_LEN 544   
    #define STRIP2_LEN 544   
    #define STRIP3_LEN 544   
    #define STRIP4_LEN 544   
    #define STRIP5_LEN 544   
    #define STRIP6_LEN 550   
    #define STRIP7_LEN 547   

    CRGB strip0[STRIP0_LEN]; CRGB strip1[STRIP1_LEN];
    CRGB strip2[STRIP2_LEN]; CRGB strip3[STRIP3_LEN];
    CRGB strip4[STRIP4_LEN]; CRGB strip5[STRIP5_LEN];
    CRGB strip6[STRIP6_LEN]; CRGB strip7[STRIP7_LEN];

    static constexpr uint16_t COL_STRIDE   = 17;               
    static constexpr uint16_t PLANE_STRIDE = CUBE_SIZE * COL_STRIDE;   
#endif


// ========================================================
//                 3D -> physical mapping
// ========================================================
struct MappedPixel {
  uint8_t  strip;   
  uint16_t index;
  bool     ok;
};

// mapXYZ, setVoxel and getVoxel run for every light of every frame, so they
// live in fast RAM; the build checks it (tools/fastled_i2s_iram.py says why).
#ifdef HARDWARE_BURNCUBE
// --- BurnCube mapping (table above) ---
static inline IRAM_ATTR MappedPixel mapXYZ(uint8_t x, uint8_t y, uint8_t z) {
  MappedPixel m{0, 0, false};
  if (x >= RNDR_X || y >= RNDR_Y || z >= RNDR_Z) return m;

  const uint8_t line = kBurnXMap.line[x];
  if (line == 0xFF) return m;               // pole not wired to any line
  const uint8_t pos = kBurnXMap.pos[x];

  // The run snakes: even poles along the line walk strands from y = max
  // down, odd poles walk back up. Each strand is fed from the top.
  const uint8_t strand = (pos % 2 == 0) ? uint8_t(RNDR_Y - 1 - y) : y;
  m.strip = line;
  m.index = uint16_t(pos) * LEDS_PER_POLE + uint16_t(strand) * RNDR_Z + (RNDR_Z - 1 - z);
  m.ok = true;
  return m;
}

#else
// --- Desktop mapping (algebraically optimized) ---
static inline IRAM_ATTR MappedPixel mapXYZ(uint8_t x, uint8_t y, uint8_t z) {
  MappedPixel m{0, 0, false};
  if (x >= CUBE_SIZE || y >= CUBE_SIZE || z >= CUBE_SIZE) return m;

  // Bitwise division: logicalStrip = y / 4; yLocal = y % 4;
  uint8_t logicalStrip = y >> 2; 
  uint8_t yLocal = y & 3;        

  uint8_t c;
  if (logicalStrip != 3) {
      c = (y & 1) ? (uint8_t)(15 - x) : x; // Serpentine across planes
  } else {
      c = x; // Straight across planes for strip 3
  }
  
  uint8_t zc = (c & 1) ? (uint8_t)(15 - z) : z;

  // Modulo 1088 completely eliminated through algebraic substitution
  uint16_t inStripLogical = (uint16_t)yLocal * PLANE_STRIDE + (uint16_t)c * COL_STRIDE + zc;

  const uint16_t HALF_LOGICAL = 544;

  if (logicalStrip == 0) {
    if (inStripLogical < HALF_LOGICAL) { m.strip = 0; m.index = inStripLogical; }
    else                               { m.strip = 1; m.index = inStripLogical - HALF_LOGICAL; }
  } else if (logicalStrip == 1) {
    if (inStripLogical < HALF_LOGICAL) { m.strip = 2; m.index = inStripLogical; }
    else                               { m.strip = 3; m.index = inStripLogical - HALF_LOGICAL; }
  } else if (logicalStrip == 2) {
    if (inStripLogical < HALF_LOGICAL) { m.strip = 4; m.index = inStripLogical; }
    else                               { m.strip = 5; m.index = inStripLogical - HALF_LOGICAL; }
  } else { 
    // Division by 272 completely eliminated through algebraic substitution
    uint16_t phys = inStripLogical + (uint16_t)(3 * yLocal); 
    if (phys < 550) { m.strip = 6; m.index = phys; }
    else            { m.strip = 7; m.index = phys - 550; }
  }

  uint16_t maxLen =
    (m.strip == 0) ? STRIP0_LEN : (m.strip == 1) ? STRIP1_LEN :
    (m.strip == 2) ? STRIP2_LEN : (m.strip == 3) ? STRIP3_LEN :
    (m.strip == 4) ? STRIP4_LEN : (m.strip == 5) ? STRIP5_LEN :
    (m.strip == 6) ? STRIP6_LEN : STRIP7_LEN;

  m.ok = (m.index < maxLen);
  return m;
}
#endif

// ========================================================
//                       Core API
// ========================================================
void initCube() {
#ifdef HARDWARE_BURNCUBE
  FastLED.addLeds<LED_TYPE, 0,  COLOR_ORDER>(line0, lineLen(0));  // LED1
  FastLED.addLeds<LED_TYPE, 1,  COLOR_ORDER>(line1, lineLen(1));  // LED2
  FastLED.addLeds<LED_TYPE, 2,  COLOR_ORDER>(line2, lineLen(2));  // LED3
  FastLED.addLeds<LED_TYPE, 3,  COLOR_ORDER>(line3, lineLen(3));  // LED4
  FastLED.addLeds<LED_TYPE, 4,  COLOR_ORDER>(line4, lineLen(4));  // LED5
  FastLED.addLeds<LED_TYPE, 5,  COLOR_ORDER>(line5, lineLen(5));  // LED6
  FastLED.addLeds<LED_TYPE, 12, COLOR_ORDER>(line6, lineLen(6));  // LED7
  FastLED.addLeds<LED_TYPE, 13, COLOR_ORDER>(line7, lineLen(7));  // LED8
  for (uint8_t n = 0; n < 8; ++n) {
      if (!kBurnLines[n].poles) kLinePixels[n][0] = CRGB::Red;
  }
#else
  FastLED.addLeds<LED_TYPE, PIN_0, COLOR_ORDER>(strip0, STRIP0_LEN);
  FastLED.addLeds<LED_TYPE, PIN_1, COLOR_ORDER>(strip1, STRIP1_LEN);
  FastLED.addLeds<LED_TYPE, PIN_2, COLOR_ORDER>(strip2, STRIP2_LEN);
  FastLED.addLeds<LED_TYPE, PIN_3, COLOR_ORDER>(strip3, STRIP3_LEN);
  FastLED.addLeds<LED_TYPE, PIN_4, COLOR_ORDER>(strip4, STRIP4_LEN);
  FastLED.addLeds<LED_TYPE, PIN_5, COLOR_ORDER>(strip5, STRIP5_LEN);
  FastLED.addLeds<LED_TYPE, PIN_6, COLOR_ORDER>(strip6, STRIP6_LEN);
  FastLED.addLeds<LED_TYPE, PIN_7, COLOR_ORDER>(strip7, STRIP7_LEN);
#endif

  FastLED.setBrightness(BRIGHTNESS);
#ifdef HARDWARE_BURNCUBE
  // Electrical protection: see POWER_CAP_AMPS above.
  FastLED.setMaxPowerInMilliWatts(POWER_CAP_FASTLED_MW);
#endif
  clearAll();
  showCube();
  seedAllRng();
}

#if CUBINA_CHECK_SPACERS
#ifdef HARDWARE_BURNCUBE
#error "This spacer inspection is for the desktop seed-pixel wiring only"
#endif

namespace {
    void inspectSpacer(const CRGB *pixels, uint16_t index, uint8_t output,
                       SpacerCheck::FrameScan &scan) {
        ++scan.checked;
        const CRGB &pixel = pixels[index];

        if (pixel.r == 0 && pixel.g == 0 && pixel.b == 0) {
            return;
        }

        if (scan.nonblack == 0) {
            scan.firstOutput = output;
            scan.firstIndex = index;
            scan.red = pixel.r;
            scan.green = pixel.g;
            scan.blue = pixel.b;
        }

        ++scan.nonblack;
    }

    void inspectOutputSpacers(const CRGB *pixels, uint16_t length, uint8_t output,
                              SpacerCheck::FrameScan &scan) {
        // Outputs 0..5: one unused position after each 16-LED column.
        // Read only those positions, rather than visiting the whole frame.
        if (output < 6) {
            for (uint16_t index = 16; index < length; index += 17) {
                inspectSpacer(pixels, index, output, scan);
            }

            return;
        }

        // Outputs 6 and 7 also contain three extra wiring pixels after each
        // 272-position plane. Their physical plane stride is therefore 275.
        // The final output ends at 547, so its final plane has no extra tail.
        for (uint16_t base = 0; base < length; base += 275) {
            for (uint16_t local = 16; local < 272 && base + local < length; local += 17) {
                inspectSpacer(pixels, base + local, output, scan);
            }

            for (uint16_t local = 272; local < 275 && base + local < length; ++local) {
                inspectSpacer(pixels, base + local, output, scan);
            }
        }
    }

    void inspectDesktopSpacers() {
        if (!SpacerCheck::sceneActive()) {
            return;
        }

        const uint32_t startedUs = micros();
        SpacerCheck::FrameScan scan;

        inspectOutputSpacers(strip0, STRIP0_LEN, 0, scan);
        inspectOutputSpacers(strip1, STRIP1_LEN, 1, scan);
        inspectOutputSpacers(strip2, STRIP2_LEN, 2, scan);
        inspectOutputSpacers(strip3, STRIP3_LEN, 3, scan);
        inspectOutputSpacers(strip4, STRIP4_LEN, 4, scan);
        inspectOutputSpacers(strip5, STRIP5_LEN, 5, scan);
        inspectOutputSpacers(strip6, STRIP6_LEN, 6, scan);
        inspectOutputSpacers(strip7, STRIP7_LEN, 7, scan);

        const uint32_t scanUs = uint32_t(micros() - startedUs);
        SpacerCheck::recordFrame(scan, scanUs);
    }
}
#endif

// Health line (recovery): every 5 s, print free heap, the lowest it has been,
// the largest free block, the least free stack each task has had (bytes), and a
// full heap-integrity check, so memory corruption or a stack overflow shows up
// in the serial log before (or as) the LEDs go wrong. Off by default (adding it
// changes the build); enable with -DCUBINA_HEALTH_LOG=1 when investigating.
#ifndef CUBINA_HEALTH_LOG
#define CUBINA_HEALTH_LOG 0
#endif
#if CUBINA_HEALTH_LOG
#include <esp_heap_caps.h>
static void logHealth() {
    static uint32_t last = 0, frames = 0;
    const uint32_t now = millis();
    ++frames;
    if (uint32_t(now - last) < 5000) return;
    const float fps = frames * 1000.0f / uint32_t(now - last);
    last = now;
    frames = 0;
    const TaskHandle_t uart = xTaskGetHandle("UARTReceiver");
    const bool intact = heap_caps_check_integrity_all(true);
    Serial.printf("HEALTH t=%lus fps=%.1f heap=%u min=%u largest=%u dma=%u renderStack=%u uartStack=%d heap=%s\n",
                  (unsigned long)(now / 1000), fps, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_DMA),
                  (unsigned)uxTaskGetStackHighWaterMark(nullptr),
                  uart ? int(uxTaskGetStackHighWaterMark(uart)) : -1, intact ? "OK" : "corrupt");
}

// Where the time goes (tools/cube_survey.py). A line typed over
// USB is a command:
//   time:1, time:0   one time line a second, on or off (off at power-on)
//   manage, go:<n>, music:<n>, input:<n>, next, remix, guest   as on the owner page; guest = random play
// A frame is: draw (the card's own work, with any wait of its own), idle (the
// 60 a second limit) and send (FastLED). worst = the longest frame.
static struct FrameTimes {
    bool on = false;
    uint32_t since = 0, end = 0, frames = 0, draw = 0, idle = 0, send = 0, worst = 0;
} frameTimes;

static void readUsb() {
    static char line[16];
    static uint8_t used = 0;
    while (Serial.available() > 0) {
        const char c = char(Serial.read());
        if (c != '\n' && c != '\r') {
            if (used < sizeof(line)) line[used++] = c;  // too long: dropped below
            continue;
        }
        const bool whole = used && used < sizeof(line);
        if (whole) line[used] = 0;
        used = 0;
        if (!whole) continue;
        if (!strncmp(line, "time:", 5)) {
            frameTimes = FrameTimes();
            frameTimes.on = line[5] == '1';
            frameTimes.since = frameTimes.end = micros();
        }
#if CUBINA_WEB_REMOTE
        else if (!strncmp(line, "go:", 3) || !strncmp(line, "music:", 6) || !strncmp(line, "input:", 6) || !strncmp(line, "pattern:", 8) || !strcmp(line, "manage") || !strcmp(line, "next") || !strcmp(line, "remix") ||
                 !strcmp(line, "guest")) WebRemote::usbCommand(line);
#endif
    }
}

static void addFrameTime(uint32_t drawn, uint32_t sending) {
    FrameTimes &t = frameTimes;
    const uint32_t now = micros();
    ++t.frames;
    t.draw += drawn - t.end;
    t.idle += sending - drawn;
    t.send += now - sending;
    if (uint32_t(now - t.end) > t.worst) t.worst = now - t.end;
    t.end = now;
    const uint32_t span = now - t.since;
    if (span < 1000000) return;
    const float each = 1000.0f * t.frames;
    Serial.printf("TIME fps=%.1f draw=%.1f idle=%.1f send=%.1f worst=%.1f\n",
                  t.frames * 1e6f / span, t.draw / each, t.idle / each, t.send / each, t.worst / 1000.0f);
    t.frames = t.draw = t.idle = t.send = t.worst = 0;
    t.since = now;
}
#endif

void showCube () {
#if CUBINA_HEALTH_LOG
    const uint32_t drawn = micros();
    logHealth();
    readUsb();
#endif
    // This function runs on the animation task. Before showing another frame,
    // act on remote mode demands and the held gamepad Home button.
    // An app exit unwinds to the launcher before the next frame is sent.
    CubeSystem::frameCheckpoint();

    // Remember the start of the previous LED transmission. The unsigned
    // subtraction below also handles the micros() counter wrapping around.
    static uint32_t lastShow = 0;
    const uint32_t elapsed = uint32_t (micros () - lastShow);

    // Allow at most one frame start per 16,667 us (approximately 60 Hz).
    // Rendering and the previous LED transfer have already used some of that
    // interval. Wait only for the portion that remains.
    if (elapsed < 16667) {
        const uint32_t remaining = 16667 - elapsed;

        // Yield whole milliseconds so other tasks can run while we wait.
        if (remaining >= 1000) {
            delay (remaining / 1000);
        }

        // Measure again: delay() may have waited longer than requested.
        // Use a short microsecond delay only if time still remains.
        const uint32_t waited = uint32_t (micros () - lastShow);

        if (waited < 16667) {
            delayMicroseconds (16667 - waited);
        }
    }

    // Record the start before transmitting. LED-transfer time is part of
    // the frame budget; it is not added to a fresh 16,667-us wait afterward.
#if CUBINA_CHECK_SPACERS
    // Read the actual CRGB spacer entries after the frame-rate wait, directly
    // before handing this frame to FastLED. Do not clear or "repair" them.
    // No serial I/O, allocation, yield, mutex or driver instrumentation occurs.
    inspectDesktopSpacers();
#endif
    lastShow = micros ();
    FastLED.show ();
#if CUBINA_HEALTH_LOG
    if (frameTimes.on) addFrameTime(drawn, lastShow);
#endif
}


#if CUBINA_WEB_REMOTE
// Phone remote brightness: the only path from the page to FastLED. The
// result is clamped to BRIGHTNESS (RemoteLimits.h); setMaxPowerInMilliWatts
// above is untouched, so the power cap still trims frames on top of it.
static_assert(RemoteLimits::brightnessFromPercent(100, BRIGHTNESS) == BRIGHTNESS,
              "remote 100% must equal the ceiling, never more");
void applyRemoteBrightnessPercent(uint8_t percent) {
  uint8_t b = RemoteLimits::brightnessFromPercent(percent, BRIGHTNESS);
  if (b > BRIGHTNESS) b = BRIGHTNESS;
  if (FastLED.getBrightness() != b) FastLED.setBrightness(b);
}

// Estimated current for the frame now in the LED arrays, from FastLED's
// power model (5 V WS2812 mW). BurnCube: the 24 V bulbs draw 1440/210 of
// that (same conversion as POWER_CAP_FASTLED_MW); dark chips ~1 mA each.
void estimateRemotePower(uint8_t &ceiling, uint8_t &set, uint8_t &applied,
                         float &litAmps, float &darkAmps) {
  ceiling = BRIGHTNESS;
  set = FastLED.getBrightness();
  uint32_t colorMw = 0, leds = 0;
#ifdef HARDWARE_BURNCUBE
  for (uint8_t n = 0; n < 8; ++n) {
      if (!kBurnLines[n].poles) continue;
      colorMw += calculate_unscaled_power_mW(kLinePixels[n], lineLen(n)) - 5u * lineLen(n);
      leds += lineLen(n);
  }
  applied = calculate_max_brightness_for_power_mW(set, POWER_CAP_FASTLED_MW);
  const float realMw = float(colorMw) * applied / 256.0f * (1440.0f / 210.0f);
  litAmps = realMw / 24.0f / 1000.0f;
#else
  CRGB *const strips[8] = {strip0, strip1, strip2, strip3, strip4, strip5, strip6, strip7};
  const uint16_t lens[8] = {STRIP0_LEN, STRIP1_LEN, STRIP2_LEN, STRIP3_LEN,
                            STRIP4_LEN, STRIP5_LEN, STRIP6_LEN, STRIP7_LEN};
  for (uint8_t n = 0; n < 8; ++n) {
      colorMw += calculate_unscaled_power_mW(strips[n], lens[n]) - 5u * lens[n];
      leds += lens[n];
  }
  applied = set;  // the desktop has no power cap
  // Desktop: 5 V seed pixels, 15 mA each at full white, so 75 mW where
  // FastLED's model counts 210.
  litAmps = float(colorMw) * applied / 256.0f * (75.0f / 210.0f) / 5.0f / 1000.0f;
#endif
  darkAmps = float(leds) * 0.001f;
}
#endif

void clearAll() {
#ifdef HARDWARE_BURNCUBE
    for (uint8_t n = 0; n < 8; ++n) {
        if (kBurnLines[n].poles) fill_solid(kLinePixels[n], lineLen(n), CRGB::Black);
    }
#else
  fill_solid(strip0, STRIP0_LEN, CRGB::Black);
  fill_solid(strip1, STRIP1_LEN, CRGB::Black);
  fill_solid(strip2, STRIP2_LEN, CRGB::Black);
  fill_solid(strip3, STRIP3_LEN, CRGB::Black);
  fill_solid(strip4, STRIP4_LEN, CRGB::Black);
  fill_solid(strip5, STRIP5_LEN, CRGB::Black);
  fill_solid(strip6, STRIP6_LEN, CRGB::Black);
  fill_solid(strip7, STRIP7_LEN, CRGB::Black);
#endif
}

void seedAllRng() {
  uint32_t seed = esp_random();
  random16_set_seed(seed);
  random16_add_entropy(esp_random()); 
  srand(seed);
  randomSeed(seed); 
}

IRAM_ATTR void setVoxel(uint8_t x, uint8_t y, uint8_t z, const CRGB& c) {
  if (x >= RNDR_X || y >= RNDR_Y || z >= RNDR_Z) return;

  MappedPixel m = mapXYZ(x, y, z);
  if (!m.ok) return;

#ifdef HARDWARE_BURNCUBE
  kLinePixels[m.strip][m.index] = c;
#else
  switch (m.strip) {
    case 0: strip0[m.index] = c; break; case 1: strip1[m.index] = c; break;
    case 2: strip2[m.index] = c; break; case 3: strip3[m.index] = c; break;
    case 4: strip4[m.index] = c; break; case 5: strip5[m.index] = c; break;
    case 6: strip6[m.index] = c; break; case 7: strip7[m.index] = c; break;
  }
#endif
}

IRAM_ATTR CRGB getVoxel(uint8_t x, uint8_t y, uint8_t z) {
  if (x >= RNDR_X || y >= RNDR_Y || z >= RNDR_Z) return CRGB::Black;

  MappedPixel m = mapXYZ(x, y, z);
  if (!m.ok) return CRGB::Black;

#ifdef HARDWARE_BURNCUBE
  return kLinePixels[m.strip][m.index];
#else
  switch (m.strip) {
    case 0: return strip0[m.index]; case 1: return strip1[m.index];
    case 2: return strip2[m.index]; case 3: return strip3[m.index];
    case 4: return strip4[m.index]; case 5: return strip5[m.index];
    case 6: return strip6[m.index]; case 7: return strip7[m.index];
  }
#endif
  return CRGB::Black;
}

void debugVoxel(uint8_t x, uint8_t y, uint8_t z) {
  MappedPixel m = mapXYZ(x, y, z);
  Serial.printf("xyz(%d,%d,%d) -> ", x, y, z);
  if (!m.ok) Serial.println("invalid");
  else Serial.printf("strip %d phys %d\n", m.strip, m.index);
}

void getPerimeterCoords(uint8_t p, uint8_t& u, uint8_t& w) {
#ifdef TARGET_2026_CUBOID
    // 10x10 perimeter mapping (36 LEDs around the ring)
    if (p < 9) {
        u = p;
        w = 0;
    } // Face 1
    else if (p < 18) {
        u = 9;
        w = p - 9;
    } // Face 2 (Bend 1)
    else if (p < 27) {
        u = 9 - (p - 18);
        w = 9;
    } // Face 3 (Bend 2)
    else {
        u = 0;
        w = 9 - (p - 27);
    } // Face 4 (Bend 3)
#else
    // 16x16 perimeter mapping (60 LEDs around the ring)
    if (p < 15)      { u = p; w = 0; } 
    else if (p < 30) { u = 15; w = p - 15; } 
    else if (p < 45) { u = 15 - (p - 30); w = 15; } 
    else             { u = 0; w = 15 - (p - 45); }
#endif
}

void fadeAll(uint8_t fadeAmt) {
#ifdef HARDWARE_BURNCUBE
    for (uint8_t n = 0; n < 8; ++n) {
        if (kBurnLines[n].poles) fadeToBlackBy(kLinePixels[n], lineLen(n), fadeAmt);
    }
#else
  fadeToBlackBy(strip0, STRIP0_LEN, fadeAmt);
  fadeToBlackBy(strip1, STRIP1_LEN, fadeAmt);
  fadeToBlackBy(strip2, STRIP2_LEN, fadeAmt);
  fadeToBlackBy(strip3, STRIP3_LEN, fadeAmt);
  fadeToBlackBy(strip4, STRIP4_LEN, fadeAmt);
  fadeToBlackBy(strip5, STRIP5_LEN, fadeAmt);
  fadeToBlackBy(strip6, STRIP6_LEN, fadeAmt);
  fadeToBlackBy(strip7, STRIP7_LEN, fadeAmt);
#endif
}

// ========================================================
//        Slow wiring loop (build env "wiring" only)
// ========================================================
// Recovery check: a slow, endlessly repeating sequence that uses only this
// file. It never starts CubeSystem, the UART link, the audio deck or any
// animation, and it sends frames with FastLED.show() directly, so only the LED
// outputs, the 3D mapping and the wiring are exercised. Every step is announced
// on the serial monitor (115200).
#if CUBINA_WIRING_LOOP
namespace {
    void wiringShow() { FastLED.show(); }

    void wiringHold(uint32_t ms) {
        // Keep re-sending the same frame: a frame that degrades while held
        // points at the data line, not the code.
        const uint32_t start = millis();
        while (uint32_t(millis() - start) < ms) {
            wiringShow();
            delay(50);
        }
    }

    void wiringStep(const char *text) {
        Serial.println(text);
    }

    // One fixed order everywhere: R O Y G B I V W, so a color always names the
    // same position: plane 0-7 and again 8-15, and output 0-7.
    const CRGB wiringColors[8] = {CRGB(255, 0, 0), CRGB(255, 80, 0), CRGB(255, 200, 0), CRGB(0, 255, 0),
                                  CRGB(0, 0, 255), CRGB(70, 0, 255), CRGB(190, 0, 255), CRGB(160, 160, 160)};
    const char *const wiringColorNames[8] = {"red", "orange", "yellow", "green", "blue", "indigo", "violet", "white"};
    const CRGB wiringRed = CRGB(255, 0, 0), wiringGreen = CRGB(0, 255, 0), wiringBlue = CRGB(0, 0, 255);

    void wiringPlane(char axis, uint8_t at, CRGB color) {
        for (uint8_t a = 0; a < CUBE_SIZE; ++a)
            for (uint8_t b = 0; b < CUBE_SIZE; ++b) {
                if (axis == 'x') setVoxel(at, a, b, color);
                else if (axis == 'y') setVoxel(a, at, b, color);
                else setVoxel(a, b, at, color);
            }
    }

    void wiringSweep(char axis, const char *title) {
        Serial.println(title);
        for (uint8_t at = 0; at < CUBE_SIZE; ++at) {
            clearAll();
            wiringPlane(axis, at, wiringColors[at % 8]);
            Serial.printf("   %c = %u (%s)\n", axis, at, wiringColorNames[at % 8]);
            wiringHold(1500);
        }
    }
}

void runWiringLoopForever() {
    FastLED.setBrightness(BRIGHTNESS);
    for (uint32_t round = 1;; ++round) {
        Serial.printf("\n=== Wiring loop round %lu ===\n", (unsigned long)round);

        wiringStep("Step 1: all off (10 s). Nothing at all should light, spacers included. Any flash = data/ground/power problem.");
        clearAll();
        wiringHold(10000);

        wiringStep("Step 2: test pattern (10 s). 16 X planes, R O Y G B I V W twice (x=0..7, x=8..15). Spacers must stay dark.");
        clearAll();
        for (uint8_t x = 0; x < CUBE_SIZE; ++x) wiringPlane('x', x, wiringColors[x % 8]);
        wiringHold(10000);

        wiringSweep('x',
                    "Step 3: X sweep, one plane at a time, 1.5 s each (x = 0..15), colored R O Y G B I V W twice.");
        wiringSweep('y',
                    "Step 4: Y sweep, one plane at a time, 1.5 s each (y = 0..15), colored R O Y G B I V W twice.");
        wiringSweep('z',
                    "Step 5: Z sweep, one layer at a time, 1.5 s each (z = 0..15), colored R O Y G B I V W twice.");

        wiringStep("Step 6: solid red, green, blue (4 s each), every light through the mapping. Checks color order; spacers dark.");
        for (int c = 0; c < 3; ++c) {
            clearAll();
            const CRGB solid[3] = {wiringRed, wiringGreen, wiringBlue};
            static const char *const solidNames[3] = {"red", "green", "blue"};
            for (uint8_t z = 0; z < CUBE_SIZE; ++z) wiringPlane('z', z, solid[c]);
            Serial.printf("   %s\n", solidNames[c]);
            wiringHold(4000);
        }

#ifndef HARDWARE_BURNCUBE
        wiringStep("Step 7: raw outputs, no mapping. Outputs 0..7 in R O Y G B I V W; each chain fills LED by LED over 8 s, then holds 3 s. Spacers will light here (expected).");
        CRGB *const strips[8] = {strip0, strip1, strip2, strip3, strip4, strip5, strip6, strip7};
        const uint16_t lengths[8] = {STRIP0_LEN, STRIP1_LEN, STRIP2_LEN, STRIP3_LEN,
                                     STRIP4_LEN, STRIP5_LEN, STRIP6_LEN, STRIP7_LEN};
        const uint8_t pins[8] = {PIN_0, PIN_1, PIN_2, PIN_3, PIN_4, PIN_5, PIN_6, PIN_7};
        for (int s = 0; s < 8; ++s) {
            clearAll();
            Serial.printf("   output %d (GPIO %u), %u LEDs, %s\n", s, pins[s], lengths[s], wiringColorNames[s]);
            const uint32_t start = millis();
            for (;;) {
                const uint32_t t = uint32_t(millis() - start);
                const uint16_t lit = uint16_t(min<uint32_t>(lengths[s], uint32_t(lengths[s]) * t / 8000));
                for (uint16_t i = 0; i < lit; ++i) strips[s][i] = wiringColors[s];
                wiringShow();
                if (lit >= lengths[s]) break;
                delay(20);
            }
            wiringHold(3000);
        }
#endif
        clearAll();
        wiringShow();
    }
}
#endif
