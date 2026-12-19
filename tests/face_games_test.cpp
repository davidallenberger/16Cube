// Rules of Crossing 2D, Pellet Chase 2D and the tablet's Rubik's turns,
// played by simple bots on both canvas widths. No drawing or hardware.
#include "../render-board/src/Games/CrossingLogic.h"
#include "../render-board/src/Games/PelletLogic.h"
#include "../render-board/src/Games/RubiksTurn.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <queue>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

// A patient player: hop up when that spot stays good for a moment.
template <int W> static void testCrossing() {
    typedef CrossingLogic<W, 16> Game;
    typedef typename Game::Event Event;
    int wins = 0, lost = 0;
    for (int level = 1; level <= 12; ++level) {
        Game g;
        g.start(level, 0);
        CHECK(g.u == W / 2 && g.z == 0);
        bool won = false;
        for (uint32_t t = 1; t < 300000 && !won; t += 16) {
            const int z = g.z;
            Event e = g.tick(t);
            CHECK(g.z == z && g.u >= 0 && g.u < W);
            if (e == Event::None && t % 160 < 16) {
                // Try each hop on a copy and keep the one that lives longest.
                static const int H[4][2] = {{0, 1}, {0, 0}, {-1, 0}, {1, 0}};
                int best = 1, bestScore = -1;
                for (int k = 0; k < 4; ++k) {
                    Game c = g;
                    Event f = k == 1 ? Event::None : c.hop(H[k][0], H[k][1]);
                    int alive = 0;
                    if (f == Event::Won) alive = 1000;
                    else if (f == Event::None) while (alive < 25 && c.tick(t + 16 * ++alive) == Event::None) {}
                    // Equal choices: go up, else drift to the middle.
                    const int off = c.u > W / 2 ? c.u - W / 2 : W / 2 - c.u;
                    const int score = alive * 40 + (k == 0 ? 30 : 0) - off;
                    if (score > bestScore) { bestScore = score; best = k; }
                }
                if (best != 1) e = g.hop(H[best][0], H[best][1]);
            }
            // Standing on the road next to no car, or on a log: always true.
            if (e == Event::None && Game::kind(g.z) == Game::ROAD) CHECK(!g.covered(g.u, g.z));
            if (e == Event::None && Game::kind(g.z) == Game::RIVER) CHECK(g.covered(g.u, g.z));
            if (e == Event::Lost) { ++lost; g.home(); }
            if (e == Event::Won) { won = true; ++wins; }
        }
        if (!won) std::printf("  level %d not won, stopped on row %d at %d\n", level, g.z, g.u);
    }
    CHECK(wins == 12);
    // Running straight up without looking should usually fail.
    int blind = 0;
    for (int start = 0; start < 200; ++start) {
        Game g;
        g.start(1, 0);
        Event e = Event::None;
        uint32_t t = start * 97;
        g.tick(t);
        while (e == Event::None) { t += 200; e = g.tick(t); if (e == Event::None) e = g.hop(0, 1); }
        blind += e == Event::Won;
    }
    CHECK(blind < 100);
    std::printf("Crossing %d wide: %d of 12 levels won with %d lives lost; running blind wins %d of 200\n", W, wins, lost, blind);
}

