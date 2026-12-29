#pragma once
#include <stdint.h>
#include <string.h>

// Rules of the 15 puzzle and 2048. No drawing or hardware:
// tests/face_games_test.cpp plays them. Both boards are 4 x 4, cell 0 top left,
// cell 15 bottom right.
namespace TileLogic {

constexpr int SIDE = 4, CELLS = SIDE * SIDE;
enum Dir : uint8_t { UP, RIGHT, DOWN, LEFT };

class Fifteen {
  public:
    uint8_t cell[CELLS];  // tile 1-15, 0 is the gap
    int gap;
    uint16_t moves;

    void reset() {
        for (int i = 0; i < CELLS; ++i) cell[i] = uint8_t(i + 1);
        gap = CELLS - 1;
        cell[gap] = 0;
        moves = 0;
        cameFrom = -1;
    }
    bool solved() const {
        for (int i = 0; i < CELLS - 1; ++i)
            if (cell[i] != i + 1) return false;
        return true;
    }
    // Slides the tile at c, and any between it and the gap, one cell toward
    // the gap. False if c is not in line with the gap.
    bool slide(int c, Dir &dir) {
        if (c < 0 || c >= CELLS || c == gap) return false;
        const bool row = c / SIDE == gap / SIDE, column = c % SIDE == gap % SIDE;
        if (!row && !column) return false;
        const int step = row ? (c > gap ? 1 : -1) : (c > gap ? SIDE : -SIDE);
        dir = row ? (c > gap ? LEFT : RIGHT) : (c > gap ? UP : DOWN);
        cameFrom = gap;
        for (; gap != c; gap += step) cell[gap] = cell[gap + step];
        cell[gap] = 0;
        ++moves;
        return true;
    }
    // The tile that moves this way into the gap, or -1.
    int mover(Dir dir) const {
        switch (dir) {
            case UP: return gap / SIDE < SIDE - 1 ? gap + SIDE : -1;
            case DOWN: return gap / SIDE > 0 ? gap - SIDE : -1;
            case LEFT: return gap % SIDE < SIDE - 1 ? gap + 1 : -1;
            default: return gap % SIDE > 0 ? gap - 1 : -1;
        }
    }
    // One random real move, never straight back: a board mixed this way can
    // always be solved.
    void mix(uint32_t random) {
        int options[4], n = 0;
        for (int d = 0; d < 4; ++d) {
            const int c = mover(Dir(d));
            if (c >= 0 && c != cameFrom) options[n++] = c;
        }
        Dir unused;
        slide(options[random % uint32_t(n)], unused);
        moves = 0;
    }

  private:
    int cameFrom;
};

class Merge {
  public:
    uint8_t cell[CELLS];  // 0 empty, else the power of two: 1 is 2, 11 is 2048
    uint32_t score;

    void reset() {
        memset(cell, 0, sizeof(cell));
        score = 0;
    }
    // Slides everything one way. Equal tiles that meet become one, once a
    // move. to[c] is where the tile from c went. False if nothing moved.
    bool slide(Dir dir, uint8_t to[CELLS]) {
        bool moved = false;
        uint8_t next[CELLS] = {};
        for (int line = 0; line < SIDE; ++line) {
            int put = 0;
            bool open = false;  // the last tile put may still merge
            for (int i = 0; i < SIDE; ++i) {
                const int from = at(dir, line, i);
                to[from] = uint8_t(from);
                const uint8_t v = cell[from];
                if (!v) continue;
                if (open && next[at(dir, line, put - 1)] == v) {
                    to[from] = uint8_t(at(dir, line, put - 1));
                    ++next[to[from]];
                    score += uint32_t(2) << v;
                    open = false;
                } else {
                    to[from] = uint8_t(at(dir, line, put++));
                    next[to[from]] = v;
                    open = true;
                }
                moved |= to[from] != from;
            }
        }
        memcpy(cell, next, sizeof(cell));
        return moved;
    }
    // A new 2, or one time in ten a 4, in a random empty cell; its cell, or
    // -1 if the board is full.
    int spawn(uint32_t random) {
        int empty = 0;
        for (uint8_t v : cell) empty += !v;
        if (!empty) return -1;
        int pick = int(random / 10 % uint32_t(empty));
        for (int c = 0; c < CELLS; ++c) {
            if (cell[c] || pick--) continue;
            cell[c] = random % 10 ? 1 : 2;
            return c;
        }
        return -1;
    }
    bool over() const {
        for (int c = 0; c < CELLS; ++c) {
            if (!cell[c]) return false;
            if (c % SIDE < SIDE - 1 && cell[c] == cell[c + 1]) return false;
            if (c / SIDE < SIDE - 1 && cell[c] == cell[c + SIDE]) return false;
        }
        return true;
    }
    int best() const {
        int b = 0;
        for (uint8_t v : cell) if (v > b) b = v;
        return b;
    }

