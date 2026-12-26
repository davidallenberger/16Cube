#include "Message.h"
#include "../TouchPad.h"
#include "MessageLogic.h"
#include "CubeCore.h"
#include "Icons.h"
#include "Letters.h"
#include "UARTReceiver.h"
#if CUBINA_WEB_REMOTE
#include "WebRemote.h"
#endif

// Message (owner, 2026-12-20). The cube's own text scroller draws it, so it
// looks like every other message on the cube; this file only picks the
// settings and keeps a background moving between messages.
namespace {
    using MessageLogic::Settings;

    // Plain text colors at full value (rule 19), white last (owner,
    // 2026-12-26); after them come the PALETTES, flowing.
    const CRGB TEXT[MessageLogic::TEXT_COLORS] = {
        CRGB(255, 0, 0),   CRGB(255, 110, 0), CRGB(255, 230, 0), CRGB(0, 255, 40),
        CRGB(0, 220, 255),   CRGB(0, 40, 255),  CRGB(150, 0, 255), CRGB(255, 0, 140), CRGB(255, 255, 255)};
    const char *const TEXT_NAMES[MessageLogic::TEXT_COLORS] = {
        "red", "orange", "yellow", "green", "cyan", "blue", "purple", "pink", "white"};

    // Moving backgrounds from our shader family; the last is Off.
    const ShaderMode SHADERS[MessageLogic::BACKGROUNDS] = {
        MODE_LINEAR_FLOW, MODE_NOISE_FIELD, MODE_HIPHOTIC, MODE_DISTORTION_WAVES,
        MODE_DISTANCE_FIELD, MODE_SCATTER, MODE_SOAP, MODE_SOLID};
    const char *const SHADER_NAMES[MessageLogic::BACKGROUNDS] = {
        "Flow", "Clouds", "Hiphotic", "Waves", "Lava lamp", "Glitter", "Soap", "Off"};
    const TProgmemRGBPalette16 *const PALETTES[MessageLogic::PALETTES] = {
        &RainbowColors_p, &PartyColors_p, &OceanColors_p, &LavaColors_p,
        &ForestColors_p, &HeatColors_p, &CloudColors_p};
    const char *const PALETTE_NAMES[MessageLogic::PALETTES] = {
        "Rainbow", "Party", "Ocean", "Lava", "Forest", "Heat", "Cloud"};

    // The background is drawn at a quarter, as for every message (the
    // scroller's usual 75 % dimming); the text always at full.
    constexpr uint8_t DIM_PERCENT = 75;
#ifdef HARDWARE_BURNCUBE
    constexpr uint8_t STEP_MS = 150;  // the big cube's text speed (TestDemo)
#else
    constexpr uint8_t STEP_MS = 95;
#endif

    CRGBPalette16 backgroundPalette(const Settings &s) {
        return s.background == MessageLogic::OFF ? CRGBPalette16(CRGB::Black) : CRGBPalette16(*PALETTES[s.palette]);
    }

    // Text has to be readable: the same colors at full value, and the next
    // color in place of black (Lava and Heat have some).
    CRGBPalette16 textPalette(uint8_t index) {
        CRGBPalette16 p = *PALETTES[index];
        for (int i = 15; i >= 0; --i) p[i] = p[i] ? PaletteUtils::fullValue(p[i]) : p[(i + 1) % 16];
        return p;
    }
    const char *paletteName(ShaderMode mode, uint8_t index) {
        return mode == MODE_SOLID ? "none" : mode == MODE_HIPHOTIC ? "its own" : PALETTE_NAMES[index];
    }

