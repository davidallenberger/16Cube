#include "DfPlayer.h"
#include <cassert>
#include <cstdio>
#include <vector>

struct Sent {
    uint32_t at;
    int code;
    int value;
};

// Runs the player every millisecond and lists the commands it sends.
static std::vector<Sent> run(DfPlayer &player, SerialStub &port, uint32_t from, uint32_t ms) {
    std::vector<Sent> sent;
    std::string bytes;
    port.record = &bytes;
    for (uint32_t i = 0; i < ms; ++i) {
        const size_t before = bytes.size();
        player.service(from + i);
        const size_t added = bytes.size() - before;
        assert(added == 0 || added == DfPlayer::FrameBytes);
        if (added) {
            const uint8_t *f = reinterpret_cast<const uint8_t *>(bytes.data()) + before;
            sent.push_back({from + i, f[3], f[5] * 256 + f[6]});
        }
    }
    port.record = nullptr;
    return sent;
}

int main() {
    // The published frame for "volume 15".
    uint8_t f[DfPlayer::FrameBytes];
    DfPlayer::encode(0x06, 15, f);
    const uint8_t want[] = {0x7E, 0xFF, 0x06, 0x06, 0x00, 0x00, 0x0F, 0xFE, 0xE6, 0xEF};
    for (int i = 0; i < 10; ++i) {
        assert(f[i] == want[i]);
    }

    SerialStub port;
    DfPlayer player;
    player.next();
    player.service(0);  // Not begun: must do nothing.
    player.stop();
    player.begin(port, 17);
    run(player, port, 1000, 500);

    // Start: card, volume, loop all, skip the test tone; never closer than 100 ms.
    player.start(30);
    std::vector<Sent> s = run(player, port, 5000, 3000);
    assert(s.size() == 4);
    assert(s[0].code == 0x09 && s[0].value == 2);
    assert(s[1].code == 0x06 && s[1].value == 30);
    assert(s[2].code == 0x11 && s[2].value == 1);
    assert(s[3].code == 0x01);
    for (size_t i = 1; i < s.size(); ++i) {
        assert(s[i].at - s[i - 1].at >= 100);
    }

    // Stop during the start sequence drops what was still waiting.
    player.start(30);
    run(player, port, 10000, 1);
    player.stop();
    s = run(player, port, 10001, 3000);
    assert(s.size() == 1 && s[0].code == 0x16);

    // Frantic presses neither overflow the queue nor bunch up; volume is capped.
    for (int i = 0; i < 100; ++i) {
        player.next();
    }
    s = run(player, port, 20000, 5000);
    assert(s.size() == 8);
    player.setVolume(200);
    s = run(player, port, 0xFFFFFF00u, 600);  // Across the clock wrap.
    assert(s.size() == 1 && s[0].value == 30);
    puts("DFPlayer command tests passed");
}
