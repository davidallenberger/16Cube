// Rules of Crossing 2D, Pellet Chase 2D and the tablet's Rubik's turns,
// played by simple bots on both canvas widths. No drawing or hardware.
#include <algorithm>
#include <cstdlib>
#include "../render-board/src/Games/CrossingLogic.h"
#include "../render-board/src/Games/PelletLogic.h"
#include "../render-board/src/Games/Pellet2x2Logic.h"
#include "../render-board/src/Games/RubiksTurn.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <queue>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

// A patient player: hop when that spot stays good for a moment, and into a
// home only when one is lined up.
template <int W> static void testCrossing() {
    typedef CrossingLogic<W, 16> Game;
    typedef typename Game::Event Event;
    int wins = 0, lost = 0;
    for (int level = 1; level <= 12; ++level) {
        Game g;
        g.start(level, 0);
        CHECK(g.u == W / 2 - 1 && g.row == 0);
        bool won = false;
        for (uint32_t t = 1; t < 900000 && !won; t += 16) {
            const int row = g.row;
            Event e = g.tick(t);
            CHECK(g.row == row && g.u >= 0 && g.u <= W - 2);
            if (e == Event::None && t % 160 < 16) {
                // Try each hop on a copy and keep the one that lives longest.
                static const int H[4][2] = {{0, 1}, {0, 0}, {-1, 0}, {1, 0}};
                int best = 1, bestScore = -1;
                for (int k = 0; k < 4; ++k) {
                    Game c = g;
                    Event f = k == 1 ? Event::None : c.hop(H[k][0], H[k][1], t);
                    int alive = 0;
                    if (f == Event::Won || f == Event::Home) alive = 1000;
                    else if (f == Event::None) while (alive < 25 && c.tick(t + 16 * ++alive) == Event::None) {}
                    // Equal choices: go up, else toward the nearest empty home.
                    int off = W;
                    for (int i = 0; i < Game::HOME_COUNT; ++i)
                        if (!c.filled[i]) off = std::min(off, std::abs(c.u - Game::homeAt(i)));
                    const int score = alive * 40 + (k == 0 && g.row < Game::RIVER_LAST ? 30 : 0) - off;
                    if (score > bestScore) { bestScore = score; best = k; }
                }
                if (best != 1) e = g.hop(H[best][0], H[best][1], t);
            }
            // Standing on the road next to no car, or wholly on a log: always true.
            if (e == Event::None && Game::kind(g.row) == Game::ROAD) CHECK(!g.covered(g.u, g.row) && !g.covered(g.u + 1, g.row));
            if (e == Event::None && Game::kind(g.row) == Game::RIVER) CHECK(g.covered(g.u, g.row) && g.covered(g.u + 1, g.row));
            if (e == Event::Lost) { ++lost; g.home(); }
            if (e == Event::Home) g.home();
            if (e == Event::Won) { won = true; ++wins; }
        }
        if (!won) std::printf("  level %d not won, stopped on row %d at %d\n", level, g.row, g.u);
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
        while (e == Event::None) { t += 600; e = g.tick(t); if (e == Event::None) e = g.hop(0, 1, t); }
        blind += e != Event::Lost;
    }
    CHECK(blind < 100);
    std::printf("Crossing %d wide: %d of 12 levels won with %d lives lost; running blind lives %d of 200\n", W, wins, lost, blind);
}

