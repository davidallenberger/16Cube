// Draw 3D: messages from the page and the guide's lines. No hardware.
#include "../render-board/src/Games/DrawLogic.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace DrawLogic;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

static int count(const Guide &g, const int size[3]) {
    int n = 0, at[3];
    for (at[0] = 0; at[0] < size[0]; ++at[0]) for (at[1] = 0; at[1] < size[1]; ++at[1])
        for (at[2] = 0; at[2] < size[2]; ++at[2]) n += onGuide(g, at, size);
    return n;
}

int main() {
    Cells c;
    CHECK(parseCells("v:c:0f01ff", 16, 16, 16, c) && c.color == 12 && c.count == 2);
    CHECK(c.at[0] == 16 * 15 && c.at[1] == 1 + 16 * (15 + 16 * 15));
    CHECK(parseCells("v:0:000", 16, 16, 16, c) && c.color == 0);
    const char *bad[] = {"v:1:", "v:1:00", "v:1:0000", "v:d:000", "v:1:00g", "v:1000", "v:", "v", "x:1:000", "v:1:00F", "v:1:000 "};
    for (const char *b : bad) CHECK(!parseCells(b, 16, 16, 16, c));
    CHECK(!parseCells("v:1:a00", 10, 10, 16, c) && parseCells("v:1:99f", 10, 10, 16, c));
    const std::string most = "v:1:" + std::string(3 * MAX_CELLS, '0');
    CHECK(int(most.size()) == MAX_MESSAGE && parseCells(most.c_str(), 16, 16, 16, c) && c.count == MAX_CELLS);
    CHECK(!parseCells((most + "000").c_str(), 16, 16, 16, c));

    Guide g;
    CHECK(parseGuide("g:2:0:75:75:75:50", g) && g.kind == Guide::BALL && g.size == 50);
    CHECK(!parseGuide("g:4:0:0:0:0:0", g) && !parseGuide("g:1:3:0:0:0:0", g) && !parseGuide("g:1:0:0:0:0", g) &&
          !parseGuide("g:1:0:0:0:0:0x", g) && !parseGuide("g:2:0:0:0:0:-5", g));
    const int sizes[2][3] = {{16, 16, 16}, {10, 10, 16}};
    for (const int *size : sizes) {
        const int16_t m[3] = {int16_t(size[0] * 5 - 5), int16_t(size[1] * 5 - 5), int16_t(size[2] * 5 - 5)};
        for (uint8_t axis = 0; axis < 3; ++axis) {
            const int b = size[(axis + 1) % 3], e = size[(axis + 2) % 3];
            for (int pos = 0; pos < size[axis]; ++pos) {
                int16_t at[3] = {m[0], m[1], m[2]};
                at[axis] = int16_t(pos * 10);
                const Guide sheet = {Guide::SHEET, axis, at[0], at[1], at[2], 0};
                CHECK(count(sheet, size) == 2 * b + 2 * e - 4);
            }
        }
        for (int r = 10; r <= size[0] * 5 - 5; r += 3) {
            const Guide ball = {Guide::BALL, 0, m[0], m[1], m[2], int16_t(r)};
            const Guide box = {Guide::BOX, 0, m[0], m[1], m[2], int16_t(r)};
            const int nb = count(ball, size), nx = count(box, size);
            CHECK(nb >= 6 && nb < 260 && nx >= 8 && nx <= 176);
        }
        const Guide whole = {Guide::BOX, 0, m[0], m[1], m[2], 75};
        CHECK(count(whole, size) == 4 * (size[0] + size[1] + size[2]) - 16);
        CHECK(count(Guide(), size) == 0);
    }
    if (!failures) std::printf("Draw 3D: messages, bad input and guide lines on both canvases: OK\n");
    return failures ? EXIT_FAILURE : 0;
}
