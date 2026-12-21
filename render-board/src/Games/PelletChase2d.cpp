#include "PelletChase2d.h"
#include "PelletDark.h"
#include "PelletLogic.h"
#include "Face2D.h"
#include "AppMemory.h"

namespace {
    typedef PelletLogic<Face2D::W, Face2D::H> Logic;
    // Pellet Chase Dark (owner, 2026-12-20): blocks four lights thick, drawn
    // as outlines, so there is dark space and the maze, dots and chasers
    // stand apart. The 10-wide face has no room for it: the usual maze.
    typedef PelletLogic<Face2D::W, Face2D::H, (Face2D::W - 1) % 5 == 0 ? 5 : 3> DarkLogic;
    constexpr int LIVES = 3;
    static_assert(Logic::BYTES <= int(SHARED_APP_MEMORY_BYTES), "maze fits the arena");
    static_assert(DarkLogic::BYTES <= int(SHARED_APP_MEMORY_BYTES), "maze fits the arena");

    // Colors from the arcade picture the owner chose (2026-12-20).
    // Owner, 2026-12-20: player and walls as bright as they go, white dots.
    const CRGB PLAYER(255, 255, 0);
    const CRGB CHASERS[Logic::CHASERS] = {CRGB(255, 0, 0), CRGB(255, 70, 150), CRGB(0, 255, 210), CRGB(255, 80, 0)};
    const CRGB MAZE(0, 0, 255), HOUSE(30, 8, 18), PELLET(110, 110, 110), EYES(110, 110, 130);
    // Dark blue, as in the arcade, so they stand apart from the bright walls.
    const CRGB SCARED(0, 0, 70);

    // A wall light with no open space around it: the inside of a block.
    template <class L> bool inside(const L &game, int u, int z) {
        for (int dz = -1; dz <= 1; ++dz) for (int du = -1; du <= 1; ++du) {
            const int nu = u + du, nz = z + dz;
            if (nu < 0 || nu >= Face2D::W || nz < 0 || nz >= Face2D::H) continue;
            if (game.at(nu, nz) != L::WALL) return false;
        }
        return true;
    }

    template <class L> void draw(const L &game, bool player, const CRGB &maze = MAZE, bool hollow = false) {
        typedef L Logic;
        for (int z = 0; z < Face2D::H; ++z) {
            for (int u = 0; u < Face2D::W; ++u) {
                switch (game.at(u, z)) {
                    case Logic::WALL: if (!hollow || !inside(game, u, z)) Face2D::dot(u, z, maze); break;
                    case Logic::PELLET: Face2D::dot(u, z, PELLET); break;
                    case Logic::HOUSE: Face2D::dot(u, z, HOUSE); break;
                    case Logic::BIG: {
                        CRGB c;
                        hsv2rgb_rainbow(CHSV(uint8_t(millis() / 5 + u * 8 + z * 8), 255, 255), c);
                        const uint8_t peak = max(c.r, max(c.g, c.b));  // full value
                        c.r = c.r * 255 / peak; c.g = c.g * 255 / peak; c.b = c.b * 255 / peak;
                        Face2D::dot(u, z, c);
                        break;
                    }
                    default: break;
                }
            }
        }
        for (int i = 0; i < Logic::CHASERS; ++i) {
            const typename Logic::Chaser &c = game.chasers[i];
            CRGB color = CHASERS[i];
            if (c.state == Logic::EYES) {
                color = EYES;
            } else if (c.scared) {
                // Blinks dark blue and white the whole time (owner, 2026-12-20),
                // three times as fast once it is about to wear off.
                const uint32_t left = game.scareLeft();
                const uint32_t half = left < Logic::FLASH_MS ? 100 : 300;
                color = (left / half) % 2 ? CRGB(255, 255, 255) : SCARED;
            }
            Face2D::dot(c.u, c.z, color);
        }
        if (player) Face2D::dot(game.u, game.z, PLAYER);
    }

    // The player blinks once for each life left, then it is your move.
    template <class L> void showLives(const L &game, int lives, bool hollow) {
        for (int i = 0; i < lives * 2; ++i) {
            clearAll();
            draw(game, i % 2, MAZE, hollow);
            showCube();
            delay(170);
        }
    }
    void showRing(int cu, int cz, const CRGB &color) {
        for (int r = 0; r <= Face2D::W / 2 + 3; ++r) {
            clearAll();
            for (int u = 0; u < Face2D::W; ++u) for (int z = 0; z < Face2D::H; ++z) {
                const int a = abs(u - cu), b = abs(z - cz);
                const int d = a > b ? a : b;
                if (d <= r && d > r - 3) Face2D::dot(u, z, color);
            }
            showCube();
            delay(45);
        }
    }
}

namespace {
template <class Logic> void play(bool hollow) {
        Logic game(SharedAppMemory);
        int level = 1, lives = LIVES;
        game.startLevel(level, millis(), random(1, 0x7fffffff));
        showLives(game, lives, hollow);
        game.startLife(millis());

        while (true) {
            const GamepadState pad = Face2D::pad();
            if (pad.connected && pad.miscButtons) return;
            const Face2D::Dir dir = Face2D::steer(pad);
            game.turn(dir.du, dir.dz);
            const uint32_t now = millis();
            const typename Logic::Event event = game.tick(now);

            clearAll();
            draw(game, true, MAZE, hollow);
            showCube();

            if (event == Logic::Event::Won) {
                for (int i = 0; i < 8; ++i) {  // the maze flashes
                    clearAll();
                    draw(game, true, i % 2 ? MAZE : CRGB(160, 160, 160), hollow);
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
                showLives(game, lives, hollow);
            }
            delay(5);
        }
    }
}

void PelletChase2d::run() {
    Serial.println("Starting Pellet Chase 2D...");
    play<Logic>(false);
}

void PelletDark::run() {
    Serial.println("Starting Pellet Chase Dark...");
    play<DarkLogic>(true);
}

void PelletChase2d::renderIcon(TextureState &) {
    Logic game(SharedAppMemory);  // no app is running while the menu shows
    game.startLevel(1, 0, 1);
    draw(game, true);
}

void PelletDark::renderIcon(TextureState &) {
    DarkLogic game(SharedAppMemory);  // no app is running while the menu shows
    game.startLevel(1, 0, 1);
    draw(game, true, MAZE, true);
}