// The maze itself, then whole games by a bot that looks a few steps ahead.
template <int W> static void testPellets() {
    typedef PelletLogic<W, 16> Game;
    typedef typename Game::Event Event;
    static uint8_t memory[Game::BYTES];
    static const int8_t D[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
    Game g(memory);
    g.startLevel(1, 0, 7);
    int reached = 0, open = 0, big = 0;
    for (int z = 0; z < 16; ++z) {
        for (int u = 0; u < W; ++u) {
            const int c = g.at(u, z);
            if (g.at(W - 1 - u, z) != c && c != Game::EMPTY) CHECK(g.at(W - 1 - u, z) == Game::EMPTY);  // mirrored
            std::putchar(c == Game::WALL ? '#' : c == Game::HOUSE ? '=' : c == Game::BIG ? 'O' : c == Game::EMPTY ? ' ' : '.');
            if (c == Game::WALL || c == Game::HOUSE) continue;
            ++open;
            big += c == Game::BIG;
            int ways = 0;
            for (const int8_t *d : D) ways += g.free(u, z, d[0], d[1]);
            CHECK(ways >= 2);  // no dead ends
            // No open squares: never four corridor lights in a block.
            if (u + 1 < W && z + 1 < 16) {
                int walls = 0;
                for (int k = 0; k < 4; ++k) { const int n = g.at(u + k % 2, z + k / 2); walls += n == Game::WALL || n == Game::HOUSE; }
                CHECK(walls > 0);
            }
        }
        std::putchar('\n');
    }
    CHECK(big == 4 && g.left == open - 1);
    static bool seen[16][W];
    memset(seen, 0, sizeof(seen));
    std::queue<int> q;
    q.push(g.u); seen[0][g.u] = true;
    while (!q.empty()) {
        const int u = q.front() % W, z = q.front() / W; q.pop(); ++reached;
        for (const int8_t *d : D) if (g.free(u, z, d[0], d[1])) {
            const int nu = (u + d[0] + W) % W, nz = z + d[1];
            if (!seen[nz][nu]) { seen[nz][nu] = true; q.push(nz * W + nu); }
        }
    }
    CHECK(reached == open);

    // Each chaser's own target while hunting.
    uint32_t t = 1000;
    CHECK(g.tick(50000) == Event::None && g.waiting());  // nobody moves before you
    g.startLevel(1, 0, 7);
    int tu, tz;
    g.target(Game::RED, tu, tz); CHECK(tu == W - 1 && tz == 15);
    g.target(Game::ORANGE, tu, tz); CHECK(tu == 0 && tz == 0);
    g.turn(1, 0);
    g.tick(t);
    while (!g.hunting() && t < 20000) g.tick(t += 16), g.u = W / 2, g.z = 0;
    CHECK(t > 7900 && t < 8200);
    g.u = 6; g.z = 6; g.du = 0; g.dz = 1;
    g.chasers[Game::RED].u = 3; g.chasers[Game::RED].z = 6;
    g.target(Game::RED, tu, tz); CHECK(tu == 6 && tz == 6);
    g.target(Game::PINK, tu, tz); CHECK(tu == 6 && tz == 9);
    g.target(Game::CYAN, tu, tz); CHECK(tu == 9 && tz == 8);
    g.chasers[Game::ORANGE].u = 6; g.chasers[Game::ORANGE].z = 12;
    g.target(Game::ORANGE, tu, tz); CHECK(tu == 6 && tz == 6);
    g.chasers[Game::ORANGE].z = 11;
    g.target(Game::ORANGE, tu, tz); CHECK(tu == 0 && tz == 0);
    CHECK(Game::scareTime(1) == 6000 && Game::scareTime(4) == 3000 && Game::scareTime(9) == 2000);

    int cleared = 0, caught = 0, livesLost = 0, games = 40;
    uint32_t longest = 0;
    for (int seed = 1; seed <= games; ++seed) {
        g.startLevel(1, 0, seed * 7919);
        t = 0;
        int lives = 3;
        bool won = false;
        uint32_t scaredSince = 0;
        while (lives && !won && t < 900000) {
            // Nearest pellet by a path that stays out of every chaser's reach.
            static int steps[16 * W], first[16 * W];
            for (int i = 0; i < 16 * W; ++i) first[i] = -1;
            std::queue<int> path;
            const int from = g.z * W + g.u;
            first[from] = 4; steps[from] = 0; path.push(from);
            int go = -1, escape = -1, room = -1;
            while (!path.empty() && go < 0) {
                const int at = path.front(); path.pop();
                for (int k = 0; k < 4; ++k) {
                    if (!g.free(at % W, at / W, D[k][0], D[k][1])) continue;
                    const int u = (at % W + D[k][0] + W) % W, z = at / W + D[k][1], n = z * W + u;
                    if (first[n] >= 0) continue;
                    int near = 99;
                    for (const typename Game::Chaser &c : g.chasers) {
                        if (c.state != Game::OUT || (c.scared && g.scareLeft() > 800)) continue;
                        const int d = abs(c.u - u) + abs(c.z - z);
                        if (d < near) near = d;
                    }
                    if (at == from && near > room) { room = near; escape = k; }
                    if (near < 3) continue;
                    first[n] = at == from ? k : first[at];
                    steps[n] = steps[at] + 1;
                    if (g.at(u, z) == Game::PELLET || g.at(u, z) == Game::BIG) { go = first[n]; break; }
                    path.push(n);
                }
            }
            if (go < 0) go = escape;
            if (go >= 0) g.turn(D[go][0], D[go][1]);
            const Event e = g.tick(t += 16);
            int count = 0;
            for (int z = 0; z < 16; ++z) for (int u = 0; u < W; ++u) count += g.at(u, z) == Game::PELLET || g.at(u, z) == Game::BIG;
            CHECK(count == g.left);
            CHECK(g.at(g.u, g.z) != Game::WALL && g.at(g.u, g.z) != Game::HOUSE);
            bool anyScared = false;
            for (const typename Game::Chaser &c : g.chasers) {
                const int under = g.at(c.u, c.z);
                CHECK(under != Game::WALL && (c.state == Game::OUT || c.state == Game::EYES ? under != Game::HOUSE : under == Game::HOUSE));
                anyScared |= c.scared;
            }
            if (!anyScared) scaredSince = t;
            CHECK(t - scaredSince <= 6100 || g.scareLeft() > 0);
            CHECK(g.scareLeft() || !anyScared);
            if (e == Event::Won) { won = true; CHECK(!g.left); }
            if (e == Event::Caught) ++caught;
            if (e == Event::Lost) { --lives; ++livesLost; g.startLife(t); }
        }
        cleared += won;
        if (won && t > longest) longest = t;
    }
    CHECK(cleared >= 5 && livesLost > 0 && caught > 0);
    // Pacing up and down the start row loses: the chasers do find you.
    g.startLevel(1, 0, 5);
    t = 0;
    while (t < 90000 && g.tick(t += 16) != Event::Lost) g.turn((t / 1500) % 2 ? 1 : -1, 0);
    CHECK(t < 90000);
    std::printf("Pellet Chase %d wide: %d pellets; bot cleared %d of %d games, %d lives lost, %d chasers caught, longest %u s; pacing caught after %u s\n",
                W, open - 1, cleared, games, livesLost, caught, unsigned(longest / 1000), unsigned(t / 1000));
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

// Pellet Chase 2x2: the maze has no dead ends outside the house and every
// cell can be reached; a careful bot clears the board.
template <int W> static void testPellets2x2() {
    typedef Pellet2x2Logic<W, 16> Game;
    typedef typename Game::Event Event;
    static const int8_t D[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
    const int C = Game::C, R = Game::R;
    Game g;
    g.startLevel(1, 0, 7);
    int cells = 0;
    for (int cz = R - 1; cz >= 0; --cz) {
        for (int cu = 0; cu < C; ++cu) {
            // Mirrored: the same sides, left and right swapped.
            const uint8_t a = g.sides(cu, cz), b = g.sides(C - 1 - cu, cz);
            const uint8_t flip = uint8_t((b & ~(Game::LEFT | Game::RIGHT)) | (b & Game::LEFT ? Game::RIGHT : 0) | (b & Game::RIGHT ? Game::LEFT : 0));
            CHECK(a == flip);
            std::putchar(Game::house(cu, cz) ? '=' : g.big(cu, cz) ? 'O' : '.');
            if (Game::house(cu, cz)) continue;
            ++cells;
            int ways = 0;
            for (const int8_t *d : D) ways += g.free(cu, cz, d[0], d[1]);
            CHECK(ways >= 2);
        }
        std::putchar('\n');
    }
    CHECK(g.left == cells - 1);
    int reached = 0;
    bool seen[16 * 16] = {};
    std::queue<int> q;
    q.push(g.z * C + g.u); seen[g.z * C + g.u] = true;
    while (!q.empty()) {
        const int at = q.front(); q.pop(); ++reached;
        for (const int8_t *d : D) if (g.free(at % C, at / C, d[0], d[1])) {
            const int n = (at / C + d[1]) * C + (at % C + d[0] + C) % C;
            if (!seen[n]) { seen[n] = true; q.push(n); }
        }
    }
    CHECK(reached == cells);

    int cleared = 0, livesLost = 0, caught = 0;
    const int games = 40;
    for (int seed = 1; seed <= games; ++seed) {
        g.startLevel(1, 0, seed * 7919);
        uint32_t t = 0;
        int lives = 3;
        bool won = false;
        while (lives && !won && t < 600000) {
            // Toward the nearest pellet, never into a cell a chaser is next to.
            int first[16 * 16], go = -1;
            for (int &f : first) f = -1;
            std::queue<int> path;
            const int from = g.z * C + g.u;
            first[from] = 4; path.push(from);
            auto risky = [&](int cu, int cz) {
                for (const typename Game::Chaser &c : g.chasers) {
                    if (c.state != Game::OUT || (c.scared && g.scareLeft() > 1200)) continue;
                    if (abs(c.u - cu) + abs(c.z - cz) <= 1) return true;
                }
                return false;
            };
            while (!path.empty() && go < 0) {
                const int at = path.front(); path.pop();
                for (int k = 0; k < 4; ++k) {
                    if (!g.free(at % C, at / C, D[k][0], D[k][1])) continue;
                    const int n = (at / C + D[k][1]) * C + (at % C + D[k][0] + C) % C;
                    if (first[n] >= 0 || risky(n % C, n / C)) continue;
                    first[n] = at == from ? k : first[at];
                    if (g.pellet(n % C, n / C)) { go = first[n]; break; }
                    path.push(n);
                }
            }
            if (go < 0) {  // nothing safe: step to the free cell farthest from them
                int best = -1, far = -1;
                for (int k = 0; k < 4; ++k) {
                    if (!g.free(g.u, g.z, D[k][0], D[k][1])) continue;
                    const int nu = (g.u + D[k][0] + C) % C, nz = g.z + D[k][1];
                    int near = 99;
                    for (const typename Game::Chaser &c : g.chasers)
                        if (c.state == Game::OUT && !c.scared) near = std::min(near, abs(c.u - nu) + abs(c.z - nz));
                    if (near > far) { far = near; best = k; }
                }
                go = best;
            }
            if (go >= 0) g.turn(D[go][0], D[go][1]);
            t += 16;
            const Event e = g.tick(t);
            if (e == Event::Caught) ++caught;
            if (e == Event::Lost) { --lives; ++livesLost; g.startLife(t); }
            if (e == Event::Won) won = true;
        }
        cleared += won;
    }
    std::printf("Pellet Chase 2x2 %d wide: %d cells; bot cleared %d of %d games, %d lives lost, %d chasers caught\n",
                W, cells, cleared, games, livesLost, caught);
    CHECK(cleared >= games * 3 / 4);
}

int main() {
    testCrossing<16>();
    testCrossing<10>();
    testPellets<16>();
    testPellets<10>();
    testPellets2x2<16>();
    testPellets2x2<10>();
    testTurns();
    return failures ? EXIT_FAILURE : 0;
}