    // The sides and the top and bottom, like the scroller between letters.
    void drawBackground(TextureState &bg) {
        const uint8_t keep = 255 - DIM_PERCENT * 255 / 100;
        for (uint8_t i = 0; i < RNDR_X; ++i) {
            for (uint8_t j = 0; j < RNDR_Y; ++j) {
                CRGB top = bg.getColor(i, j, RNDR_Z - 1), bottom = bg.getColor(i, j, 0);
                top.nscale8(keep);
                bottom.nscale8(keep);
                setVoxel(i, j, RNDR_Z - 1, top);
                setVoxel(i, j, 0, bottom);
            }
        }
        for (int p = 0; p < RNDR_PERIMETER; ++p) {
            uint8_t u, w;
            getPerimeterCoords(p, u, w);
            for (uint8_t h = 0; h < 16; ++h) {
                CRGB c = bg.getColor(u, w, h);
                c.nscale8(keep);
                setVoxel(u, w, h, c);
            }
        }
    }

    // Nothing written and no background: a dim rainbow moves through the top
    // and bottom layers, so the cube never looks dead (owner, 2026-12-26).
    void drawWaiting(TextureState &rainbow) {
        const uint8_t keep = 255 - DIM_PERCENT * 255 / 100;
        for (uint8_t x = 0; x < RNDR_X; ++x) {
            for (uint8_t y = 0; y < RNDR_Y; ++y) {
                for (uint8_t z : {uint8_t(0), uint8_t(RNDR_Z - 1)}) {
                    CRGB c = rainbow.getColor(x, y, z);
                    c.nscale8(keep);
                    setVoxel(x, y, z, c);
                }
            }
        }
    }

    // A digit 12 lights tall in the middle of each side, read the same way
    // as the scroller's letters.
    void drawDigit(char digit, const CRGB &color) {
        const int side = RNDR_PERIMETER / 4, left = (side - 12) / 2;
        for (int p = 0; p < RNDR_PERIMETER; ++p) {
            const int x = side - 1 - p % side - left;  // letters run toward lower p
            if (x < 0 || x >= 12) continue;
            uint8_t u, w;
            getPerimeterCoords(p, u, w);
            for (int row = 0; row < 12; ++row) {
                const uint8_t bits = readableFont[digit * 8 + row * 2 / 3];
                if (bits & (1 << (7 - x * 2 / 3))) setVoxel(u, w, 15 - 2 - row, color);
            }
        }
    }

    bool isShowing = false;
    uint32_t firstEndMs = 0;  // when the first time around ends
    uint32_t stepsLeft = 0;   // in the first time around

    // One step of the text at the page's speed.
    uint16_t stepMs() {
#if CUBINA_WEB_REMOTE
        return uint16_t(STEP_MS * 100 / WebRemote::messageSpeed());
#else
        return STEP_MS;
#endif
    }

    // The scroller asks this once a step, so the slider moves the end too.
    // Drawing time counts as part of the step, so 400 % really is.
    uint32_t steppedMs = 0;
    uint16_t nextStep() {
        const uint32_t ms = stepMs(), now = millis(), spent = now - steppedMs;
        if (stepsLeft) firstEndMs = now + --stepsLeft * ms;
        const uint16_t wait = spent < ms ? uint16_t(ms - spent) : 1;
        steppedMs = now + wait;
        return wait;
    }

    // The text now going around, for an edit while it moves.
    Letters::Place place;
    int placeTotal = 0;
    uint32_t placeText = 0;
    uint32_t textKey(const char *t, uint8_t size) {
        uint32_t h = 2166136261u + size;
        while (*t) h = (h ^ uint8_t(*t++)) * 16777619u;
        return h;
    }

    // The page's Stop or a newer message ends the one showing.
    bool interrupted() {
#if CUBINA_WEB_REMOTE
        // The idle minute never cuts off a long message's first time around.
        if (stepsLeft && int32_t(firstEndMs - millis()) > int32_t(PlaySession::SHOW_MS)) WebRemote::keepPlaying();
        return WebRemote::messageWaiting();
#else
        return false;
#endif
    }

    void publish(bool up) {
#if CUBINA_WEB_REMOTE
        WebRemote::publishMessage(up);
#else
        (void)up;
#endif
    }

