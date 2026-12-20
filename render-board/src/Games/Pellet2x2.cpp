#include "Pellet2x2.h"
#include "Pellet2x2Logic.h"
#include "Face2D.h"

namespace {
    typedef Pellet2x2Logic<Face2D::W, Face2D::H> Logic;
    constexpr int LIVES = 3;

    // Pellet Chase 2D's colors (owner, 2026-12-20).
    const CRGB PLAYER(255, 255, 0);
    const CRGB CHASERS[Logic::CHASERS] = {CRGB(255, 0, 0), CRGB(255, 70, 150), CRGB(0, 255, 210), CRGB(255, 80, 0)};
    const CRGB MAZE(0, 0, 255), HOUSE(30, 8, 18), DOOR(255, 70, 150), PELLET(110, 110, 110), EYES(110, 110, 130);
    const CRGB SCARED(0, 0, 70);

    void square(int u, int z, const CRGB &c) {
        for (int k = 0; k < 4; ++k) Face2D::dot(u + k % 2, z + k / 2, c);
    }
    // Where to draw someone moving from one cell to the next: a light at a
    // time, so the move takes as long as the step.
    int slide(int from, int to, uint32_t since, uint32_t ms) {
        if (from - to > 1 || to - from > 1) return 1 + 3 * to;  // through the tunnel
        const float f = since >= ms ? 1.0f : float(since) / ms;
        return 1 + int(3.0f * (from + (to - from) * f) + 0.5f);
    }

    void draw(const Logic &game, bool player, const CRGB &maze = MAZE) {
        const uint32_t now = millis();
        for (int z = 0; z < Face2D::H; ++z) {
            for (int u = 0; u < Face2D::W; ++u) {
                const int cu = u / 3, cz = z / 3;
                const bool across = u % 3 == 0, up = z % 3 == 0;
                if (!across && !up) {
                    if (Logic::house(cu, cz)) Face2D::dot(u, z, HOUSE);
                } else if (across && !up) {
                    const bool edge = u == 0 || u == Face2D::W - 1;
                    const bool gap = edge ? cz == Logic::TUNNEL : (game.sides(cu - 1, cz) & Logic::RIGHT);
                    if (!gap) Face2D::dot(u, z, maze);
                } else if (up && !across) {
                    const bool edge = z == 0 || z == Face2D::H - 1;
                    const bool gap = !edge && (game.sides(cu, cz - 1) & Logic::UP);
                    if (!gap) Face2D::dot(u, z, maze);
                    else if (Logic::house(cu, cz - 1)) Face2D::dot(u, z, DOOR);
                } else {
                    Face2D::dot(u, z, maze);  // the posts between cells
                }
            }
        }
        for (int cz = 0; cz < Logic::R; ++cz) {
            for (int cu = 0; cu < Logic::C; ++cu) {
                if (!game.pellet(cu, cz)) continue;
                if (game.big(cu, cz)) {
                    CRGB c;
                    hsv2rgb_rainbow(CHSV(uint8_t(now / 5 + cu * 30 + cz * 30), 255, 255), c);
                    const uint8_t peak = max(c.r, max(c.g, c.b));  // full value
                    c.r = c.r * 255 / peak; c.g = c.g * 255 / peak; c.b = c.b * 255 / peak;
                    square(1 + 3 * cu, 1 + 3 * cz, c);
                } else {
                    Face2D::dot(1 + 3 * cu, 1 + 3 * cz, PELLET);
                }
            }
        }
        for (int i = 0; i < Logic::CHASERS; ++i) {
            const Logic::Chaser &c = game.chasers[i];
            CRGB color = CHASERS[i];
            if (c.state == Logic::EYES) {
                color = EYES;
            } else if (c.scared) {
                // Dark blue and white, faster near the end (as Pellet Chase 2D).
                const uint32_t left = game.scareLeft();
                const uint32_t half = left < Logic::FLASH_MS ? 100 : 300;
                color = (left / half) % 2 ? CRGB(255, 255, 255) : SCARED;
            }
            const uint32_t ms = game.stepMs(c, i), since = now - c.movedMs;
            square(slide(c.pu, c.u, since, ms), slide(c.pz, c.z, since, ms), color);
        }
        if (player) {
            const uint32_t since = now - game.movedMs;
            square(slide(game.pu, game.u, since, Logic::PLAYER_MS), slide(game.pz, game.z, since, Logic::PLAYER_MS), PLAYER);
        }
    }

    void showLives(const Logic &game, int lives) {
        for (int i = 0; i < lives * 2; ++i) {
            clearAll();
            draw(game, i % 2);
            showCube();
            delay(170);
        }
    }
    void showRing(int cu, int cz, const CRGB &color) {
        const int mu = 2 + 3 * cu, mz = 2 + 3 * cz;
        for (int r = 0; r <= Face2D::W / 2 + 3; ++r) {
            clearAll();
            for (int u = 0; u < Face2D::W; ++u) for (int z = 0; z < Face2D::H; ++z) {
                const int a = abs(u - mu), b = abs(z - mz), d = a > b ? a : b;
                if (d <= r && d > r - 3) Face2D::dot(u, z, color);
            }
            showCube();
            delay(45);
        }
    }
}

void Pellet2x2::run() {
    Serial.println("Starting Pellet Chase 2x2...");
    Logic game;
    int level = 1, lives = LIVES;
    game.startLevel(level, millis(), random(1, 0x7fffffff));
    showLives(game, lives);
    game.startLife(millis());
    while (true) {
        const GamepadState pad = Face2D::pad();
        if (pad.connected && pad.miscButtons) return;
        const Face2D::Dir dir = Face2D::steer(pad);
        game.turn(dir.du, dir.dz);
        const Logic::Event event = game.tick(millis());

        clearAll();
        draw(game, true);
        showCube();

        if (event == Logic::Event::Won) {
            for (int i = 0; i < 8; ++i) {
                clearAll();
                draw(game, true, i % 2 ? MAZE : CRGB(160, 160, 160));
                showCube();
                delay(180);
            }
            game.startLevel(++level, millis(), random(1, 0x7fffffff));
        } else if (event == Logic::Event::Lost) {
            showRing(game.u, game.z, CRGB::Red);
            if (--lives <= 0) {
                level = 1;
                lives = LIVES;
                game.startLevel(level, millis(), random(1, 0x7fffffff));
            } else {
                game.startLife(millis());
            }
            showLives(game, lives);
        }
        delay(5);
    }
}

void Pellet2x2::renderIcon(TextureState &) {
    Logic game;
    game.startLevel(1, 0, 1);
    draw(game, true);
}
