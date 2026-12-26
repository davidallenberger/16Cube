#include "PelletChase2d.h"
#include "GameSound.h"
#include "PelletLogic.h"
#include "Face2D.h"
#include "AppMemory.h"

namespace {
    typedef PelletLogic<Face2D::W, Face2D::H> Logic;
    constexpr int LIVES = 3;
    static_assert(Logic::BYTES <= int(SHARED_APP_MEMORY_BYTES), "maze fits the arena");

    // Colors from the arcade picture the owner chose (2026-12-20).
    // Owner, 2026-12-20: player and walls as bright as they go, white dots.
    const CRGB PLAYER(255, 255, 0);
    const CRGB CHASERS[Logic::CHASERS] = {CRGB(255, 0, 0), CRGB(255, 70, 150), CRGB(0, 255, 210), CRGB(255, 80, 0)};
    const CRGB MAZE(0, 0, 255), HOUSE(30, 8, 18), PELLET(110, 110, 110), EYES(110, 110, 130);
    // Dark blue, as in the arcade, so they stand apart from the bright walls.
    const CRGB SCARED(0, 0, 70);

    // A wall light with no open space around it: the inside of a block. It
    // stays dark, so the maze, dots and chasers stand apart (owner, 2026-12-20).
    bool inside(const Logic &game, int u, int z) {
        for (int dz = -1; dz <= 1; ++dz) for (int du = -1; du <= 1; ++du) {
            const int nu = u + du, nz = z + dz;
            if (nu < 0 || nu >= Face2D::W || nz < 0 || nz >= Face2D::H) continue;
            if (game.at(nu, nz) != Logic::WALL) return false;
        }
        return true;
    }

    void draw(const Logic &game, bool player, const CRGB &maze = MAZE) {
        for (int z = 0; z < Face2D::H; ++z) {
            for (int u = 0; u < Face2D::W; ++u) {
                switch (game.at(u, z)) {
                    case Logic::WALL: if (!inside(game, u, z)) Face2D::dot(u, z, maze); break;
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
            const Logic::Chaser &c = game.chasers[i];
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
    void showLives(const Logic &game, int lives) {
        for (int i = 0; i < lives * 2; ++i) {
            clearAll();
            draw(game, i % 2);
            showCube();
            delay(170);
        }
    }
    // The siren climbs as the dots run out; the chasers' states come first.
    GameSound::Id background(const Logic &game) {
        if (game.waiting()) return GameSound::None;
        for (const Logic::Chaser &c : game.chasers) if (c.state == Logic::EYES) return GameSound::PacEyes;
        if (game.scareLeft()) return GameSound::PacPower;
        const int step = game.total ? (game.total - game.left) * 5 / game.total : 0;
        return GameSound::Id(GameSound::PacSiren1 + (step > 4 ? 4 : step));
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

void PelletChase2d::run() {
    Serial.println("Starting Pacman...");
    Logic game(SharedAppMemory);
    int level = 1, lives = LIVES;
    game.startLevel(level, millis(), random(1, 0x7fffffff));
    GameSound::play(GameSound::PacOpening);
    showLives(game, lives);
    game.startLife(millis());

    while (true) {
        const GamepadState pad = Face2D::pad();
        if (pad.connected && pad.miscButtons) return;
        const Face2D::Dir dir = Face2D::steer(pad);
        game.turn(dir.du, dir.dz);
        const uint32_t now = millis();
        const int dots = game.left;
        const Logic::Event event = game.tick(now);
        if (game.left < dots) GameSound::play(GameSound::PacWaka);
        if (event == Logic::Event::Caught) GameSound::play(GameSound::PacEatGhost);
        const bool over = event == Logic::Event::Won || event == Logic::Event::Lost;
        GameSound::background(over ? GameSound::None : background(game));
        if (event == Logic::Event::Lost) GameSound::play(GameSound::PacDeath);

        clearAll();
        draw(game, true);
        showCube();

        if (event == Logic::Event::Won) {
            for (int i = 0; i < 8; ++i) {  // the maze flashes
                clearAll();
                draw(game, true, i % 2 ? MAZE : CRGB(160, 160, 160));
                showCube();
                delay(180);
            }
            game.startLevel(++level, millis(), random(1, 0x7fffffff));
            Serial.printf("[Pacman] level %d, board %d\n", level, game.boardNumber() + 1);
        } else if (event == Logic::Event::Lost) {
            showRing(game.u, game.z, CRGB::Red);
            if (--lives <= 0) {
                level = 1;
                lives = LIVES;
                game.startLevel(level, millis(), random(1, 0x7fffffff));
                GameSound::play(GameSound::PacOpening);
            } else {
                game.startLife(millis());
            }
            showLives(game, lives);
        }
        delay(5);
    }
}

void PelletChase2d::renderIcon(TextureState &) {
    Logic game(SharedAppMemory);  // no app is running while the menu shows
    game.startLevel(1, 0, 1);
    draw(game, true);
}
