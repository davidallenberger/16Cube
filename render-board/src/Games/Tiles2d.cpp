#include "Tiles2d.h"
#include "GameSound.h"
#include "Face2D.h"
#include "Icons.h"
#include "TileLogic.h"
#include "WebRemote.h"

using namespace TileLogic;

namespace {
    constexpr int CW = Face2D::W / SIDE, CH = Face2D::H / SIDE;  // lights in a tile
    constexpr int MIX = 120;               // random moves before a puzzle starts
    constexpr uint32_t GLIDE_MS = 140;     // one move
    const int8_t DU[4] = {0, 1, 0, -1}, DV[4] = {-1, 0, 1, 0};  // Dir, v downward
    uint8_t look = 0;  // 15 puzzle: 0 numbers (dots on the cube), else 1 + picture; kept between games

    enum State : uint8_t { BUSY, PLAYING, DONE };

    // u rightward and v downward from the top left light.
    void light(int u, int v, const CRGB &c) { Face2D::dot(u, Face2D::H - 1 - v, c); }

    using Face2D::fullHue;

    // A colored frame around 1 to 4 white dots, its top left light at u, v.
    void dotTile(int u, int v, const CRGB &frame, int dots) {
        for (int j = 0; j < CH; ++j)
            for (int i = 0; i < CW; ++i) {
                const bool middle = i > 0 && i < CW - 1 && j > 0 && j < CH - 1;
                if (!middle)
                    light(u + i, v + j, frame);
                else if (dotLit(dots, i > CW / 2 - 1, j > CH / 2 - 1))
                    light(u + i, v + j, CRGB::White);
            }
    }

    // ---- The board, for the page ----
    // kind (f or m), picture's icon (0 = none), 16 cells from 'a', the count
    // (moves or score), and the state.
    void publish(char kind, int icon, const uint8_t *cell, uint32_t count, State state) {
#if CUBINA_WEB_REMOTE
        char text[WebRemote::kMaxBoard + 1], cells[CELLS + 1];
        for (int i = 0; i < CELLS; ++i) cells[i] = char('a' + cell[i]);
        cells[CELLS] = 0;
        snprintf(text, sizeof(text), "%c:%d:%s:%lu:%u", kind, icon, cells, (unsigned long)count, unsigned(state));
        WebRemote::publishBoard(text);
#else
        (void)kind;
        (void)icon;
        (void)cell;
        (void)count;
        (void)state;
#endif
    }
    bool takeMove(uint8_t &move) {
#if CUBINA_WEB_REMOTE
        return WebRemote::takeMove(move);
#else
        (void)move;
        return false;
#endif
    }
    void dropMoves() { uint8_t m; while (takeMove(m)) {} }
    // Leaving the game, also by AppExit, takes its board off the page.
    struct OnPage {
        OnPage() { dropMoves(); }
        ~OnPage() {
#if CUBINA_WEB_REMOTE
            WebRemote::publishBoard("");
#endif
        }
    };

    // The next swipe from a pad: one for each press.
    bool pressed(const GamepadState &pad, Face2D::Dir &last, Dir &dir) {
        const Face2D::Dir d = Face2D::steer(pad);
        const bool fresh = d && !(d == last);
        last = d;
        if (d.dz) dir = d.dz > 0 ? UP : DOWN;
        else dir = d.du > 0 ? RIGHT : LEFT;
        return fresh;
    }

    // ---- 15 puzzle ----
    void fifteenTile(int tile, int u, int v) {
        const int home = tile - 1, col = home % SIDE, row = home / SIDE;
        if (!look) {
            dotTile(u, v, CRGB(ROW_COLORS[row]), col + 1);
            return;
        }
        const uint8_t *art = icons[PICTURES[look - 1].icon];
        for (int j = 0; j < CH; ++j) for (int i = 0; i < CW; ++i) {
            const int x = (col * CW + i) * 16 / Face2D::W, y = (row * CH + j) * 16 / Face2D::H;
            const uint8_t code = pgm_read_byte(&art[y * 16 + x]);
            CRGB c = iconColorOf(code);
            // A dim rainbow behind the picture, so every tile is different
            // and only the gap is dark.
            if (!code) {
                c = fullHue(uint8_t((x + y) * 8));
                c.nscale8(75);
            }
            light(u + i, v + j, c);
        }
    }
    void drawFifteen(const uint8_t *cell, bool whole = false) {
        for (int c = 0; c < CELLS; ++c)
            if (cell[c] || whole) fifteenTile(cell[c] ? cell[c] : CELLS, c % SIDE * CW, c / SIDE * CH);
    }
    int fifteenIcon() { return look ? PICTURES[look - 1].icon : 0; }

