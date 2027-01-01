#pragma once
// Who runs the ambient deck in the phone builds (docs/ideas/WEB_REMOTE.md).
// Pure logic, tested by tests/touch_pad_test.cpp. WebRemote.cpp owns the one
// ShowMode, under its lock. Real milliseconds.
//
//   Show    random play: every animation once, in a new order each time.
//           The cube starts here at power-on.
//   Guest   someone tapped something on the guest page. The cube stays on
//           their animation; a minute without a touch returns to Show.
//   Manage  the owner's page (/admin) is in use. The cube stays put and
//           follows deck order. Half an hour held without a touch returns to
//           Show, in case it was forgotten; with Auto-play on it goes on.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

class ShowMode {
  public:
    enum class Mode : uint8_t { Show, Guest, Manage };
    static constexpr uint32_t GUEST_MS = 60000;
    static constexpr uint32_t MANAGE_MS = 1800000;

    Mode mode() const { return now; }
    bool held() const { return now != Mode::Show && hold; }

    void show() {
        now = Mode::Show;
        hold = false;
    }
    void guest(uint32_t ms) { enter(Mode::Guest, ms); }
    void manage(uint32_t ms) { enter(Mode::Manage, ms); }
    void setHold(bool on) { hold = on; }
    // A guest is looking or playing a game: not idle, but nothing changes.
    void guestActive(uint32_t ms) { if (now == Mode::Guest) usedMs = ms; }

    // True once, when nobody has touched it for too long.
    bool update(uint32_t ms) {
        const bool idle = now == Mode::Guest ? uint32_t(ms - usedMs) > GUEST_MS :
                          now == Mode::Manage && hold && uint32_t(ms - usedMs) > MANAGE_MS;
        if (idle) show();
        return idle;
    }

  private:
    void enter(Mode next, uint32_t ms) {
        if (now != next) hold = true;
        now = next;
        usedMs = ms;
    }
    Mode now = Mode::Show;
    bool hold = false;
    uint32_t usedMs = 0;
};

// How the animations, and apart from them the music animations, play by
// themselves: set on the owner's page until the cube is switched off (owner,
// 2026-12-31). One set of rules for random play and for Auto-play on either page.
struct ShowSettings {
#ifdef HARDWARE_BURNCUBE
    static constexpr uint16_t SECONDS = 30;
    static constexpr uint16_t ICON_LAP_MS = 10000;  // once around, about
#else
    static constexpr uint16_t SECONDS = 10;
    static constexpr uint16_t ICON_LAP_MS = 5000;
#endif
    static constexpr uint8_t LAPS = 2;
    bool inOrder = false;        // the deck's order, every version; else random
    uint16_t seconds = SECONDS;  // each animation
    uint8_t laps = LAPS;         // words and icons: times around the cube
    static constexpr uint16_t MUSIC_SECONDS = 30;
    bool musicInOrder = false;   // the Music app's list; else random
    uint16_t musicSeconds = MUSIC_SECONDS;

    // order:0|1, secs:N, laps:N, usual; for music morder:, msecs:, musual.
    // False: not one of these.
    bool command(const char *msg) {
        if (!strcmp(msg, "usual")) {
            inOrder = false;
            seconds = SECONDS;
            laps = LAPS;
        } else if (!strcmp(msg, "musual")) {
            musicInOrder = false;
            musicSeconds = MUSIC_SECONDS;
        }
        else if (!strncmp(msg, "morder:", 7)) musicInOrder = msg[7] == '1';
        else if (!strncmp(msg, "msecs:", 6)) musicSeconds = uint16_t(within(atol(msg + 6), 10, 600));
        else if (!strncmp(msg, "order:", 6)) inOrder = msg[6] == '1';
        else if (!strncmp(msg, "secs:", 5)) seconds = uint16_t(within(atol(msg + 5), 10, 600));
        else if (!strncmp(msg, "laps:", 5)) laps = uint8_t(within(atol(msg + 5), 1, 10));
        else return false;
        return true;
    }

  private:
    static long within(long v, long low, long high) { return v < low ? low : v > high ? high : v; }
};

// Audio animations started from the page. While music plays they go on after
// everyone has left, one after another; once it has been quiet for a minute
// with nobody at a page, the cube returns to random play. Started with the
// command board's button instead, they stay.
class MusicVisit {
  public:
    static constexpr uint32_t QUIET_MS = 60000;
    void start(uint32_t ms) {
        on = true;
        heardMs = ms;
    }
    void stop() { on = false; }
    bool active() const { return on; }
    // Every frame of an audio animation. True: it is over.
    bool update(uint32_t ms, bool heard, bool nobodyHere) {
        if (heard) heardMs = ms;
        return on && nobodyHere && uint32_t(ms - heardMs) > QUIET_MS;
    }

  private:
    bool on = false;
    uint32_t heardMs = 0;
};

// Random play: every place once, in a new order each time around, and never
// the one now playing (a guest may have just picked it). An animation with
// several places comes that often, but not twice running if it can be helped. Two decks, shuffled
// apart: all the animations, then all the words and icons, because the two
// are best seen from different distances.
class ShuffleDeal {
  public:
    static constexpr uint8_t MAX = 128;
    // count cards, 0..count-1, of which the first `art` are animations;
    // current = the one playing, 255 for none.
    // same(a, b): places a and b hold the same animation.
    template <typename Random>
    uint8_t next(uint8_t count, uint8_t art, uint8_t current, Random random) {
        return next(count, art, current, random, [](uint8_t a, uint8_t b) { return a == b; });
    }
    template <typename Random, typename Same>
    uint8_t next(uint8_t count, uint8_t art, uint8_t current, Random random, Same same) {
        if (count > MAX) count = MAX;
        if (count < 2) return 0;
        if (art < 2 || art > count) art = count;  // one deck
        if (count != size) size = dealt = count;  // the first time
        if (dealt < size && order[dealt] == current) ++dealt;  // just seen
        if (dealt >= size) {
            for (uint8_t i = 0; i < size; ++i) order[i] = i;
            for (uint8_t i = art; i > 1; --i) swap(i - 1, uint8_t(random() % i));
            for (uint8_t i = size - art; i > 1; --i) swap(art + i - 1, uint8_t(art + random() % i));
            dealt = 0;
            // Later in this round instead of right away.
            if (order[0] == current) swap(0, uint8_t(1 + random() % (art - 1)));
        }
        if (current < size && same(order[dealt], current)) {
            const uint8_t end = dealt < art ? art : size;
            for (uint8_t i = dealt + 1; i < end; ++i) {
                if (same(order[i], current)) continue;
                swap(dealt, i);
                break;
            }
        }
        return order[dealt++];
    }

  private:
    void swap(uint8_t a, uint8_t b) {
        const uint8_t t = order[a];
        order[a] = order[b];
        order[b] = t;
    }
    uint8_t order[MAX];
    uint8_t size = 0, dealt = 0;
};
