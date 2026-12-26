// Rules of Crossing 2D, Pellet Chase 2D and the tablet's Rubik's turns,
// played by simple bots on both canvas widths. No drawing or hardware.
#include <algorithm>
#include <cstdlib>
#include "../render-board/src/Games/CrossingLogic.h"
#include "../render-board/src/Games/PelletLogic.h"
#include "../render-board/src/Games/RubiksTurn.h"
#include "../render-board/src/Games/TileLogic.h"
#include <fstream>
#include <sstream>
#include <string>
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
                    else if (f == Event::None) while (alive < 25 && !c.touched() && c.tick(t + 16 * ++alive) == Event::None) {}
                    // Equal choices: go up, else toward the nearest empty home.
                    int off = W;
                    for (int i = 0; i < Game::HOME_COUNT; ++i)
                        if (!c.filled[i]) off = std::min(off, std::abs(c.u - Game::homeAt(i)));
                    const int score = alive * 40 + (k == 0 && g.row < Game::RIVER_LAST ? 30 : 0) - off;
                    if (score > bestScore) { bestScore = score; best = k; }
                }
                if (best != 1) e = g.hop(H[best][0], H[best][1], t);
            }
            // Wholly on a log: always true.
            if (e == Event::None && Game::kind(g.row) == Game::RIVER) CHECK(g.covered(g.u, g.row) && g.covered(g.u + 1, g.row));
            if (e == Event::Lost) { ++lost; g.home(); }
            if (e == Event::Home) g.home();
            if (e == Event::Won) { won = true; ++wins; }
        }
        if (!won) std::printf("  level %d not won, stopped on row %d at %d\n", level, g.row, g.u);
    }
    CHECK(wins == 12);
    // A car on the frog: forgiven before the grace is up, not after it.
    int brushes = 0;
    for (uint32_t start = 0; start < 20000; start += 160) {
        Game g;
        g.start(1, 0);
        g.tick(start);
        CHECK(g.hop(0, 1, start) == Event::None);
        if (!g.touched()) continue;
        ++brushes;
        Game off = g;
        CHECK(off.tick(start + Game::GRACE_MS - 1) == Event::None);
        CHECK(off.hop(0, -1, start + Game::GRACE_MS - 1) == Event::None && off.tick(start + 5000) == Event::None);
        // Stay: lost, unless the car has just moved off.
        const Event e = g.tick(start + Game::GRACE_MS);
        CHECK(e == Event::Lost || !g.touched());
    }
    CHECK(brushes > 0);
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
// One maze at a time; level n plays maze n.
template <int W> static void testPellets(int level) {
    typedef PelletLogic<W, 16> Game;
    typedef typename Game::Event Event;
    static uint8_t memory[Game::BYTES];
    static const int8_t D[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
    Game g(memory);
    g.startLevel(level, 0, 7);
    CHECK(g.boardNumber() == level - 1);
    int reached = 0, open = 0, big = 0;
    for (int z = 15; z >= 0; --z) {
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
            // Corridors that leave at one side come back at the other.
            if (u == 0 && z != 0 && z != 15) CHECK(!g.tunnel(z) || g.free(0, z, -1, 0));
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
    g.startLevel(level, 0, 7);
    int tu, tz;
    g.target(Game::RED, tu, tz); CHECK(tu == W - 1 && tz == 15);
    g.target(Game::ORANGE, tu, tz); CHECK(tu == 0 && tz == 0);
    g.turn(1, 0);
    g.tick(t);
    while (!g.hunting() && t < 20000) g.tick(t += 16), g.u = W / 2, g.z = 0;
    CHECK(t > 9650 && t < 9950);
    g.u = 6; g.z = 6; g.du = 0; g.dz = 1;
    g.chasers[Game::RED].u = 3; g.chasers[Game::RED].z = 6;
    g.target(Game::RED, tu, tz); CHECK(tu == 6 && tz == 6);
    g.target(Game::PINK, tu, tz); CHECK(tu == 6 && tz == 6 + (W >= 16 ? 5 : 3));
    g.target(Game::CYAN, tu, tz); CHECK(tu == 9 && tz == 8);
    g.chasers[Game::ORANGE].u = 6; g.chasers[Game::ORANGE].z = 12;
    g.target(Game::ORANGE, tu, tz); CHECK(tu == 6 && tz == 6);
    g.chasers[Game::ORANGE].z = 11;
    g.target(Game::ORANGE, tu, tz); CHECK(tu == 0 && tz == 0);
    CHECK(Game::scareTime(1) == 7500 && Game::scareTime(4) == 3750 && Game::scareTime(9) == 2500);

    // Across the face on time, whatever the frame length.
    for (uint32_t frame : {5u, 16u, 37u}) {
        g.startLevel(level, 0, 7);
        g.turn(-1, 0);
        uint32_t at = 0, from = 0;
        while (g.u != 0 && at < 20000) { g.tick(at += frame); if (g.waiting() || !from) from = at; }
        const uint32_t due = uint32_t(W / 2) * Game::PLAYER_MS;
        CHECK(at - from + frame >= due && at - from <= due + 2 * frame);
    }

    int cleared = 0, caught = 0, livesLost = 0, games = 40;
    uint32_t longest = 0;
    for (int seed = 1; seed <= games; ++seed) {
        g.startLevel(level, 0, seed * 7919);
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
            CHECK(t - scaredSince <= 7600 || g.scareLeft() > 0);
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
    g.startLevel(level, 0, 5);
    t = 0;
    while (t < 90000 && g.tick(t += 16) != Event::Lost) g.turn((t / 1500) % 2 ? 1 : -1, 0);
    CHECK(t < 90000);
    std::printf("Pacman %d wide, maze %d: %d pellets; bot cleared %d of %d games, %d lives lost, %d chasers caught, longest %u s; pacing caught after %u s\n",
                W, level, open - 1, cleared, games, livesLost, caught, unsigned(longest / 1000), unsigned(t / 1000));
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

static void testFifteen() {
    using namespace TileLogic;
    std::srand(5);
    for (int round = 0; round < 200; ++round) {
        Fifteen g;
        g.reset();
        CHECK(g.solved());
        // Undoing every mixing move solves it, so every board can be solved.
        std::vector<int> gaps;
        for (int k = 0; k < 120; ++k) { gaps.push_back(g.gap); g.mix(uint32_t(std::rand())); }
        CHECK(!g.solved() && g.moves == 0);
        // Not in line with the gap: nothing moves.
        Dir d;
        for (int c = 0; c < CELLS; ++c)
            if (c / SIDE != g.gap / SIDE && c % SIDE != g.gap % SIDE) CHECK(!g.slide(c, d));
        CHECK(!g.slide(g.gap, d) && !g.slide(-1, d) && !g.slide(CELLS, d));
        while (!gaps.empty()) { CHECK(g.slide(gaps.back(), d)); gaps.pop_back(); }
        CHECK(g.solved() && g.moves == 120);
    }
    // A tap three cells away moves three tiles, the way they go.
    Fifteen g;
    g.reset();
    Dir d;
    CHECK(g.slide(12, d) && d == RIGHT && g.gap == 12 && g.cell[13] == 13 && g.cell[15] == 15 && g.moves == 1);
    CHECK(g.slide(0, d) && d == DOWN && g.gap == 0 && g.cell[4] == 1 && g.cell[12] == 9);
    CHECK(g.mover(UP) == 4 && g.mover(LEFT) == 1 && g.mover(DOWN) == -1 && g.mover(RIGHT) == -1);
}

static void testMerge() {
    using namespace TileLogic;
    Merge g;
    uint8_t to[CELLS];
    const auto row = [&](int a, int b, int c, int d) {
        g.reset();
        g.cell[0] = uint8_t(a); g.cell[1] = uint8_t(b); g.cell[2] = uint8_t(c); g.cell[3] = uint8_t(d);
    };
    const auto is = [&](int a, int b, int c, int d) {
        return g.cell[0] == a && g.cell[1] == b && g.cell[2] == c && g.cell[3] == d;
    };
    row(1, 1, 1, 1); CHECK(g.slide(LEFT, to) && is(2, 2, 0, 0) && g.score == 8 && to[1] == 0 && to[2] == 1 && to[3] == 1);
    row(1, 1, 2, 0); CHECK(g.slide(LEFT, to) && is(2, 2, 0, 0));  // no second join in one move
    row(1, 1, 1, 0); CHECK(g.slide(RIGHT, to) && is(0, 0, 1, 2) && to[0] == 2);
    row(3, 0, 0, 3); CHECK(g.slide(LEFT, to) && is(4, 0, 0, 0) && g.score == 16);
    row(1, 2, 3, 4); CHECK(!g.slide(LEFT, to) && !g.slide(UP, to) && g.score == 0);
    CHECK(g.slide(DOWN, to) && g.cell[12] == 1 && g.cell[15] == 4 && to[0] == 12);
    std::srand(9);
    int best = 0;
    for (int round = 0; round < 200; ++round) {
        g.reset();
        g.spawn(uint32_t(std::rand()));
        g.spawn(uint32_t(std::rand()));
        const auto sum = [&] { long n = 0; for (uint8_t v : g.cell) if (v) n += 1L << v; return n; };
        for (int stuck = 0; !g.over() && stuck < 4;) {
            const long before = sum();
            const Merge old = g;
            // Down and left first, the way people play.
            static const Dir ORDER[4] = {DOWN, LEFT, RIGHT, UP};
            if (!g.slide(ORDER[stuck], to)) { ++stuck; continue; }
            CHECK(sum() == before);
            // The sound's guess at the biggest merge, against where tiles went.
            int merged = 0;
            for (int c = 0; c < CELLS; ++c)
                if (old.cell[c] && g.cell[to[c]] > old.cell[c] && g.cell[to[c]] > merged) merged = g.cell[to[c]];
            CHECK(biggestMerge(old.cell, g.cell) == merged);
            for (int c = 0; c < CELLS; ++c)
                if (old.cell[c]) CHECK(g.cell[to[c]] == old.cell[c] || g.cell[to[c]] == old.cell[c] + 1);
            const int added = g.spawn(uint32_t(std::rand()));
            CHECK(added >= 0 && (g.cell[added] == 1 || g.cell[added] == 2));
            stuck = 0;
        }
        CHECK(g.over());
        for (int k = 0; k < 4; ++k) CHECK(!g.slide(Dir(k), to));
        if (g.best() > best) best = g.best();
    }
    std::printf("2048: 200 simple games played to the end, best tile %d\n", 1 << best);

    // The page shows the cube's colors, dots and pictures.
    std::ifstream file("render-board/src/TouchPadPage.h");
    std::stringstream text;
    text << file.rdbuf();
    const std::string page = text.str();
    const auto list = [](const uint32_t *c, int n) {
        std::string s = "[";
        for (int i = 0; i < n; ++i) { char t[12]; std::snprintf(t, sizeof(t), "%s'#%06X'", i ? "," : "", unsigned(c[i])); s += t; }
        return s + "]";
    };
    CHECK(page.find("ROWS=" + list(ROW_COLORS, SIDE)) != std::string::npos);
    CHECK(page.find("VALUES=" + list(VALUE_COLORS, PLAIN)) != std::string::npos);
    CHECK(page.find("RAINBOW=" + list(RAINBOW, SIDE)) != std::string::npos);
    std::string pictures = "PUZZLES=[";
    for (int i = 0; i < PICTURE_COUNT; ++i)
        pictures += std::string(i ? "," : "") + "['" + PICTURES[i].name + "'," + std::to_string(PICTURES[i].icon) + "]";
    CHECK(page.find(pictures + "]") != std::string::npos);
    for (int n = 1; n <= 4; ++n) {
        int lit = 0;
        for (int k = 0; k < 4; ++k) lit += dotLit(n, k & 1, k >> 1);
        CHECK(lit == n);
    }
}

int main() {
    testFifteen();
    testMerge();
    testCrossing<16>();
    testCrossing<10>();
    for (int level = 1; level <= PelletBoards<16>::COUNT; ++level) testPellets<16>(level);
    testPellets<10>(1);
    testTurns();
    return failures ? EXIT_FAILURE : 0;
}
