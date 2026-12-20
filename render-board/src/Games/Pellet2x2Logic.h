#pragma once
// Pellet Chase 2x2 rules (owner, 2026-12-20), without drawing or hardware,
// so the host test can play them. The player and the chasers are 2x2.
//
// The face is cut by one-light walls every third light into cells two lights
// square (16 wide: 5 x 5 cells; 10 wide: 3 x 5). Some walls between cells
// are open, so the corridors are two lights wide, just right for everyone.
// Everyone moves a cell at a time; the drawing slides them a light at a time.
// The middle cell is the chasers' house, its door on top; the middle row
// wraps around at the sides.
//
// The chasers keep Pellet Chase 2D's arcade rules (PelletLogic.h), in cells:
// red heads for you, pink two cells ahead of you, cyan so that you are
// between it and red, orange for you until it is close, then its corner.
#include <stdint.h>

template <int W, int H>
class Pellet2x2Logic {
  public:
    enum class Event : uint8_t { None, Lost, Won, Caught };
    enum Name : uint8_t { RED, PINK, CYAN, ORANGE };
    enum State : uint8_t { HOME, OUT, EYES };
    static_assert(W % 3 == 1 && H % 3 == 1, "cells two lights square with one-light walls");

    static constexpr int C = (W - 1) / 3, R = (H - 1) / 3;  // cells across and up
    static constexpr int HU = C / 2, HZ = R / 2;               // the house
    static constexpr int TUNNEL = HZ;                          // the row that wraps
    static constexpr int CHASERS = 4;
    static constexpr uint32_t PLAYER_MS = 400, EYES_MS = 150, FLASH_MS = 2000;
    enum : uint8_t { UP = 1, LEFT = 2, DOWN = 4, RIGHT = 8 };

    struct Chaser {
        int8_t u, z, du, dz, pu, pz;  // cell, heading, and the cell before
        uint8_t state;
        bool scared, turnBack;
        uint32_t movedMs, leaveMs;
    };
    Chaser chasers[CHASERS];
    int8_t u, z, du, dz, pu, pz;
    uint32_t movedMs = 0;
    int left = 0, total = 0;

    Pellet2x2Logic() { build(); }

    static bool house(int cu, int cz) { return cu == HU && cz == HZ; }
    bool pellet(int cu, int cz) const { return food[cz * C + cu] != 0; }
    bool big(int cu, int cz) const { return food[cz * C + cu] == 2; }
    // Open sides of a cell (UP, LEFT, DOWN, RIGHT), as the walls are drawn.
    uint8_t sides(int cu, int cz) const { return open[cz * C + cu]; }

    void startLevel(int newLevel, uint32_t now, uint32_t seed) {
        level = newLevel;
        rng = seed ? seed : 1;
        for (int cz = 0; cz < R; ++cz)
            for (int cu = 0; cu < C; ++cu) food[cz * C + cu] = house(cu, cz) ? 0 : 1;
        food[0] = food[C - 1] = food[(R - 1) * C] = food[R * C - 1] = 2;
        left = 0;
        for (uint8_t f : food) left += f != 0;
        total = left;
        startLife(now);
    }
    void startLife(uint32_t now) {
        u = pu = HU; z = pz = 0; du = dz = wantU = wantZ = 0;
        eat();
        scareMs = 0;
        phase = 0;
        phaseMs = PHASES[0];
        lastMs = movedMs = now;
        static const uint16_t LEAVE[CHASERS] = {0, 1000, 4000, 8000};
        for (int i = 0; i < CHASERS; ++i) {
            Chaser &c = chasers[i];
            c = Chaser();
            c.u = c.pu = HU;
            c.z = c.pz = int8_t(i == RED ? HZ + 1 : HZ);
            c.state = i == RED ? OUT : HOME;
            c.du = i == RED ? -1 : 0;
            c.movedMs = now;
            c.leaveMs = LEAVE[i];
        }
    }

    void turn(int8_t ndu, int8_t ndz) { if (ndu || ndz) { wantU = ndu; wantZ = ndz; } }
    bool waiting() const { return !du && !dz; }
    uint32_t scareLeft() const { return scareMs; }
    bool hunting() const { return phase % 2; }
    static uint32_t scareTime(int level) { return level < 5 ? uint32_t(7 - level) * 1000 : 2000; }
    uint32_t chaserMs(int i) const {
        const int ms = 520 - 15 * level;
        const uint32_t step = ms < 430 ? 430 : ms;
        return i == RED && left * 5 < total ? step * 9 / 10 : step;
    }
    uint32_t stepMs(const Chaser &c, int i) const {
        return c.state == EYES ? EYES_MS : c.scared ? chaserMs(i) * 8 / 5 : chaserMs(i);
    }

