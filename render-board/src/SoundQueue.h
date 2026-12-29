#pragma once
// Game sounds on their way to the page. Pure logic: WebRemote.cpp owns the
// one queue under its lock; tests/touch_pad_test.cpp runs it.
#include <stdint.h>
#include <stdio.h>
#include "GameSound.h"

class SoundQueue {
  public:
    static constexpr int SIZE = 16;
    static constexpr int TEXT = SIZE * 5 + 1;  // the longest take()

    void game(bool on) {
        playing = on;
        loop = 0;
        count = 0;        // what the last game still had to say is over
        add('x', 0);
    }
    void play(uint8_t id) { if (playing && id) add('s', id); }
    void background(uint8_t id) {
        if (!playing || id == loop) return;
        loop = id;
        add('l', id);
    }
    // Sounding over and over now; the page also gets it with every state, so
    // a page that opens in the middle of a game catches up.
    uint8_t current() const { return loop; }

    // All that waits, as "s3,l0,s12". False if nothing does.
    bool take(char *out, size_t room) {
        if (!count) return false;
        size_t n = 0;
        for (int i = 0; i < count && n + 6 <= room; ++i)
            n += size_t(snprintf(out + n, room - n, "%s%c%u", i ? "," : "", items[i].kind, unsigned(items[i].id)));
        count = 0;
        return true;
    }

  private:
      struct Item {
          char kind;
          uint8_t id;
      };
    Item items[SIZE] = {};
    int count = 0;
    uint8_t loop = 0;
    bool playing = false;
    // Full (nobody takes them): the new one is dropped.
    void add(char kind, uint8_t id) { if (count < SIZE) items[count++] = {kind, id}; }
};
