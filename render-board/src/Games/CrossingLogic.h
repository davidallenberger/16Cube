#pragma once
// Frogger rules (files keep the first name, Crossing), without drawing or
// hardware, so the host test can play them.
//
// Everything is 2x2: eight rows two lights high, from the bottom: start, three
// road lanes, a safe strip, two river lanes, and the homes along the top. Hop
// into every empty home to finish a level; landing on the hedge between them or
// in a full home loses a life.
//
// Across, the game counts single lights: the frog stands on two of them, and
// traffic and logs creep one light at a time, so a frog riding a log can be
// half a block off. Hops up and down move one row (two lights); hops across
// move one light.
//
// A car has to stay on the frog for GRACE_MS before it counts, so a brush
// or a quick hop past is forgiven.
#include <stdint.h>

template <int W, int H>
class CrossingLogic {
  public:
    enum class Event : uint8_t { None, Lost, Won, Home };
    enum Kind : uint8_t { SAFE, ROAD, RIVER, HOMES };

    static constexpr int ROWS = H / 2;
    static constexpr int ROAD_FIRST = 1, ROAD_LAST = 3, STRIP = 4;
    static constexpr int RIVER_FIRST = 5, RIVER_LAST = 6, TOP = 7;
    static constexpr int LANES = 5;
    static constexpr uint32_t GRACE_MS = 400;
    static_assert(H == 16 && W % 2 == 0, "the rows are laid out for a 16-high face");
    // Homes: left lights, mirrored. 16 wide: 4 homes; 10 wide: 3.
    static constexpr int HOME_COUNT = W >= 16 ? 4 : 3;
    static int homeAt(int i) {
        static const uint8_t WIDE[4] = {0, 4, W - 6, W - 2}, NARROW[3] = {0, W / 2 - 1, W - 2};
        return W >= 16 ? WIDE[i] : NARROW[i];
    }

    int u = W / 2 - 1, row = 0;              // the frog's left light, and its row
    int fromU = u, fromRow = 0;              // before the last hop
    uint32_t hopMs = 0;
    bool filled[HOME_COUNT] = {};

    static Kind kind(int r) {
        return r >= ROAD_FIRST && r <= ROAD_LAST ? ROAD : r >= RIVER_FIRST && r <= RIVER_LAST ? RIVER
             : r == TOP ? HOMES : SAFE;
    }

    // Times are per light. A third of the first version's speed; each level is
    // 12 % quicker, down to 40 %.
    void start(int level, uint32_t now) {
        // Every road gap and every log fits the two-light frog with room.
        static const uint8_t LEN[LANES] = {3, 2, 4, 5, 6};
        static const uint8_t COUNT[LANES] = {2, 3, 2, 2, 2};
        static const uint16_t MS[LANES] = {960, 720, 1140, 1020, 840};
        float pace = 1.0f;
        for (int i = 1; i < level && pace > 0.4f; ++i) pace *= 0.88f;
        if (pace < 0.4f) pace = 0.4f;
        for (int i = 0; i < LANES; ++i) {
            Lane &l = lanes[i];
            l.len = LEN[i];
            l.count = uint8_t(COUNT[i] * W / 16 > 1 ? COUNT[i] * W / 16 : 1);
            l.dir = i % 2 ? 1 : -1;
            l.stepMs = uint16_t(MS[i] * pace);
            l.offset = uint8_t((i * 5) % W);
            l.movedMs = now;
        }
        for (bool &f : filled) f = false;
        home();
    }
    void home() {
        u = fromU = W / 2 - 1;
        row = fromRow = 0;
        hit = false;
    }
    bool touched() const { return kind(row) == ROAD && (covered(u, row) || covered(u + 1, row)); }

    // A car (road) or a log (river) on this light of that row.
    bool covered(int at, int r) const {
        if (kind(r) != ROAD && kind(r) != RIVER) return false;
        const Lane &l = lane(r);
        const int gap = W / l.count, d = ((at - l.offset) % W + W) % W;
        return d / gap < l.count && d % gap < l.len;
    }
    // Which car or log it is, for its color.
    int item(int at, int r) const {
        const Lane &l = lane(r);
        return (((at - l.offset) % W + W) % W) / (W / l.count);
    }
    // The home under this light, or -1 (the hedge).
    static int homeOver(int at) {
        for (int i = 0; i < HOME_COUNT; ++i)
            if (at >= homeAt(i) && at < homeAt(i) + 2) return i;
        return -1;
    }

    Event hop(int du, int dr, uint32_t now) {
        const int nu = u + du, nr = row + dr;
        if (nu < 0 || nu > W - 2 || nr < 0 || nr >= ROWS) return Event::None;
        fromU = u;
        fromRow = row;
        hopMs = now;
        u = nu;
        row = nr;
        if (row == TOP) {
            // Into the nearest home within half a block, if it is empty.
            for (int i = 0; i < HOME_COUNT; ++i) {
                const int d = u - homeAt(i);
                if (d >= -1 && d <= 1 && !filled[i]) {
                    u = homeAt(i);
                    filled[i] = true;
                    for (bool f : filled) if (!f) return Event::Home;
                    return Event::Won;
                }
            }
            return Event::Lost;
        }
        return judge(now);
    }

    // Move the traffic one light at a time, checking each, and carry a frog
    // that rides a log.
    Event tick(uint32_t now) {
        for (int r = ROAD_FIRST; r <= RIVER_LAST; ++r) {
            if (kind(r) == SAFE) continue;
            Lane &l = lane(r);
            while (uint32_t(now - l.movedMs) >= l.stepMs) {
                l.movedMs += l.stepMs;
                l.offset = uint8_t((l.offset + l.dir + W) % W);
                if (r != row) continue;
                if (kind(r) == RIVER) {
                    u += l.dir;
                    fromU += l.dir;
                    if (u < 0 || u > W - 2) {  // carried off the side
                        u = u < 0 ? 0 : W - 2;
                        return Event::Lost;
                    }
                }
                const Event e = judge(now);
                if (e != Event::None) return e;
            }
        }
        return judge(now);
    }

  private:
    struct Lane {
        uint8_t len, count, offset;
        int8_t dir;
        uint16_t stepMs;
        uint32_t movedMs;
    };
    Lane lanes[LANES];
    bool hit = false;     // a car is on the frog, since hitMs
    uint32_t hitMs = 0;
    Lane &lane(int r) { return lanes[r <= ROAD_LAST ? r - ROAD_FIRST : r - RIVER_FIRST + 3]; }
    const Lane &lane(int r) const { return const_cast<CrossingLogic *>(this)->lane(r); }

    // Any part of the frog under a car for GRACE_MS, or any part of it off a
    // log at once, loses. Hopping from car to car does not start over.
    Event judge(uint32_t now) {
        const Kind k = kind(row);
        if (!touched()) hit = false;
        else if (!hit) {
            hit = true;
            hitMs = now;
        } else if (uint32_t(now - hitMs) >= GRACE_MS)
            return Event::Lost;
        if (k == RIVER) return covered(u, row) && covered(u + 1, row) ? Event::None : Event::Lost;
        return Event::None;
    }
};
