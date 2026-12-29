#pragma once
// Pacman rules (files keep the first name, Pellet), without drawing or
// hardware, so the host test can play them. A small maze on one face:
// everyone keeps to its corridors.
//
// The mazes are drawn below, one after another for successive levels. On the
// 16-wide face their blocks are at least three lights thick and drawn as
// outlines, so there is dark space between the lines. The 10-wide face has no
// room for that and keeps its first maze.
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

// The left half of a maze, top row first; the right half mirrors it.
// '#' wall, '.' pellet, 'o' big pellet, '=' the chasers' house. The house
// opens into the row above it (door). The tunnel rows wrap around the sides.
struct PelletBoard {
    const char *rows[16];
    int8_t door, tunnelLow, tunnelHigh;
};
template <int W> struct PelletBoards;
template <> struct PelletBoards<16> {
    static constexpr int COUNT = 4;
    static const PelletBoard &get(int i) {
        static const PelletBoard B[COUNT] = {
            {{"........",
              ".#######",
              ".#######",
              "O#######",
              ".#######",
              "........",
              ".####.#=",
              ".####.#=",
              ".####.#=",
              ".####.##",
              "........",
              ".####.##",
              "O####.##",
              ".####.##",
              ".####.##",
              "........"}, 10, 5, 10},
            {{"........",
              ".####.##",
              "O####.##",
              ".####.##",
              "........",
              ".####.#=",
              ".####.#=",
              ".####.#=",
              ".####.##",
              "........",
              ".###.###",
              ".###.###",
              "O###.###",
              ".###.###",
              ".###.###",
              "........"}, 11, 6, 11},
            {{"........",
              ".###.###",
              ".###.###",
              "O###.###",
              ".###.###",
              ".###....",
              ".###.##=",
              ".###.##=",
              ".###.##=",
              ".###.###",
              "........",
              ".#######",
              "O#######",
              ".#######",
              ".#######",
              "........"}, 10, 5, 13},
            {{"........",
              ".#######",
              ".#######",
              "O#######",
              ".....###",
              "####....",
              "####.##=",
              "####.##=",
              "####.##=",
              "####.###",
              "........",
              ".###.###",
              "O###.###",
              ".###.###",
              ".###.###",
              "........"}, 10, 5, 11},
        };
        return B[i];
    }
};
template <> struct PelletBoards<10> {
    static constexpr int COUNT = 1;
    static const PelletBoard &get(int) {
        static const PelletBoard B = {
            {".....", ".##.#", ".##.#", "O...#", ".##.#", ".##.#", ".....", "###.=",
             "###.=", ".....", ".##.#", ".##.#", "O##.#", ".##.#", ".##.#", "....."}, 9, 6, 9};
        return B;
    }
};

template <int W, int H>
class PelletLogic {
  public:
    enum class Event : uint8_t { None, Lost, Won, Caught };
    enum Cell : uint8_t { WALL, EMPTY, PELLET, BIG, HOUSE };
    enum Name : uint8_t { RED, PINK, CYAN, ORANGE };
    enum State : uint8_t { HOME, OUT, EYES };  // Eyes: caught, on the way home

    static constexpr int CHASERS = 4;
    // Time per light, so crossing the 16-wide face (15 steps) takes 4.1 s,
    // about what the arcade's level 1 takes while eating (slower; it was 220, 3.3 s).
    static constexpr uint32_t PLAYER_MS = 275;
    static constexpr uint32_t EYES_MS = 88;
    static constexpr uint32_t FLASH_MS = 2000;  // the last part of the scare
    typedef PelletBoards<W> Boards;
    static constexpr int BYTES = 2 * W * H;     // the caller's memory
    static_assert(W % 2 == 0 && H == 16, "the mazes are 16 high and mirrored");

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
    int boardNumber() const { return (level - 1) % Boards::COUNT; }
    const PelletBoard &board() const { return Boards::get(boardNumber()); }
    bool tunnel(int cz) const { return cz == board().tunnelLow || cz == board().tunnelHigh; }

