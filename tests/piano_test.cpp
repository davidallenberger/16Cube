// The piano's keys and bars (PianoLogic.h).
#include <assert.h>
#include <stdio.h>
#include <string>
#include "../render-board/src/Games/PianoLogic.h"
using namespace PianoLogic;

static std::string wire(int low, int high, std::initializer_list<int> notes) {
    int v[HEX_CHARS] = {};
    for (int n : notes) v[(n - FIRST) / 4] |= 1 << (n - FIRST) % 4;
    std::string s = "keys:" + std::to_string(low) + ":" + std::to_string(high) + ":";
    for (int d : v) s += "0123456789abcdef"[d];
    return s;
}

int main() {
    Held h;
    assert(parse(wire(48, 72, {21, 52, 53, 60, 108}).c_str(), h));
    int count = 0;
    for (int k = 0; k < KEYS; ++k) count += h.on(k);
    assert(count == 5 && h.on(0) && h.on(31) && h.on(32) && h.on(39) && h.on(87) && h.low == 48 && h.high == 72);
    const std::string good = wire(48, 72, {});
    assert(parse(good.c_str(), h) && !h.any());
    for (const std::string &bad : {good + "0", good.substr(0, good.size() - 1), std::string("keys:"), std::string("keys::72:"),
                                   wire(20, 72, {}), wire(48, 109, {}), wire(60, 60, {}), wire(72, 48, {}),
                                   std::string("keys:048000:72:"), "keys:48:72:" + std::string(22, 'g')})
        assert(!parse(bad.c_str(), h));

    // A tap between two frames is seen once, then let go.
    Inbox in;
    Held down, hit;
    parse(wire(48, 72, {60}).c_str(), h); in.update(h); in.update(h);
    parse(good.c_str(), h); in.update(h);
    in.take(down, hit);
    assert(down.on(39) && hit.on(39));
    in.take(down, hit);
    assert(!down.any() && !hit.any());

    // Held three seconds: up from the floor once, then it floats away.
    const uint32_t light = 87;
    Bars bars;
    bars.clear();
    for (uint32_t start : {1000u, 0xFFFFFC00u}) {  // also across the clock's wrap
        Held on, none;
        on.set(39);
        int bottom, top;
        bars.update(on, on, start, light, 16);
        assert(bars.count == 1 && bars.bar[0].place == 127);
        for (uint32_t t = 5; t < 3000; t += 5) bars.update(on, none, start + t, light, 16);
        span(bars.bar[0], start + 3000, light, bottom, top);
        assert(bars.count == 1 && bottom == 0 && top >= 16);
        bars.update(none, none, start + 3000, light, 16);
        span(bars.bar[0], start + 3000 + 5 * light, light, bottom, top);
        assert(bottom == 5);
        bars.update(none, none, start + 3000 + 16 * light, light, 16);
        assert(bars.count == 0);
        // The quickest tap still leaves the floor two lights tall or more.
        bars.update(on, on, start, light, 16);
        bars.update(none, none, start + 5, light, 16);
        span(bars.bar[0], start + 4 * light, light, bottom, top);
        assert(bottom == 2 && top == 4);
        // The same key again: a second bar, the first one lets go.
        bars.update(on, on, start + 6 * light, light, 16);
        bars.update(on, on, start + 9 * light, light, 16);
        assert(bars.count == 3 && !bars.bar[1].open && bars.bar[2].open);
        bars.clear();
    }
    // Far more notes than there is room for: the newest stay, in bounds.
    for (int n = 0; n < 500; ++n) {
        Held k;
        k.low = 60; k.high = 84;
        k.set(n * 7 % KEYS);
        bars.update(k, k, 1000 + n, light, 16);
        assert(bars.count <= MAX_BARS && bars.bar[bars.count - 1].key == n * 7 % KEYS);
    }
    puts("Piano: keys, quick taps, bars and the clock's wrap checked");
}
