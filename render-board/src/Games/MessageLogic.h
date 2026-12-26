#pragma once
// The message page's rules (owner, 2026-12-20), without drawing or hardware,
// so the host test can check them.
//
// The page sends   msg:<size>:<color>:<background>:<palette>:<body>
//   size        0 Big (1.5x font, 12 lights tall), 1 Full (2x, 16 tall)
//   color       0..TEXT_COLORS-1 plain, white last; then the PALETTES, flowing
//               through the letters (owner, 2026-12-26)
//   background  0..BACKGROUNDS-1 (the last is Off)
//   palette     0..PALETTES-1, the background's
//   body        ASCII text; a picture is `<turn><number>`, the number from
//               PICTURES, the turn "" (still), "R" or "L" (clockwise or
//               counterclockwise), each optionally after "C" (shimmer).
// "now:" with no body is only a new background, with no text up (parseLook).
// Anything else is refused, so the cube never shows Hebrew, the Star of
// David, or frames picked one by one, whatever is sent.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace MessageLogic {

struct Picture {
    const char *name;
    uint8_t first, count;  // the frames, first .. first + count - 1
};

// Page order. TouchPadPage.h lists the same names; the host test compares.
static const Picture PICTURES[] = {
    {"Pac-Man", 1, 3},      {"Ms. Pac-Man", 4, 3},    {"Pinky", 7, 4},
    {"Blinky", 11, 4},      {"Inky", 15, 4},          {"Clyde", 33, 4},
    {"Scared ghost", 19, 2}, {"Heart", 21, 1},        {"Yin-yang", 22, 1},
    {"Peace", 23, 1},       {"Mushroom", 24, 1},      {"Music notes", 25, 1},
    {"Heart note", 26, 1},  {"Burning Man", 27, 1},   {"Om", 28, 1},
    {"Pizza", 30, 1},       {"Smiley", 31, 1},        {"Cocktail", 32, 1},
    {"Speaker", 37, 4},     {"Acid smiley", 41, 4},   {"Dancer", 45, 4},
    {"Magic mushroom", 49, 4}, {"Eye", 53, 4},        {"Lightning", 57, 4},
    {"Lotus", 61, 4},       {"Eighth notes", 65, 4},  {"Playa sun", 69, 4},
    {"Headphones", 77, 4},    {"Heartbeat", 81, 4},
    {"Butterfly", 85, 4},   {"Pinwheel", 89, 4},      {"Eggplant", 93, 1},
    {"Peach", 94, 1},
    {"Fire", 73, 1}, {"Party popper", 74, 1}, {"Poop", 75, 1}, {"Party face", 76, 1},
    {"Tears of joy", 95, 1}, {"Rolling laugh", 96, 1}, {"Smiling eyes", 97, 1},
    {"Smiling with hearts", 98, 1}, {"Heart eyes", 99, 1}, {"Blowing a kiss", 100, 1},
    {"Winking", 101, 1}, {"Star-struck", 102, 1},
};
constexpr int PICTURE_COUNT = sizeof(PICTURES) / sizeof(PICTURES[0]);
constexpr int BACKGROUNDS = 8, PALETTES = 7, OFF = BACKGROUNDS - 1;
constexpr int TEXT_COLORS = 9;
// Letters and pictures together, in any mix (owner, 2026-12-21). Forty at
// Full size go by in about a minute on the desktop cube.
constexpr int MAX_TEXT = 40;
// What the page shows when nobody has written anything (owner, 2026-12-26):
// Ms. Pac-Man, CUBINA, Ms. Pac-Man. Nobody sent it, so it is never saved.
static const char STARTER[] = "`1` CUBINA `1`";
// The longest page message ("msg:1:15:7:6:" and 40 of "`CR42`") and the
// longest text it compiles to (40 of "`CR(100.101.102.103)`").
constexpr int MAX_HEAD = 13, MAX_WIRE = MAX_HEAD + MAX_TEXT * 6, MAX_OUT = MAX_TEXT * 21;

struct Settings {
    uint8_t size = 1, color = TEXT_COLORS, background = OFF, palette = 0;
    bool live = false;  // "now:", goes on from where it is, not "msg:", from the start
};

inline int letterWidth(uint8_t size) { return size ? 16 : 12; }

