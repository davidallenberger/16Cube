#pragma once
// Piano: the keys held on the tablet and the bars of light they send up the
// cube. Pure logic, no clock or drawing, so tests/piano_test.cpp runs all of
// it. Notes are MIDI numbers, 21 to 108.
#include <stdint.h>
#include <string.h>

namespace PianoLogic {
    constexpr int KEYS = 88, FIRST = 21, LAST = 108, HEX_CHARS = KEYS / 4;

    // "keys:<lowest shown>:<highest shown>:<22 hex digits>", every key held,
    // four to a digit from the lowest note, its lowest bit first.
    struct Held {
        uint32_t bits[3] = {0, 0, 0};
        uint8_t low = 48, high = 72;
        bool on(int key) const { return bits[key >> 5] >> (key & 31) & 1; }
        void set(int key) { bits[key >> 5] |= 1UL << (key & 31); }
        bool any() const { return bits[0] | bits[1] | bits[2]; }
    };

    inline bool number(const char *&p, int &out) {
        out = 0;
        int digits = 0;
        for (; *p >= '0' && *p <= '9' && digits < 3; ++p, ++digits) out = out * 10 + (*p - '0');
        return digits && *p++ == ':';
    }

    inline bool parse(const char *text, Held &out) {
        if (strncmp(text, "keys:", 5)) return false;
        const char *p = text + 5;
        int low, high;
        if (!number(p, low) || !number(p, high) || low < FIRST || high > LAST || high - low < 12) return false;
        Held h;
        h.low = uint8_t(low);
        h.high = uint8_t(high);
        for (int i = 0; i < HEX_CHARS; ++i) {
            const char c = p[i];
            const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
            if (v < 0) return false;
            for (int b = 0; b < 4; ++b)
                if (v >> b & 1) h.set(i * 4 + b);
        }
        if (p[HEX_CHARS]) return false;
        out = h;
        return true;
    }

    // Between the web task and the cube, under WebRemote's lock. A tap
    // shorter than a frame still counts, as on the game pad.
    struct Inbox {
        Held held;
        uint32_t struck[3] = {0, 0, 0};
        void update(const Held &now) {
            for (int i = 0; i < 3; ++i) struck[i] |= now.bits[i] & ~held.bits[i];
            held = now;
        }
        // down: keys to show as held; hit: struck since the last call.
        void take(Held &down, Held &hit) {
            down = hit = held;
            for (int i = 0; i < 3; ++i) {
                hit.bits[i] = struck[i];
                down.bits[i] |= struck[i];
                struck[i] = 0;
            }
        }
        void clear() { *this = Inbox(); }
    };

    // A bar grows from the floor while its key is down, then floats away.
    struct Bar {
        uint32_t start, end;
        uint8_t key, place;  // place: 0 left to 255 right of the keys shown
        bool open;
    };
    constexpr int MAX_BARS = 48;
    struct Bars {
        Bar bar[MAX_BARS];
        int count;
        void clear() { count = 0; }

        // light: how long a bar takes to rise one light. Two at least, so
        // the quickest tap can be seen.
        void close(Bar &b, uint32_t now, uint32_t light) {
            b.open = false;
            b.end = now - b.start < 2 * light ? b.start + 2 * light : now;
        }
        void update(const Held &down, const Held &hit, uint32_t now, uint32_t light, int height) {
            int kept = 0;
            for (int i = 0; i < count; ++i) {
                Bar &b = bar[i];
                if (b.open && (!down.on(b.key) || hit.on(b.key))) close(b, now, light);
                if (b.open || int32_t(now - b.end) < int32_t(light * height)) bar[kept++] = b;
            }
            count = kept;
            for (int k = 0; k < KEYS; ++k) {
                if (!hit.on(k)) continue;
                if (count == MAX_BARS) {
                    memmove(bar, bar + 1, sizeof(Bar) * (MAX_BARS - 1));
                    --count;
                }
                int at = (k + FIRST - down.low) * 255 / (down.high - down.low);
                at = at < 0 ? 0 : at > 255 ? 255 : at;
                bar[count++] = {now, now, uint8_t(k), uint8_t(at), true};
            }
        }
    };
    // The lights a bar covers now: bottom to top, both included.
    inline void span(const Bar &b, uint32_t now, uint32_t light, int &bottom, int &top) {
        bottom = b.open || int32_t(now - b.end) < 0 ? 0 : int((now - b.end) / light);
        top = int((now - b.start) / light);
    }
}