    Event tick(uint32_t now) {
        if (waiting()) {
            if (free(u, z, wantU, wantZ)) { du = wantU; dz = wantZ; }
            lastMs = movedMs = now;
            for (Chaser &c : chasers) c.movedMs = now;
            if (waiting()) return Event::None;
        }
        pass(now - lastMs);
        lastMs = now;
        Event result = Event::None;
        if (uint32_t(now - movedMs) >= PLAYER_MS) {
            if (free(u, z, wantU, wantZ)) { du = wantU; dz = wantZ; }
            pu = u; pz = z;
            if (free(u, z, du, dz)) {
                movedMs = now;
                go(u, z, du, dz);
                eat();
                const Event e = meet();
                if (e == Event::Lost) return e;
                if (e != Event::None) result = e;
                if (!left) return Event::Won;
            }
        }
        for (int i = 0; i < CHASERS; ++i) {
            Chaser &c = chasers[i];
            if (c.state == HOME && c.leaveMs) { c.movedMs = now; continue; }
            if (uint32_t(now - c.movedMs) < stepMs(c, i)) continue;
            c.movedMs = now;
            c.pu = c.u; c.pz = c.z;
            step(i);
            const Event e = meet();
            if (e == Event::Lost) return e;
            if (e != Event::None) result = e;
        }
        return result;
    }

    void target(int i, int &tu, int &tz) const {
        if (!hunting()) {
            tu = i == RED || i == CYAN ? C - 1 : 0;
            tz = i == RED || i == PINK ? R - 1 : 0;
            return;
        }
        tu = u; tz = z;
        if (i == PINK) { tu += 2 * du; tz += 2 * dz; }
        if (i == CYAN) {
            tu = 2 * (u + du) - chasers[RED].u;
            tz = 2 * (z + dz) - chasers[RED].z;
        }
        if (i == ORANGE && apart(chasers[i].u, chasers[i].z, u, z) <= 2) { tu = 0; tz = 0; }
    }

    // Can the player (or a chaser out in the maze) go that way? Only a
    // chaser leaving or going home uses the house door.
    bool free(int cu, int cz, int ddu, int ddz) const { return through(cu, cz, ddu, ddz) && !house(cu + ddu, cz + ddz); }

  private:
    static const uint16_t PHASES[7];
    uint8_t open[C * R], food[C * R];
    int level = 1, phase = 0;
    int8_t wantU = 0, wantZ = 0;
    uint32_t lastMs = 0, phaseMs = 0, scareMs = 0, rng = 1;

    uint32_t random() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
    static int apart(int au, int az, int bu, int bz) { return (au - bu) * (au - bu) + (az - bz) * (az - bz); }
    static uint8_t side(int ddu, int ddz) { return ddz > 0 ? UP : ddz < 0 ? DOWN : ddu < 0 ? LEFT : RIGHT; }
    static void go(int8_t &cu, int8_t &cz, int ddu, int ddz) {
        cu = int8_t((cu + ddu + C) % C);
        cz = int8_t(cz + ddz);
    }
    bool through(int cu, int cz, int ddu, int ddz) const {
        if (!ddu && !ddz) return false;
        return (open[cz * C + cu] & side(ddu, ddz)) != 0;
    }

    // Every wall open, then some closed, mirrored left to right.
    void shut(int cu, int cz, int ddu, int ddz) {
        for (int m = 0; m < 2; ++m) {
            const int a = m ? C - 1 - cu : cu, b = m ? -ddu : ddu;
            open[cz * C + a] &= uint8_t(~side(b, ddz));
            const int na = (a + b + C) % C, nz = cz + ddz;
            open[nz * C + na] &= uint8_t(~side(-b, -ddz));
        }
    }
    void build() {
        for (int cz = 0; cz < R; ++cz)
            for (int cu = 0; cu < C; ++cu) {
                uint8_t s = 0;
                if (cz < R - 1) s |= UP;
                if (cz > 0) s |= DOWN;
                if (cu > 0 || cz == TUNNEL) s |= LEFT;
                if (cu < C - 1 || cz == TUNNEL) s |= RIGHT;
                open[cz * C + cu] = s;
            }
        // The house: only its door, on top.
        shut(HU, HZ, -1, 0);
        shut(HU, HZ, 0, -1);
        if (C >= 5) {
            shut(0, 1, 1, 0);   // beside the bottom corners
            shut(0, R - 2, 1, 0);
            shut(1, 0, 0, 1);
            shut(1, R - 2, 0, 1);
        }
    }

