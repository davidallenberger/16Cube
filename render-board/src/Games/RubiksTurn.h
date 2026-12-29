#pragma once
// Turning any of the nine layers of the 3x3x3 puzzle, for the tablet's flick
// control. Pure, host-tested; the page (TouchPadPage.h) uses the same rule.
// A quarter turn of +1 about axis a takes the next two axes (b, c) to (-c, b).
#include <stdint.h>

namespace RubiksTurn {
    // Outward direction of each Rubiks::Face: up down front back left right.
    static const int8_t NORMAL[6][3] = {{0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {-1, 0, 0}, {1, 0, 0}};

    inline void spin(int axis, int dir, int8_t v[3]) {
        const int b = (axis + 1) % 3, c = (axis + 2) % 3;
        const int8_t vb = v[b], vc = v[c];
        v[b] = int8_t(-dir * vc);
        v[c] = int8_t(dir * vb);
    }
    inline int faceOf(const int8_t n[3]) {
        for (int f = 0; f < 6; ++f) {
            if (NORMAL[f][0] == n[0] && NORMAL[f][1] == n[1] && NORMAL[f][2] == n[2]) return f;
        }
        return 0;
    }

    template <typename Cubie>
    void turn(Cubie (*cube)[3][3], int axis, int layer, int dir) {
        Cubie old[3][3][3];
        for (int x = 0; x < 3; ++x)
            for (int y = 0; y < 3; ++y)
                for (int z = 0; z < 3; ++z) old[x][y][z] = cube[x][y][z];
        for (int x = 0; x < 3; ++x)
            for (int y = 0; y < 3; ++y)
                for (int z = 0; z < 3; ++z) {
                    const int at[3] = {x, y, z};
                    if (layer < 3 && at[axis] != layer) continue; // 3: the whole cube
                    int8_t p[3] = {int8_t(x - 1), int8_t(y - 1), int8_t(z - 1)};
                    spin(axis, dir, p);
                    Cubie &to = cube[p[0] + 1][p[1] + 1][p[2] + 1];
                    for (int f = 0; f < 6; ++f) {
                        int8_t n[3] = {NORMAL[f][0], NORMAL[f][1], NORMAL[f][2]};
                        spin(axis, dir, n);
                        to.colors[faceOf(n)] = old[x][y][z].colors[f];
                    }
                }
    }

    // The 54 stickers as text: faces in order, then x, y, z rising.
    template <typename Cubie, typename Letter>
    void stickers(Cubie (*cube)[3][3], Letter letter, char out[55]) {
        int n = 0;
        for (int f = 0; f < 6; ++f) {
            for (int x = 0; x < 3; ++x)
                for (int y = 0; y < 3; ++y)
                    for (int z = 0; z < 3; ++z) {
                        const int p[3] = {x - 1, y - 1, z - 1};
                        const int along = p[0] * NORMAL[f][0] + p[1] * NORMAL[f][1] + p[2] * NORMAL[f][2];
                        if (along == 1) out[n++] = letter(cube[x][y][z].colors[f]);
                    }
        }
        out[n] = 0;
    }
    inline bool solved(const char s[55]) {
        for (int f = 0; f < 6; ++f)
            for (int i = 1; i < 9; ++i)
                if (s[f * 9 + i] != s[f * 9]) return false;
        return true;
    }
}
