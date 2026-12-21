#pragma once
// Pellet Chase 2D rules, without drawing or hardware, so the host test can
// play them. A small maze on one face: everyone keeps to its corridors.
//
// The maze is a lattice: corridors run along every P-th row and column, with
// blocks P - 1 lights thick between them, and some corridor pieces are filled
// in to make longer blocks. P = 3 fits both cubes (16 and 10 wide); P = 5
// (Pellet Chase Dark, owner 2026-12-20) gives blocks four thick, drawn hollow,
// on the 16-wide face only. Both are mirrored.
//
// The four chasers follow the arcade original's published rules (The Pac-Man
// Dossier, J. Pittman), with distances scaled to this smaller maze:
//   red    heads for where you are
//   pink   heads for a spot ahead of you, to cut you off
//   cyan   aims so that you are between it and red
//   orange comes for you from afar, but turns to its corner when close
// They take turns between hunting and going to their corners, reverse when
// that changes, and never turn back otherwise.
#include <stdint.h>

template <int W, int H, int P = 3>
class PelletLogic {
  public:
    enum class Event : uint8_t { None, Lost, Won, Caught };
    enum Cell : uint8_t { WALL, EMPTY, PELLET, BIG, HOUSE };
    enum Name : uint8_t { RED, PINK, CYAN, ORANGE };
    enum State : uint8_t { HOME, OUT, EYES };  // EYES: caught, on the way home

    static constexpr int CHASERS = 4;
    static constexpr uint32_t PLAYER_MS = 220;  // 25 % slower than at first (owner)
    static constexpr uint32_t EYES_MS = 70;
    static constexpr uint32_t FLASH_MS = 2000;  // the last part of the scare
    static constexpr int TUNNEL_LOW = P == 3 ? 6 : 5, TUNNEL_HIGH = P == 3 ? 9 : 10;  // rows that wrap
    static constexpr int DOOR = P == 3 ? 9 : 10;  // row just above the house
    static constexpr int BYTES = 2 * W * H;     // the caller's memory
    static_assert((P == 3 || P == 5) && (W - 1) % P == 0 && W % 2 == 0 && H == 16, "the maze needs a P-light lattice");

    struct Chaser {
        int8_t u, z, du, dz;
        uint8_t state;
        bool scared, turnBack;
        uint32_t movedMs, leaveMs;
    };
    Chaser chasers[CHASERS];
    int8_t u, z, du, dz;
    int left, total;

    explicit PelletLogic(uint8_t *memory) : cell(memory), home(memory + W * H) {}
    uint8_t at(int cu, int cz) const { return cell[cz * W + cu]; }
    static bool tunnel(int cz) { return cz == TUNNEL_LOW || cz == TUNNEL_HIGH; }

    void startLevel(int newLevel, uint32_t now, uint32_t seed) {
        level = newLevel;
        rng = seed ? seed : 1;
        build();
        startLife(now);
    }
    // Pellets stay eaten; everyone goes back to their places and waits for
    // the player's first move.
    void startLife(uint32_t now) {
        u = W / 2; z = 0; du = dz = wantU = wantZ = 0;
        eat(now);
        scareMs = 0;
        phase = 0;
        phaseMs = PHASES[0];
        lastMs = movedMs = now;
        static const uint16_t LEAVE[CHASERS] = {0, 1000, 4000, 8000};
        for (int i = 0; i < CHASERS; ++i) {
            Chaser &c = chasers[i];
            c = Chaser();
            c.u = int8_t(W / 2 - i % 2);
            c.z = int8_t(i == RED ? DOOR : i == PINK ? DOOR - 1 : DOOR - 2);
            c.state = i == RED ? OUT : HOME;
            c.du = i == RED ? 1 : 0;
            c.movedMs = now;
            c.leaveMs = LEAVE[i];
        }
    }

    // The turn is remembered until there is a corridor for it.
    void turn(int8_t ndu, int8_t ndz) { if (ndu || ndz) { wantU = ndu; wantZ = ndz; } }
    bool waiting() const { return !du && !dz; }
    uint32_t scareLeft() const { return scareMs; }
    bool hunting() const { return phase % 2; }
    static uint32_t scareTime(int level) { return level < 5 ? uint32_t(7 - level) * 1000 : 2000; }