  private:
    // The i-th cell of a line, counted from the side things slide to.
    static int at(Dir dir, int line, int i) {
        switch (dir) {
            case UP: return i * SIDE + line;
            case DOWN: return (SIDE - 1 - i) * SIDE + line;
            case LEFT: return line * SIDE + i;
            default: return line * SIDE + SIDE - 1 - i;
        }
    }
};

// The biggest tile made by one slide (2 is a 4), or 0. Counting up from the
// smallest: tiles there were, plus those just made from the value below, less
// those there are now, are the ones that merged.
inline int biggestMerge(const uint8_t before[CELLS], const uint8_t after[CELLS]) {
    int biggest = 0, made = 0;
    for (int v = 1; v < 24; ++v) {
        int had = 0, has = 0;
        for (int c = 0; c < CELLS; ++c) {
            had += before[c] == v;
            has += after[c] == v;
        }
        made = (had + made - has) / 2;
        if (made > 0) biggest = v + 1;
    }
    return biggest;
}

// ---- What the page sends (move:N) ----
// 0-15 the tile tapped, 16-19 a swipe (Dir), 32 the numbers, 33 on a picture.
constexpr uint8_t SWIPE = 16, LOOK = 32;

// Dots 1 to 4 in the middle 2 x 2 of a tile: top left, bottom right, top
// right, bottom left. i, j are 0 or 1, from the top left.
inline bool dotLit(int dots, int i, int j) {
    static const uint8_t ORDER[2][2] = {{1, 3}, {4, 2}};  // [j][i]
    return dots >= ORDER[j][i];
}

struct Picture {
    const char *name;
    uint8_t icon;
};
// TouchPadPage.h lists the same pictures; the host test compares.
static const Picture PICTURES[] = {
    {"Butterfly", 85}, {"Pizza", 30}, {"Peace", 23}, {"Mushroom", 49},
    {"Fire", 73}, {"Sun", 69}, {"Lotus", 61}, {"Eye", 53},
};
constexpr int PICTURE_COUNT = sizeof(PICTURES) / sizeof(PICTURES[0]);

// Dots: a color for each row. Full value (rule 19).
static const uint32_t ROW_COLORS[SIDE] = {0xFF0000, 0xFFC800, 0x00FF00, 0x0000FF};
// 2048: red, orange, yellow, green, blue, indigo, violet, white for 2 to 256.
// Blue leans to sky and indigo is the LEDs' pure blue, so the two can be told
// apart. Then patterns: 512 red and blue checks two lights wide (one light each
// would blur to purple), 1024 rainbow across, 2048 rainbow up and down, 4096 a
// color that cycles, and past that the cycling color around a white middle.
constexpr int PLAIN = 8, CHECKS = 9, ACROSS = 10, UPRIGHT = 11, CYCLE = 12;
static const uint32_t VALUE_COLORS[PLAIN] = {0xFF0000, 0xFF6400, 0xFFDC00, 0x00FF00, 0x0096FF,
                                             0x1E00FF, 0xAA00FF, 0xFFFFFF};
// Red, yellow, green, blue: the four lights of a rainbow tile.
static const uint32_t RAINBOW[SIDE] = {0xFF0000, 0xFFDC00, 0x00FF00, 0x0064FF};

}  // namespace TileLogic