    void startLevel(int newLevel, uint32_t now, uint32_t seed) {
        level = newLevel;
        rng = seed ? seed : 1;
        build();
        startLife(now);
    }
    // Pellets stay eaten; everyone goes back to their places and waits for
    // the player's first move.
    void startLife(uint32_t now) {
        u = W / 2;
        z = 0;
        du = dz = wantU = wantZ = 0;
        eat(now);
        scareMs = 0;
        phase = 0;
        phaseMs = PHASES[0];
        lastMs = movedMs = now;
        const int DOOR = board().door;
        static const uint16_t LEAVE[CHASERS] = {0, 1250, 5000, 10000};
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
    void turn(int8_t ndu, int8_t ndz) {
        if (ndu || ndz) {
            wantU = ndu;
            wantZ = ndz;
        }
    }
    bool waiting() const { return !du && !dz; }
    uint32_t scareLeft() const { return scareMs; }
    bool hunting() const { return phase % 2; }
    static uint32_t scareTime(int level) { return level < 5 ? uint32_t(7 - level) * 1250 : 2500; }

    // 359 ms a step at level 1 (5.4 s across), 16 less each level, never as
    // fast as you. Slowed with the player.
    uint32_t chaserMs(int i) const {
        const int ms = 375 - 16 * level;
        const uint32_t step = ms < 291 ? 291 : ms;
        // Red hurries when few pellets are left.
        return i == RED && left * 5 < total ? step * 9 / 10 : step;
    }

    Event tick(uint32_t now) {
        if (waiting()) {
            if (free(u, z, wantU, wantZ)) {
                du = wantU;
                dz = wantZ;
            }
            lastMs = movedMs = now;
            for (Chaser &c : chasers) c.movedMs = now;
            if (waiting()) return Event::None;
        }
        pass(now - lastMs);
        lastMs = now;

        Event result = Event::None;
        if (uint32_t(now - movedMs) >= PLAYER_MS) {
            if (free(u, z, wantU, wantZ)) {
                du = wantU;
                dz = wantZ;
            }
            if (free(u, z, du, dz)) {
                movedMs = stepped(movedMs, PLAYER_MS, now);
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
            if (c.state == HOME && c.leaveMs) {
                c.movedMs = now;
                continue;
            }
            uint32_t ms = chaserMs(i);
            if (c.state == EYES) ms = EYES_MS;
            else if (c.scared) ms = ms * 8 / 5;
            if (uint32_t(now - c.movedMs) < ms) continue;
            c.movedMs = stepped(c.movedMs, ms, now);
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
        tu = u;
        tz = z;
        if (i == PINK) {
            tu += LEAD * du;
            tz += LEAD * dz;
        }
        if (i == CYAN) {
            tu = 2 * (u + du) - chasers[RED].u;
            tz = 2 * (z + dz) - chasers[RED].z;
        }
        if (i == ORANGE && apart(chasers[i].u, chasers[i].z, u, z) <= 25) {
            tu = 0;
            tz = 0;
        }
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
    // When a step counts as taken: on schedule, however long the frames are;
    // from now after a wait (at a wall, say), so nobody rushes to catch up.
    static uint32_t stepped(uint32_t moved, uint32_t ms, uint32_t now) {
        return uint32_t(now - moved) < 2 * ms ? moved + ms : now;
    }
    static constexpr int LEAD = W >= 16 ? 5 : 3;  // how far ahead pink aims
    static const uint16_t PHASES[7];  // corners, hunt, corners, ... then hunt

    uint8_t *cell, *home;  // home: steps to the house door, for the eyes
    int level = 1, phase = 0;
    int8_t wantU = 0, wantZ = 0;
    uint32_t movedMs = 0, lastMs = 0, phaseMs = 0, scareMs = 0, rng = 1;

    uint32_t random() {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        return rng;
    }
    static int apart(int au, int az, int bu, int bz) { return (au - bu) * (au - bu) + (az - bz) * (az - bz); }
    static void go(int8_t &cu, int8_t &cz, int ddu, int ddz) {
        cu = int8_t((cu + ddu + W) % W);
        cz = int8_t(cz + ddz);
    }

    void build() {
        const int DOOR = board().door;
        for (int cz = 0; cz < H; ++cz)
            for (int cu = 0; cu < W; ++cu) {
                const char c = board().rows[H - 1 - cz][cu < W / 2 ? cu : W - 1 - cu];
                cell[cz * W + cu] = c == '.' ? PELLET : c == 'O' ? BIG : c == '=' ? HOUSE : WALL;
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
        if (phaseMs > ms) {
            phaseMs -= ms;
            return;
        }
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
            if (++c.z == board().door) {
                c.state = OUT;
                c.du = int8_t(c.u < W / 2 ? -1 : 1);
                c.dz = 0;
            }
            return;
        }
        if (c.state == EYES) {
            const uint8_t here = home[c.z * W + c.u];
            if (!here) {
                c.state = HOME;
                c.z = int8_t(board().door - 1);
                c.leaveMs = 1250;
                return;
            }
            for (int k = 0; k < 4; ++k) {
                if (!free(c.u, c.z, way(k, 0), way(k, 1))) continue;
                int8_t nu = c.u, nz = c.z;
                go(nu, nz, way(k, 0), way(k, 1));
                if (home[nz * W + nu] < here) {
                    c.u = nu;
                    c.z = nz;
                    c.du = int8_t(way(k, 0));
                    c.dz = int8_t(way(k, 1));
                    return;
                }
            }
            return;
        }
        if (c.turnBack) {
            c.turnBack = false;
            if (free(c.u, c.z, -c.du, -c.dz)) {
                c.du = int8_t(-c.du);
                c.dz = int8_t(-c.dz);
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
            if (best < 0 || score < bestScore) {
                best = k;
                bestScore = score;
            }
        }
        if (best < 0) return;  // cannot happen: the maze has no dead ends
        c.du = int8_t(way(best, 0));
        c.dz = int8_t(way(best, 1));
        go(c.u, c.z, c.du, c.dz);
    }
};

template <int W, int H>
const uint16_t PelletLogic<W, H>::PHASES[7] = {8750, 25000, 8750, 25000, 6250, 25000, 6250};
