#include "PelletChase2d.h"
#include "PelletLogic.h"
#include "Face2D.h"
#include "AppMemory.h"

namespace {
    typedef PelletLogic<Face2D::W, Face2D::H> Logic;
    constexpr int LIVES = 3;
    static_assert(Face2D::W * Face2D::H <= int(SHARED_APP_MEMORY_BYTES), "pellets fit the arena");

    const CRGB CHASERS[Logic::CHASERS] = {CRGB(0, 255, 60), CRGB(170, 0, 255), CRGB(0, 90, 255)};
    const CRGB PELLET(34, 22, 0);

    void draw(const Logic &game, uint32_t now, bool player) {
        for (int z = 0; z < Face2D::H; ++z) {
            for (int u = 0; u < Face2D::W; ++u) {
                const uint8_t cell = game.at(u, z);
                if (cell == 1) Face2D::dot(u, z, PELLET);
                else if (cell == 2) Face2D::dot(u, z, CHSV(32, 255, beatsin8(60, 90, 255)));
            }
        }
        for (int i = 0; i < Logic::CHASERS; ++i) {
            const Logic::Chaser &c = game.chasers[i];
            if (c.resting) continue;
            CRGB color = CHASERS[i];
            if (game.timid(c, now)) {
                // Dim while timid; flickers back in the last 1.5 s.
                const uint32_t left = game.timidLeft(now);
                if (left > 1500 || (left / 150) % 2) color.nscale8(70);
            }
            Face2D::dot(c.u, c.z, color);
        }
        if (player) Face2D::dot(game.u, game.z, CRGB::White);
    }

    // The player blinks once for each life left, then it is your move.
    void showLives(const Logic &game, int lives) {
        for (int i = 0; i < lives * 2; ++i) {
            clearAll();
            draw(game, millis(), i % 2);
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

void PelletChase2d::run() {
    Serial.println("Starting Pellet Chase 2D...");
    Logic game(SharedAppMemory);
    int level = 1, lives = LIVES;
    game.startLevel(level, millis(), random(1, 0x7fffffff));
    showLives(game, lives);
    game.startLife(millis());

    while (true) {
        const GamepadState pad = Face2D::pad();
        if (pad.connected && pad.miscButtons) return;
        const Face2D::Dir dir = Face2D::steer(pad);
        game.turn(dir.du, dir.dz);
        const uint32_t now = millis();
        const Logic::Event event = game.tick(now);

        clearAll();
        draw(game, now, true);
        showCube();

        if (event == Logic::Event::Won) {
            showRing(game.u, game.z, CRGB(0, 255, 120));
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

void PelletChase2d::renderIcon(TextureState &) {
    for (int z = 0; z < Face2D::H; ++z) {
        for (int u = Face2D::W / 2; u < Face2D::W; ++u) Face2D::dot(u, z, PELLET);
    }
    Face2D::dot(Face2D::W / 2 - 1, Face2D::H / 2, CRGB::White);
    for (int i = 0; i < Logic::CHASERS; ++i) Face2D::dot(1 + i, Face2D::H / 2 - 2 + 2 * i, CHASERS[i]);
}