// The settings in front of the body. The body, or nullptr if anything is off.
inline const char *parseHead(const char *msg, Settings &s) {
    const bool live = !strncmp(msg, "now:", 4);
    if (!live && strncmp(msg, "msg:", 4)) return nullptr;
    unsigned v[4];
    int used = 0;
    if (sscanf(msg + 4, "%1u:%2u:%1u:%1u:%n", &v[0], &v[1], &v[2], &v[3], &used) != 4 || !used) return nullptr;
    if (v[0] > 1 || v[1] >= unsigned(TEXT_COLORS + PALETTES) || v[2] >= unsigned(BACKGROUNDS) ||
        v[3] >= unsigned(PALETTES)) return nullptr;
    s.live = live;
    s.size = uint8_t(v[0]); s.color = uint8_t(v[1]); s.background = uint8_t(v[2]);
    s.palette = uint8_t(v[3]);
    return msg + 4 + used;
}

// A background with no text over it (owner, 2026-12-26).
inline bool parseLook(const char *msg, Settings &s) {
    Settings got;
    const char *body = parseHead(msg, got);
    if (!body || *body || !got.live) return false;
    s = got;
    return true;
}

// Turns a page message into the text the scroller reads, with its settings
// and its width in columns. False, and nothing written, if anything is off.
inline bool compile(const char *msg, Settings &s, char *out, size_t room, int &columns) {
    Settings got;
    const char *p = parseHead(msg, got);
    if (!p) return false;
    size_t n = 0;
    int count = 0, width = 0;
    auto put = [&](const char *t) {
        const size_t k = strlen(t);
        if (n + k >= room) return false;
        memcpy(out + n, t, k);
        n += k;
        return true;
    };
    while (*p) {
        const unsigned char c = (unsigned char)*p;
        if (c != '`') {
            if (c < 32 || c > 126) return false;
            if (++count > MAX_TEXT) return false;
            const char one[2] = {char(c), 0};
            if (!put(one)) return false;
            width += letterWidth(got.size);
            ++p;
            continue;
        }
        // A picture: `[C][R|L]<number>`
        ++p;
        bool shimmer = false;
        char turn = 0;
        if (*p == 'C') { shimmer = true; ++p; }
        if (*p == 'R' || *p == 'L') turn = *p++;
        if (*p < '0' || *p > '9') return false;
        int number = 0, digits = 0;
        while (*p >= '0' && *p <= '9' && digits < 3) number = number * 10 + (*p++ - '0'), ++digits;
        if (*p++ != '`' || number >= PICTURE_COUNT || ++count > MAX_TEXT) return false;
        const Picture &pic = PICTURES[number];
        char t[48];
        int k = snprintf(t, sizeof(t), "`%s%s", shimmer ? "C" : "", turn == 'R' ? "R" : turn == 'L' ? "L" : "");
        if (pic.count == 1) {
            k += snprintf(t + k, sizeof(t) - k, "%u`", unsigned(pic.first));
        } else {
            k += snprintf(t + k, sizeof(t) - k, "(");
            for (int f = 0; f < pic.count; ++f) k += snprintf(t + k, sizeof(t) - k, f ? ".%u" : "%u", unsigned(pic.first + f));
            snprintf(t + k, sizeof(t) - k, ")`");
        }
        if (!put(t)) return false;
        width += 16;
    }
    if (!count) return false;
    out[n] = 0;
    s = got;
    columns = width;
    return true;
}

// The message goes around until stopped (owner, 2026-12-21). It comes in at
// one corner and leaves before it comes in again, so each side sees all of
// it, in order, each time. The scroller leaves one letter's width of space after the text;
// this many spaces more keep the end from showing beside the beginning.
constexpr int MAX_LEAD = 8;
inline int leadSpaces(uint8_t size, int perimeter) {
    const int w = letterWidth(size), n = (perimeter + w - 1) / w - 1;
    return n > MAX_LEAD ? MAX_LEAD : n;
}

// Where the text goes on after an edit while it moves. pos was its place in
// oldTotal columns; now it has columns of text in total. Letters already on
// the cube stay put and the last one is always in sight, at the corner where
// text comes in or farther along; it never jumps back.
inline int livePosition(int pos, int oldTotal, int columns, int total) {
    if (oldTotal > 0) pos %= oldTotal;
    return pos < columns - 1 || pos >= total ? columns - 1 : pos;
}

}  // namespace MessageLogic