    // Tidies up however the message ends: leaving the app throws AppExit.
    struct Showing {
        Showing() { isShowing = true; }
        ~Showing() {
            isShowing = false;
            Letters::stopWhen = nullptr;
            Letters::stepDelay = nullptr;
            Letters::place = nullptr;
#if CUBINA_WEB_REMOTE
            if (WebRemote::messageWaiting(true)) return;  // the next one is up at once
#endif
            publish(false);
        }
    };

    // text has room for MAX_LEAD more letters.
    void show(char *text, const Settings &s, int columns) {
        const float scale = s.size ? 2.0f : 1.5f;
        const int lead = MessageLogic::leadSpaces(s.size, RNDR_PERIMETER);
        const int total = columns + (lead + 1) * MessageLogic::letterWidth(s.size);
        const uint32_t key = textKey(text, s.size);
        if (!s.live) place = Letters::Place();
        else if (key != placeText || total != placeTotal)
            place.position = MessageLogic::livePosition(place.position, placeTotal, columns, total);
        placeText = key;
        placeTotal = total;
        stepsLeft = uint32_t(total - place.position);
        const uint32_t runMs = stepsLeft * stepMs();
        firstEndMs = millis() + runMs;
        const Showing guard;
        // Every color choice is named on serial (palette rule); while someone
        // types, only when the look changes.
        static Settings named;
        static bool any = false;
        const bool same = any && s.live && s.size == named.size && s.color == named.color &&
                          s.background == named.background && s.palette == named.palette ;
        named = s;
        any = true;
        const bool plain = s.color < MessageLogic::TEXT_COLORS;
        const uint8_t flowing = plain ? 0 : s.color - MessageLogic::TEXT_COLORS;
        if (!same) Serial.printf("[Message] \"%s\" size %s, text %s%s, background %s, palette %s, until stopped, %lu s around\n",
                      text, s.size ? "Full" : "Big", plain ? "" : "flowing ",
                      plain ? TEXT_NAMES[s.color] : PALETTE_NAMES[flowing], SHADER_NAMES[s.background],
                      paletteName(SHADERS[s.background], s.palette),
                      (unsigned long)(runMs / 1000));
        const size_t end = strlen(text);
        memset(text + end, ' ', lead);
        text[end + lead] = 0;
        const CRGBPalette16 bgPal = backgroundPalette(s);
        const ShaderMode bgMode = SHADERS[s.background];

        publish(true);
        Letters::stopWhen = interrupted;
        Letters::stepDelay = nextStep;
        Letters::place = &place;
        steppedMs = millis();
        if (!plain) {
            Letters::scrollTextCycles(text, 0, scale, scale, STEP_MS, textPalette(flowing),
                                      MODE_LINEAR_FLOW, bgPal, bgMode, false, DIM_PERCENT, false);
        } else {
            Letters::scrollTextCycles(text, 0, scale, scale, STEP_MS, TEXT[s.color], bgPal, bgMode,
                                      false, DIM_PERCENT, false);
        }
    }
}

bool Message::showing() { return isShowing; }

