#pragma once
// Crossing 2D rules, without drawing or hardware, so the host test can play
// them. One face: start row 0, road, a safe strip, river with logs, far bank.
#include <stdint.h>

template <int W, int H>
class CrossingLogic {
  public:
    enum class Event : uint8_t { None, Lost, Won };
    enum Kind : uint8_t { SAFE, ROAD, RIVER };

    static constexpr int ROAD_FIRST = 1, ROAD_LAST = 6;
    static constexpr int STRIP = 7;
    static constexpr int RIVER_FIRST = 8, RIVER_LAST = 13;
    static constexpr int BANK = 14;  // reaching it wins the level
    static_assert(H == 16, "the rows are laid out for a 16-high face");

    int u = W / 2, z = 0;

    static Kind kind(int row) {
        return row >= ROAD_FIRST && row <= ROAD_LAST ? ROAD
             : row >= RIVER_FIRST && row <= RIVER_LAST ? RIVER : SAFE;
    }

    // Level 1 is the slowest; each level is 12 % quicker, down to 40 %.
    void start(int level, uint32_t now) {
        static const uint8_t LEN[12] = {2, 3, 2, 4, 2, 3, 4, 3, 5, 3, 4, 3};
        static const uint8_t COUNT[12] = {2, 2, 3, 2, 3, 2, 2, 3, 2, 3, 2, 3};
        static const uint16_t MS[12] = {320, 240, 400, 200, 280, 180, 380, 300, 420, 260, 340, 300};
        float pace = 1.0f;
        for (int i = 1; i < level && pace > 0.4f; ++i) pace *= 0.88f;
        if (pace < 0.4f) pace = 0.4f;
        for (int i = 0; i < 12; ++i) {
            Lane &l = lanes[i];
            l.len = LEN[i];
            l.count = uint8_t(COUNT[i] * W / 16 > 1 ? COUNT[i] * W / 16 : 1);
            l.dir = i % 2 ? 1 : -1;
            l.stepMs = uint16_t(MS[i] * pace);
            l.offset = uint8_t((i * 5) % W);
            l.movedMs = now;
        }
        home();
    }
    void home() { u = W / 2; z = 0; }

    // A car (road) or a log (river) at this spot.
    bool covered(int at, int row) const {
        if (kind(row) == SAFE) return false;
        const Lane &l = lane(row);
        const int gap = W / l.count, d = ((at - l.offset) % W + W) % W;
        return d / gap < l.count && d % gap < l.len;
    }
    // Which car or log it is, for its color.
    int item(int at, int row) const {
        const Lane &l = lane(row);
        return (((at - l.offset) % W + W) % W) / (W / l.count);
    }

    Event hop(int du, int dz) {
        const int nu = u + du, nz = z + dz;
        if (nu < 0 || nu >= W || nz < 0) return Event::None;
        u = nu;
        z = nz;
        if (z >= BANK) return Event::Won;
        return judge();
    }

    // Move the traffic. Every one-light step is checked, so nothing can pass
    // through the player, and a log takes its rider along.
    Event tick(uint32_t now) {
        for (int row = ROAD_FIRST; row <= RIVER_LAST; ++row) {
            if (kind(row) == SAFE) continue;
            Lane &l = lane(row);
            while (uint32_t(now - l.movedMs) >= l.stepMs) {
                l.movedMs += l.stepMs;
                l.offset = uint8_t((l.offset + l.dir + W) % W);
                if (row != z) continue;
                if (kind(row) == RIVER) u += l.dir;
                if (u < 0 || u >= W) {  // carried off the side
                    u = u < 0 ? 0 : W - 1;
                    return Event::Lost;
                }
                const Event e = judge();
                if (e != Event::None) return e;
            }
        }
        return Event::None;
    }

  private:
    struct Lane {
        uint8_t len, count, offset;
        int8_t dir;
        uint16_t stepMs;
        uint32_t movedMs;
    };
    Lane lanes[12];
    Lane &lane(int row) { return lanes[row <= ROAD_LAST ? row - ROAD_FIRST : row - RIVER_FIRST + 6]; }
    const Lane &lane(int row) const { return const_cast<CrossingLogic *>(this)->lane(row); }

    Event judge() const {
        const Kind k = kind(z);
        if (k == SAFE) return Event::None;
        return covered(u, z) == (k == RIVER) ? Event::None : Event::Lost;
    }
};