    void reverseAll() { for (Chaser &c : chasers) if (c.state == OUT) c.turnBack = true; }
    void pass(uint32_t ms) {
        for (Chaser &c : chasers) if (c.state == HOME) c.leaveMs = c.leaveMs > ms ? c.leaveMs - ms : 0;
        if (scareMs) {
            scareMs = scareMs > ms ? scareMs - ms : 0;
            if (!scareMs) for (Chaser &c : chasers) c.scared = false;
            return;
        }
        if (phase >= 7) return;
        if (phaseMs > ms) { phaseMs -= ms; return; }
        phaseMs = ++phase < 7 ? PHASES[phase] : 0;
        reverseAll();
    }
    void eat() {
        uint8_t &f = food[z * C + u];
        if (!f) return;
        --left;
        if (f == 2) {
            scareMs = scareTime(level);
            for (Chaser &x : chasers) if (x.state != EYES) x.scared = true;
            reverseAll();
        }
        f = 0;
    }
    // Same cell, or swapped cells (they passed each other in a doorway).
    Event meet() {
        Event result = Event::None;
        for (Chaser &c : chasers) {
            if (c.state != OUT) continue;
            const bool same = c.u == u && c.z == z;
            const bool swapped = c.u == pu && c.z == pz && c.pu == u && c.pz == z;
            if (!same && !swapped) continue;
            if (!c.scared) return Event::Lost;
            c.state = EYES;
            c.scared = c.turnBack = false;
            result = Event::Caught;
        }
        return result;
    }
    // Ties go to up, left, down, right.
    static int way(int k, int axis) {
        static const int8_t D[4][2] = {{0, 1}, {-1, 0}, {0, -1}, {1, 0}};
        return D[k][axis];
    }
    void step(int i) {
        Chaser &c = chasers[i];
        if (c.state == HOME) {  // out through the door, then away
            c.z = HZ + 1;
            c.state = OUT;
            c.du = int8_t(i % 2 ? 1 : -1);
            c.dz = 0;
            return;
        }
        if (c.state == EYES) {
            if (c.u == HU && c.z == HZ + 1) {  // at the door: in
                c.z = HZ;
                c.state = HOME;
                c.leaveMs = 1000;
                return;
            }
            // The cell next to here nearest the door.
            int best = -1, bestScore = 0;
            for (int k = 0; k < 4; ++k) {
                if (!free(c.u, c.z, way(k, 0), way(k, 1))) continue;
                int8_t nu = c.u, nz = c.z;
                go(nu, nz, way(k, 0), way(k, 1));
                const int score = distance(nu, nz);
                if (best < 0 || score < bestScore) { best = k; bestScore = score; }
            }
            if (best >= 0) { c.du = int8_t(way(best, 0)); c.dz = int8_t(way(best, 1)); go(c.u, c.z, c.du, c.dz); }
            return;
        }
        if (c.turnBack) {
            c.turnBack = false;
            if (free(c.u, c.z, -c.du, -c.dz)) {
                c.du = int8_t(-c.du); c.dz = int8_t(-c.dz);
                go(c.u, c.z, c.du, c.dz);
                return;
            }
        }
        int tu, tz;
        target(i, tu, tz);
        int best = -1, bestScore = 0;
        for (int k = 0; k < 4; ++k) {
            const int ddu = way(k, 0), ddz = way(k, 1);
            if ((ddu == -c.du && ddz == -c.dz) || !free(c.u, c.z, ddu, ddz)) continue;
            int8_t nu = c.u, nz = c.z;
            go(nu, nz, ddu, ddz);
            const int score = c.scared ? int(random() & 1023) : apart(nu, nz, tu, tz);
            if (best < 0 || score < bestScore) { best = k; bestScore = score; }
        }
        if (best < 0) {  // a dead end can only be the way back
            c.du = int8_t(-c.du); c.dz = int8_t(-c.dz);
            if (free(c.u, c.z, c.du, c.dz)) go(c.u, c.z, c.du, c.dz);
            return;
        }
        c.du = int8_t(way(best, 0)); c.dz = int8_t(way(best, 1));
        go(c.u, c.z, c.du, c.dz);
    }
    // Steps from a cell to the house door, through the maze.
    int distance(int fu, int fz) const {
        int dist[C * R];
        for (int &d : dist) d = 99;
        int queue[C * R], head = 0, tail = 0;
        const int door = (HZ + 1) * C + HU;
        dist[door] = 0;
        queue[tail++] = door;
        while (head < tail) {
            const int at = queue[head++];
            for (int k = 0; k < 4; ++k) {
                if (!free(at % C, at / C, way(k, 0), way(k, 1))) continue;
                int8_t nu = int8_t(at % C), nz = int8_t(at / C);
                go(nu, nz, way(k, 0), way(k, 1));
                const int n = nz * C + nu;
                if (dist[n] > dist[at] + 1) { dist[n] = dist[at] + 1; queue[tail++] = n; }
            }
        }
        return dist[fz * C + fu];
    }
};

template <int W, int H>
const uint16_t Pellet2x2Logic<W, H>::PHASES[7] = {5000, 15000, 5000, 15000, 4000, 15000, 4000};