// Go to the nearest pellet by a path that keeps away from the chasers.
template <int W> static void testPellets() {
    typedef PelletLogic<W, 16> Game;
    typedef typename Game::Event Event;
    static uint8_t cells[W * 16];
    int cleared = 0, caught = 0, livesLost = 0;
    uint32_t longest = 0;
    for (uint32_t seed = 1; seed <= 40; ++seed) {
        Game g(cells);
        g.startLevel(1, 0, seed * 7919);
        CHECK(g.left == W * 16 - 1 && g.waiting());
        CHECK(g.tick(50000) == Event::None);  // nobody moves before you do
        uint32_t t = 50000;
        int lives = 3;
        bool won = false;
        while (lives && !won && t < 900000) {
            // Breadth first over the wrapping face.
            static int8_t first[W * 16];
            memset(first, -1, sizeof(first));
            static const int8_t D[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
            std::queue<int> q;
            int go = -1, escape = 0, far = -1;
            q.push(g.z * W + g.u);
            first[g.z * W + g.u] = 4;
            while (!q.empty() && go < 0) {
                const int at = q.front(); q.pop();
                for (int k = 0; k < 4; ++k) {
                    const int u = (at % W + D[k][0] + W) % W, z = (at / W + D[k][1] + 16) % 16, n = z * W + u;
                    if (first[n] >= 0) continue;
                    int near = 99;
                    for (const typename Game::Chaser &c : g.chasers) {
                        if (c.resting || g.timid(c, t)) continue;
                        const int d = abs(Game::delta(c.u, u, W)) + abs(Game::delta(c.z, z, 16));
                        if (d < near) near = d;
                    }
                    if (first[at] == 4 && near > far) { far = near; escape = k; }
                    if (near < 3) continue;
                    first[n] = first[at] == 4 ? int8_t(k) : first[at];
                    if (g.at(u, z)) { go = first[n]; break; }
                    q.push(n);
                }
            }
            if (go < 0) go = escape;
            g.turn(D[go][0], D[go][1]);
            t += 16;
            const Event e = g.tick(t);
            int count = 0;
            for (uint8_t c : cells) count += c != 0;
            CHECK(count == g.left);
            CHECK(g.u >= 0 && g.u < W && g.z >= 0 && g.z < 16);
            if (e == Event::Won) { won = true; CHECK(!g.left); }
            if (e == Event::Caught) ++caught;
            if (e == Event::Lost) { --lives; ++livesLost; g.startLife(t); }
        }
        cleared += won;
        if (won && t - 50000 > longest) longest = t - 50000;
    }
    CHECK(cleared >= 20);  // winnable (this bot reacts perfectly; people do not)
    // Standing still in one corner loses: the chasers do find you.
    Game g(cells);
    g.startLevel(1, 0, 5);
    g.turn(1, 0);
    uint32_t t = 0;
    while (t < 60000 && g.tick(t += 16) != Event::Lost) {}
    CHECK(t < 60000);
    std::printf("Pellet Chase %d wide: bot cleared %d of 40 games, %d lives lost, %d chasers caught, longest %u s\n",
                W, cleared, livesLost, caught, unsigned(longest / 1000));
}

struct Cubie { int colors[6]; };
static char letter(int c) { return "WYGBOR"[c]; }
static void fresh(Cubie (*c)[3][3]) {
    for (int x = 0; x < 3; ++x) for (int y = 0; y < 3; ++y) for (int z = 0; z < 3; ++z)
        for (int f = 0; f < 6; ++f) c[x][y][z].colors[f] = f;
}
static void testTurns() {
    Cubie cube[3][3][3];
    char a[55], b[55];
    fresh(cube);
    RubiksTurn::stickers(cube, letter, a);
    CHECK(!strcmp(a, "WWWWWWWWWYYYYYYYYYGGGGGGGGGBBBBBBBBBOOOOOOOOORRRRRRRRR"));
    CHECK(RubiksTurn::solved(a));
    for (int axis = 0; axis < 3; ++axis) for (int layer = 0; layer < 3; ++layer) {
        fresh(cube);
        RubiksTurn::turn(cube, axis, layer, 1);
        RubiksTurn::stickers(cube, letter, b);
        CHECK(strcmp(a, b) && !RubiksTurn::solved(b));
        for (const char *c = "WYGBOR"; *c; ++c) {
            int n = 0;
            for (const char *s = b; *s; ++s) n += *s == *c;
            CHECK(n == 9);
        }
        for (int i = 0; i < 3; ++i) RubiksTurn::turn(cube, axis, layer, 1);
        RubiksTurn::stickers(cube, letter, b);
        CHECK(!strcmp(a, b));
    }
    // A fixed run of turns. The page's copy of the rule must give the same
    // text (checked by hand in the browser when either side changes).
    fresh(cube);
    static const int RUN[6][3] = {{0, 0, 1}, {1, 1, -1}, {2, 2, 1}, {0, 1, -1}, {1, 2, 1}, {2, 0, -1}};
    for (const int *r : RUN) RubiksTurn::turn(cube, r[0], r[1], r[2]);
    RubiksTurn::stickers(cube, letter, b);
    std::printf("Rubik's turns: %s\n", b);
    for (int i = 5; i >= 0; --i) RubiksTurn::turn(cube, RUN[i][0], RUN[i][1], -RUN[i][2]);
    RubiksTurn::stickers(cube, letter, b);
    CHECK(RubiksTurn::solved(b));
}

int main() {
    testCrossing<16>();
    testCrossing<10>();
    testPellets<16>();
    testPellets<10>();
    testTurns();
    return failures ? EXIT_FAILURE : 0;
}