    // A bright band crosses the board from corner to corner, three times.
    template <typename Draw> void celebrate(Draw draw) {
        constexpr int SPAN = Face2D::W + Face2D::H + 4;
        for (int k = 0; k < 3 * SPAN; ++k) {
            clearAll();
            draw();
            for (int u = 0; u < Face2D::W; ++u) {
                const int v = k % SPAN - u;
                for (int t = 0; t < 3; ++t)
                    if (v - t >= 0 && v - t < Face2D::H) light(u, v - t, CRGB::White);
            }
            showCube();
            delay(12);
        }
    }

    // Shows the finished board for a moment, then mixes it in plain sight.
    void mixUp(Fifteen &game) {
        Serial.printf("[15 Puzzle] %s\n", look ? PICTURES[look - 1].name : "Numbers, rows red, yellow, green, blue");
        game.reset();
        publish('f', fifteenIcon(), game.cell, 0, BUSY);
        for (const uint32_t from = millis(); millis() - from < 1200;) {
            clearAll();
            drawFifteen(game.cell, true);
            showCube();
            delay(10);
        }
        GameSound::play(GameSound::FifteenShuffle);
        for (int k = 0; k < MIX || game.solved(); ++k) {
            game.mix(uint32_t(random(0x7FFFFFFF)));
            clearAll();
            drawFifteen(game.cell);
            showCube();
            delay(5);
        }
        dropMoves();
        publish('f', fifteenIcon(), game.cell, 0, PLAYING);
    }

    // ---- 2048 ----
    void mergeTile(int value, int u, int v) {
        const CRGB cycling = fullHue(uint8_t(millis() / 8));
        for (int j = 0; j < CH; ++j)
            for (int i = 0; i < CW; ++i) {
                // Dark corners keep equal neighbors apart; patterns need the room.
                const bool endU = i == 0 || i == CW - 1, endV = j == 0 || j == CH - 1;
                if (endU && endV && value <= PLAIN) continue;
                CRGB c = cycling;
                if (value <= PLAIN)
                    c = CRGB(VALUE_COLORS[value - 1]);
                else if (value == CHECKS)
                    c = (i < CW / 2) == (j < CH / 2) ? CRGB(255, 0, 0) : CRGB(0, 0, 255);
                else if (value == ACROSS)
                    c = CRGB(RAINBOW[i * SIDE / CW]);
                else if (value == UPRIGHT)
                    c = CRGB(RAINBOW[j * SIDE / CH]);
                else if (value > CYCLE && !endU && !endV)
                    c = CRGB::White;
                light(u + i, v + j, c);
            }
    }
    void drawMerge(const uint8_t *cell, int skip = -1) {
        for (int c = 0; c < CELLS; ++c)
            if (cell[c] && c != skip) mergeTile(cell[c], c % SIDE * CW, c / SIDE * CH);
    }
    // The biggest pair that became one, or just tiles moving.
    GameSound::Id mergeSound(const uint8_t *before, const uint8_t *after) {
        const int v = biggestMerge(before, after);
        if (v < 2) return GameSound::MergeMove;
        return GameSound::Id(GameSound::Merge4 + (v > 13 ? 11 : v - 2));
    }
    // Lights to travel so far, of a whole distance.
    int part(int distance, uint32_t elapsed) { return distance * int(elapsed) / int(GLIDE_MS); }
}

void Fifteen2d::run() {
    Serial.println("Starting 15 Puzzle...");
    const OnPage page;
    Fifteen game;
    mixUp(game);
    bool done = false;
    Face2D::Dir last = {0, 0};
    while (true) {
        const GamepadState pad = Face2D::pad();
        if (pad.connected && pad.miscButtons) return;
        if (done && pad.connected && pad.a) {
            mixUp(game);
            done = false;
        }

        Dir dir = UP;
        int tile = -1;
        uint8_t move = 0;
        if (pressed(pad, last, dir)) {
            tile = game.mover(dir);
        } else if (takeMove(move)) {
            if (move < CELLS) tile = move;
            else if (move >= SWIPE && move < SWIPE + 4) tile = game.mover(Dir(move - SWIPE));
            else if (move >= LOOK && move <= LOOK + PICTURE_COUNT) {
                look = uint8_t(move - LOOK);
                mixUp(game);
                done = false;
                continue;
            }
        }
        uint8_t before[CELLS];
        memcpy(before, game.cell, sizeof(before));
        const int gap = game.gap;
        const bool slid = !done && game.slide(tile, dir);
        if (!done && !slid && tile >= 0 && tile != gap) GameSound::play(GameSound::FifteenStuck);
        if (slid) {
            GameSound::play(GameSound::oneOf(GameSound::FifteenSlide1, 5, uint32_t(random(0x7FFFFFFF))));
            done = game.solved();
            publish('f', fifteenIcon(), game.cell, game.moves, done ? DONE : PLAYING);
            const uint32_t from = millis();
            for (uint32_t t = 0; t < GLIDE_MS; t = millis() - from) {
                clearAll();
                for (int c = 0; c < CELLS; ++c) {
                    if (!before[c]) continue;
                    // Those that moved: from the tapped one up to the gap.
                    const bool moving = (DU[dir] ? c / SIDE == gap / SIDE : c % SIDE == gap % SIDE) &&
                                        before[c] != game.cell[c];
                    const int far = moving ? 1 : 0;
                    fifteenTile(before[c], c % SIDE * CW + far * DU[dir] * part(CW, t),
                                c / SIDE * CH + far * DV[dir] * part(CH, t));
                }
                showCube();
                delay(5);
            }
            if (done) {
                Serial.printf("[15 Puzzle] solved in %u moves\n", unsigned(game.moves));
                GameSound::play(GameSound::FifteenSolved);
                celebrate([&] { drawFifteen(game.cell, true); });
                dropMoves();
            }
        }
        clearAll();
        drawFifteen(game.cell, done);
        showCube();
        delay(10);
    }
}

