#pragma once
#include "SharedProtocol.h"

// The return direction: render TX14 -> command RX14, same UART and baud.
// The render board repeats what it is doing (a state, not an event), so a lost
// or damaged message is replaced by the next one. Independent of the
// command -> render packets and of CubinaWire::VERSION.
namespace RenderReport {
    // Music: an audio animation is on, so sound is wanted. A board that does not
    // know a number treats the wire as silent, so flash both together.
    enum class Activity : uint8_t { Other = 0, Tetris = 1, Music = 2 };
    constexpr uint32_t PERIOD_MS = 250;
    constexpr uint32_t TIMEOUT_MS = 2000; // Silence this long: the link is down.
    constexpr size_t BYTES = 8; // 2 marker, version, activity, input asked for, count, CRC-16
    constexpr uint8_t VERSION = 2;

    // `input`: the sound input the owner's page asks for, repeated until the
    // command board reports it in use; Unknown: nothing asked.
    inline void encode(Activity a, uint8_t count, uint8_t (&f)[BYTES],
                       CubinaWire::InputId input = CubinaWire::InputId::Unknown) {
        f[0] = 0xC5;
        f[1] = 0x3A;
        f[2] = VERSION;
        f[3] = uint8_t(a);
        f[4] = uint8_t(input);
        f[5] = count;
        CubinaWire::put16(f + 6, CubinaWire::crc16(f, 6));
    }

    // Command board: feed every received byte, then ask for the activity.
    class Receiver {
        uint8_t last[BYTES] = {};
        Activity current = Activity::Other;
        CubinaWire::InputId asked = CubinaWire::InputId::Unknown;
        uint32_t heardMs = 0;
        bool heard = false;

      public:
        uint32_t accepted = 0;

        void feed(uint8_t b, uint32_t now) {
            memmove(last, last + 1, BYTES - 1);
            last[BYTES - 1] = b;
            if (last[0] != 0xC5 || last[1] != 0x3A || last[2] != VERSION ||
                last[3] > uint8_t(Activity::Music) ||
                (last[4] && !CubinaWire::choosable(last[4])) ||
                CubinaWire::get16(last + 6) != CubinaWire::crc16(last, 6)) {
                return;
            }
            current = Activity(last[3]);
            asked = CubinaWire::InputId(last[4]);
            heardMs = now;
            heard = true;
            ++accepted;
        }
        bool linked(uint32_t now) const { return heard && uint32_t(now - heardMs) <= TIMEOUT_MS; }
        Activity activity(uint32_t now) const { return linked(now) ? current : Activity::Other; }
        CubinaWire::InputId input(uint32_t now) const { return linked(now) ? asked : CubinaWire::InputId::Unknown; }
    };
}