    // 287 ms a step at level 1, 13 less each level, never as fast as you
    // (25 % slower than at first, owner 2026-12-20).
    uint32_t chaserMs(int i) const {
        const int ms = 300 - 13 * level;
        const uint32_t step = ms < 233 ? 233 : ms;
        // Red hurries when few pellets are left.
        return i == RED && left * 5 < total ? step * 9 / 10 : step;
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
            if (free(u, z, du, dz)) {
                movedMs = now;
                go(u, z, du, dz);
                eat(now);
                const Event e = meet();
                if (e == Event::Lost) return e;
                if (e != Event::None) result = e;
                if (!left) return Event::Won;
            }
        }
        for (int i = 0; i < CHASERS; ++i) {
            Chaser &c = chasers[i];
            if (c.state == HOME && c.leaveMs) { c.movedMs = now; continue; }
            uint32_t ms = chaserMs(i);
            if (c.state == EYES) ms = EYES_MS;
            else if (c.scared) ms = ms * 8 / 5;
            if (uint32_t(now - c.movedMs) < ms) continue;
            c.movedMs = now;
            step(i);
            const Event e = meet();
            if (e == Event::Lost) return e;
            if (e != Event::None) result = e;
        }
        return result;
    }

    // Where a chaser is heading (it may be a wall or off the maze).
    void target(int i, int &tu, int &tz) const {
        if (!hunting()) {
            tu = i == RED || i == CYAN ? W - 1 : 0;
            tz = i == RED || i == PINK ? H - 1 : 0;
            return;
        }
        tu = u; tz = z;
        if (i == PINK) { tu += P * du; tz += P * dz; }
        if (i == CYAN) {
            tu = 2 * (u + du) - chasers[RED].u;
            tz = 2 * (z + dz) - chasers[RED].z;
        }
        if (i == ORANGE && apart(chasers[i].u, chasers[i].z, u, z) <= 25) { tu = 0; tz = 0; }
    }

    // Can someone here step that way? Nobody but a chaser going home or
    // coming out uses the house.
    bool free(int cu, int cz, int ddu, int ddz) const {
        if (!ddu && !ddz) return false;
        int8_t nu = int8_t(cu), nz = int8_t(cz);
        if (nz + ddz < 0 || nz + ddz >= H) return false;
        if ((nu + ddu < 0 || nu + ddu >= W) && !tunnel(cz)) return false;
        go(nu, nz, ddu, ddz);
        const uint8_t c = cell[nz * W + nu];
        return c != WALL && c != HOUSE;
    }

  private:
    static constexpr int COLS = (W - 1) / P + 1, ROWS = (H - 1) / P + 1, HALF = COLS / 2;
    static const uint16_t PHASES[7];  // corners, hunt, corners, ... then hunt

    uint8_t *cell, *home;  // home: steps to the house door, for the eyes
    int level = 1, phase = 0;
    int8_t wantU = 0, wantZ = 0;
    uint32_t movedMs = 0, lastMs = 0, phaseMs = 0, scareMs = 0, rng = 1;

    uint32_t random() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
    static int apart(int au, int az, int bu, int bz) { return (au - bu) * (au - bu) + (az - bz) * (az - bz); }
    static void go(int8_t &cu, int8_t &cz, int ddu, int ddz) {
        cu = int8_t((cu + ddu + W) % W);
        cz = int8_t(cz + ddz);
    }

    // Filled-in corridor pieces. i counts columns, r rows, from the corner.
    static bool openUp(int i, int r) {
        const int a = i < HALF ? i : COLS - 1 - i;
        if (P == 5) return !(a == 1 && r == 2);          // one long block on top
        if (a == 0) return r != 2;                       // beside the tunnels
        return !(HALF == 3 && a == 1 && (r == 0 || r == 3));
    }
    static bool openAcross(int i, int r) {
        if (P == 5) return true;
        if (i == HALF - 1) return r != 1 && r != 4;      // the middle
        const int a = i < HALF ? i : COLS - 2 - i;
        return !(a == 0 && r == 1);
    }
    void build() {
        for (int i = 0; i < W * H; ++i) cell[i] = WALL;
        for (int i = 0; i < COLS; ++i) for (int r = 0; r < ROWS; ++r) {
            cell[r * P * W + i * P] = PELLET;
            for (int k = 1; k < P; ++k) {
                if (r < ROWS - 1 && openUp(i, r)) cell[(r * P + k) * W + i * P] = PELLET;
                if (i < COLS - 1 && openAcross(i, r)) cell[r * P * W + i * P + k] = PELLET;
            }
        }
        for (int k = 0; k < 2; ++k) {
            for (int d = 1; d <= (P == 3 ? 2 : 3); ++d) cell[(DOOR - d) * W + W / 2 - k] = HOUSE;
            cell[3 * W + k * (W - 1)] = cell[12 * W + k * (W - 1)] = BIG;
        }
        left = 0;
        for (int i = 0; i < W * H; ++i) left += cell[i] == PELLET || cell[i] == BIG;
        total = left;
        // Steps to the door, spread out until nothing changes.
        for (int i = 0; i < W * H; ++i) home[i] = 255;
        home[DOOR * W + W / 2] = home[DOOR * W + W / 2 - 1] = 0;
        for (bool more = true; more;) {
            more = false;
            for (int cz = 0; cz < H; ++cz) for (int cu = 0; cu < W; ++cu) {
                const uint8_t here = home[cz * W + cu];
                if (here == 255) continue;
                for (int k = 0; k < 4; ++k) {
                    if (!free(cu, cz, way(k, 0), way(k, 1))) continue;
                    int8_t nu = int8_t(cu), nz = int8_t(cz);
                    go(nu, nz, way(k, 0), way(k, 1));
                    uint8_t &there = home[nz * W + nu];
                    if (there > here + 1) { there = uint8_t(here + 1); more = true; }
                }
            }
        }
    }
    // Ties go to up, left, down, right, in that order.
    static int way(int k, int axis) {
        static const int8_t D[4][2] = {{0, 1}, {-1, 0}, {0, -1}, {1, 0}};
        return D[k][axis];
    }

    void reverseAll() { for (Chaser &c : chasers) if (c.state == OUT) c.turnBack = true; }
    // Game time goes by.
    void pass(uint32_t ms) {
        for (Chaser &c : chasers) if (c.state == HOME) c.leaveMs = c.leaveMs > ms ? c.leaveMs - ms : 0;
        if (scareMs) {  // the hunt waits while they are scared
            scareMs = scareMs > ms ? scareMs - ms : 0;
            if (!scareMs) for (Chaser &c : chasers) c.scared = false;
            return;
        }
        if (phase >= 7) return;
        if (phaseMs > ms) { phaseMs -= ms; return; }
        phaseMs = ++phase < 7 ? PHASES[phase] : 0;
        reverseAll();
    }
    void eat(uint32_t) {
        uint8_t &c = cell[z * W + u];
        if (c != PELLET && c != BIG) return;
        --left;
        if (c == BIG) {
            scareMs = scareTime(level);
            for (Chaser &x : chasers) if (x.state != EYES) x.scared = true;
            reverseAll();
        }
        c = EMPTY;
    }
    Event meet() {
        Event result = Event::None;
        for (Chaser &c : chasers) {
            if (c.state != OUT || c.u != u || c.z != z) continue;
            if (!c.scared) return Event::Lost;
            c.state = EYES;
            c.scared = c.turnBack = false;
            result = Event::Caught;
        }
        return result;
    }
    void step(int i) {
        Chaser &c = chasers[i];
        if (c.state == HOME) {  // straight up and out
            if (++c.z == DOOR) { c.state = OUT; c.du = int8_t(c.u < W / 2 ? -1 : 1); c.dz = 0; }
            return;
        }
        if (c.state == EYES) {
            const uint8_t here = home[c.z * W + c.u];
            if (!here) {
                c.state = HOME;
                c.z = DOOR - 1;
                c.leaveMs = 1000;
                return;
            }
            for (int k = 0; k < 4; ++k) {
                if (!free(c.u, c.z, way(k, 0), way(k, 1))) continue;
                int8_t nu = c.u, nz = c.z;
                go(nu, nz, way(k, 0), way(k, 1));
                if (home[nz * W + nu] < here) { c.u = nu; c.z = nz; c.du = int8_t(way(k, 0)); c.dz = int8_t(way(k, 1)); return; }
            }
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
        if (best < 0) return;  // cannot happen: the maze has no dead ends
        c.du = int8_t(way(best, 0)); c.dz = int8_t(way(best, 1));
        go(c.u, c.z, c.du, c.dz);
    }
};

template <int W, int H, int P>
const uint16_t PelletLogic<W, H, P>::PHASES[7] = {7000, 20000, 7000, 20000, 5000, 20000, 5000};