void Fifteen2d::renderIcon(TextureState &) {
    for (int c = 0; c < CELLS - 1; ++c) dotTile(c % SIDE * CW, c / SIDE * CH, CRGB(ROW_COLORS[c / SIDE]), c % SIDE + 1);
}

void Merge2d::run() {
    Serial.println("Starting 2048...");
    Serial.println("[2048] colors red, orange, yellow, green, blue, indigo, violet, white, red and blue checks, rainbow across, rainbow up, cycling");
    const OnPage page;
    Merge game;
    const auto fresh = [&] {
        game.reset();
        game.spawn(uint32_t(random(0x7FFFFFFF)));
        game.spawn(uint32_t(random(0x7FFFFFFF)));
        publish('m', 0, game.cell, 0, PLAYING);
    };
    fresh();
    bool over = false, won = false;
    Face2D::Dir last = {0, 0};
    while (true) {
        const GamepadState pad = Face2D::pad();
        if (pad.connected && pad.miscButtons) return;
        if (over && pad.connected && pad.a) {
            fresh();
            over = won = false;
        }

        Dir dir = UP;
        uint8_t move = 0;
        bool go = pressed(pad, last, dir);
        if (!go && takeMove(move) && move >= SWIPE && move < SWIPE + 4) {
            dir = Dir(move - SWIPE);
            go = true;
        }
        uint8_t before[CELLS], to[CELLS];
        memcpy(before, game.cell, sizeof(before));
        if (go && !over && game.slide(dir, to)) {
            uint8_t slid[CELLS];
            memcpy(slid, game.cell, sizeof(slid));
            GameSound::play(mergeSound(before, slid));
            const int added = game.spawn(uint32_t(random(0x7FFFFFFF)));
            over = game.over();
            publish('m', 0, game.cell, game.score, over ? DONE : PLAYING);
            const uint32_t from = millis();
            for (uint32_t t = 0; t < GLIDE_MS; t = millis() - from) {
                clearAll();
                for (int c = 0; c < CELLS; ++c) {
                    if (!before[c]) continue;
                    const int du = to[c] % SIDE - c % SIDE, dv = to[c] / SIDE - c / SIDE;
                    mergeTile(before[c], c % SIDE * CW + part(du * CW, t), c / SIDE * CH + part(dv * CH, t));
                }
                showCube();
                delay(5);
            }
            // The new tile appears as its middle first.
            for (const uint32_t pop = millis(); millis() - pop < 70;) {
                clearAll();
                drawMerge(slid);
                const int u = added % SIDE * CW, v = added / SIDE * CH;
                for (int j = CH / 2 - 1; j <= CH / 2; ++j)
                    for (int i = CW / 2 - 1; i <= CW / 2; ++i) light(u + i, v + j, CRGB::White);
                showCube();
                delay(5);
            }
            if (!won && game.best() >= 11) {
                won = true;
                Serial.printf("[2048] reached 2048, score %lu\n", (unsigned long)game.score);
                celebrate([&] { drawMerge(game.cell); });
            }
            if (over) {
                Serial.printf("[2048] no moves left, score %lu\n", (unsigned long)game.score);
                GameSound::play(GameSound::MergeOver);
                // The board drains from the top, then comes back to be seen.
                for (int gone = 0; gone <= Face2D::H; ++gone) {
                    clearAll();
                    drawMerge(game.cell);
                    for (int v = 0; v < gone; ++v)
                        for (int u = 0; u < Face2D::W; ++u) light(u, v, CRGB(60, 0, 0));
                    showCube();
                    delay(40);
                }
                dropMoves();
            }
        }
        clearAll();
        drawMerge(game.cell);
        showCube();
        delay(10);
    }
}

void Merge2d::renderIcon(TextureState &) {
    static const uint8_t SAMPLE[CELLS] = {1, 2, 3, 4, 8, 7, 6, 5, 9, 10, 11, 12, 0, 0, 0, 0};
    drawMerge(SAMPLE);
}