void Message::run() {
    Serial.println("Starting Message...");
    place = Letters::Place();
    placeTotal = 0;
    Settings last;  // the background keeps moving between messages
    TextureState bg(SHADERS[last.background], backgroundPalette(last), 1.0f);
    TextureState waiting(MODE_LINEAR_FLOW, CRGBPalette16(RainbowColors_p), 1.0f);
    uint32_t then = millis();
    publish(false);
    while (true) {
        const GamepadState pad = RemoteInputs::gamepad(ROLE_MASTER);
        if (pad.connected && pad.miscButtons) return;
#if CUBINA_WEB_REMOTE
        static_assert(MessageLogic::MAX_WIRE <= int(WebRemote::kMaxMessage), "the longest message fits");
        static char in[MessageLogic::MAX_WIRE + 1], text[MessageLogic::MAX_OUT + MessageLogic::MAX_LEAD + 1];
        Settings s;
        int columns = 0;
        if (WebRemote::takeMessage(in, sizeof(in))) {
            if (MessageLogic::compile(in, s, text, MessageLogic::MAX_OUT + 1, columns)) {
                show(text, s, columns);
                if (WebRemote::messageWaiting(true)) continue;  // no blank frame between letters
                last = s;
                bg = TextureState(SHADERS[last.background], backgroundPalette(last), 1.0f);
                bg.phase = place.phase;
                bg.internalPhase = place.finePhase;
                place.position = placeTotal = 0;
            } else if (MessageLogic::parseLook(in, s)) {
                // No text: only the background, moving on from where it is.
                publish(false);
                if (s.background != last.background || s.palette != last.palette)
                    Serial.printf("[Message] no text, background %s, palette %s\n", SHADER_NAMES[s.background],
                                  paletteName(SHADERS[s.background], s.palette));
                const uint32_t phase = bg.phase;
                const float finePhase = bg.internalPhase;
                last = s;
                bg = TextureState(SHADERS[last.background], backgroundPalette(last), 1.0f);
                bg.phase = phase;
                bg.internalPhase = finePhase;
            } else {
                Serial.println("[Message] refused a message that breaks the page's rules");
            }
        }
#endif
        const uint32_t now = millis();
        bg.advance(now - then);
        waiting.advance(now - then);
        then = now;
        clearAll();
        if (last.background == MessageLogic::OFF) drawWaiting(waiting);
        else drawBackground(bg);
        showCube();
        delay(10);
    }
}

void Message::renderIcon(TextureState &) {
    // An H on each side, over a quiet blue band.
    TextureState bg(MODE_LINEAR_FLOW, CRGBPalette16(OceanColors_p), 1.0f);
    drawBackground(bg);
    drawDigit('H', CRGB(255, 230, 0));
}

// ---- The preview's art: one file straight from flash ----
// 4 bytes: version 1, picture count, color count, palette count
// pictures: 256 color codes each, top row first
// colors: r, g, b for each code
// font: the 95 printable characters, 8 rows each
// palettes: 16 r, g, b entries each, in the page's order: the backgrounds',
// then the text's
namespace {
    constexpr size_t HEAD = 4, PICTURES = size_t(NUMBER_OF_ICONS) * ICON_SIZE, COLORS = ICON_COLOR_COUNT * 3,
                     FONT = 95 * 8, PALETTE_BYTES = 2 * MessageLogic::PALETTES * 48;

    uint8_t artByte(size_t i) {
        if (i < HEAD) {
            const uint8_t head[HEAD] = {1, NUMBER_OF_ICONS, ICON_COLOR_COUNT, 2 * MessageLogic::PALETTES};
            return head[i];
        }
        i -= HEAD;
        if (i < PICTURES) return pgm_read_byte(&icons[i / ICON_SIZE][i % ICON_SIZE]);
        i -= PICTURES;
        if (i < COLORS) return iconColorOf(uint8_t(i / 3)).raw[i % 3];
        i -= COLORS;
        if (i < FONT) return readableFont[32 * 8 + i];
        i -= FONT;
        const uint8_t n = uint8_t(i / 48);
        const CRGBPalette16 p = n < MessageLogic::PALETTES ? CRGBPalette16(*PALETTES[n]) : textPalette(n - MessageLogic::PALETTES);
        const CRGB c = p[int(i % 48 / 3)];
        return c.raw[i % 3];
    }
}

size_t Message::artSize() { return HEAD + PICTURES + COLORS + FONT + PALETTE_BYTES; }

size_t Message::art(uint8_t *buffer, size_t room, size_t from) {
    size_t n = 0;
    for (; n < room && from + n < artSize(); ++n) buffer[n] = artByte(from + n);
    return n;
}
