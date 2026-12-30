#include "RenderReport.h"
#include <cassert>
#include <cstdio>
using namespace RenderReport;

int main() {
    Receiver r;
    uint8_t f[BYTES];
    assert(!r.linked(0) && r.activity(0) == Activity::Other);

    // Joined mid-message, then a whole one.
    encode(Activity::Tetris, 7, f);
    for (size_t i = 3; i < BYTES; ++i) r.feed(f[i], 100);
    assert(!r.linked(100));
    for (uint8_t b : f) r.feed(b, 100);
    assert(r.accepted == 1 && r.activity(100) == Activity::Tetris);

    // Any single damaged bit is refused and the last good state stays.
    for (size_t bit = 0; bit < BYTES * 8; ++bit) {
        encode(Activity::Other, 8, f);
        f[bit / 8] ^= uint8_t(1 << (bit % 8));
        for (uint8_t b : f) r.feed(b, 200);
    }
    assert(r.accepted == 1 && r.activity(200) == Activity::Tetris);

    // Good again straight after the damage.
    encode(Activity::Other, 9, f);
    for (uint8_t b : f) r.feed(b, 300);
    assert(r.accepted == 2 && r.activity(300) == Activity::Other);

    // An audio animation; a number nobody knows yet is refused.
    encode(Activity::Music, 10, f);
    for (uint8_t b : f) r.feed(b, 400);
    assert(r.activity(400) == Activity::Music);
    encode(Activity(3), 11, f);
    for (uint8_t b : f) r.feed(b, 410);
    assert(r.accepted == 3 && r.activity(410) == Activity::Music);

    // Silence: the link drops and Tetris ends, also across the clock wrap.
    encode(Activity::Tetris, 10, f);
    for (uint8_t b : f) r.feed(b, 0xFFFFFF00u);
    assert(r.activity(0xFFFFFF00u + TIMEOUT_MS) == Activity::Tetris);
    assert(!r.linked(0xFFFFFF00u + TIMEOUT_MS + 1));
    assert(r.activity(0xFFFFFF00u + TIMEOUT_MS + 1) == Activity::Other);

    // The sound input the owner's page asks for; one nobody knows is refused.
    encode(Activity::Other, 1, f, CubinaWire::InputId::Cable);
    for (uint8_t b : f) r.feed(b, 5000);
    assert(r.input(5000) == CubinaWire::InputId::Cable && r.input(5000 + TIMEOUT_MS + 1) == CubinaWire::InputId::Unknown);
    const auto accepted = r.accepted;
    encode(Activity::Other, 2, f, CubinaWire::InputId::Other);
    for (uint8_t b : f) r.feed(b, 5000);
    assert(r.accepted == accepted);
    puts("Return wire report passed.");
}
