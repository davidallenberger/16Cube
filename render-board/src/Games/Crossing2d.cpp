#include "Crossing2d.h"
#include "CrossingLogic.h"
#include "Face2D.h"

namespace {
    typedef CrossingLogic<Face2D::W, Face2D::H> Logic;
    constexpr int LIVES = 3;

    const CRGB CARS[6] = {CRGB(255, 0, 60), CRGB(255, 170, 0), CRGB(160, 0, 255),
                          CRGB(0, 255, 120), CRGB(255, 60, 0), CRGB(0, 200, 255)};
    const CRGB LOG(255, 110, 0), WATER(0, 0, 70), GRASS(0, 45, 0);

    void drawField(const Logic &game, int lives) {
        for (int z = 0; z < Face2D::H; ++z) {
            for (int u = 0; u < Face2D::W; ++u) {
                const Logic::Kind kind = Logic::kind(z);
                CRGB c = CRGB::Black;
                if (kind == Logic::ROAD) {
                    if (game.covered(u, z)) c = CARS[(z + game.item(u, z)) % 6];
                } else if (kind == Logic::RIVER) {
                    c = game.covered(u, z) ? LOG : WATER;
                } else {
                    c = GRASS;
                }
                Face2D::dot(u, z, c);
            }
        }
        // Lives left, in the top corner.
        for (int i = 0; i < lives; ++i) Face2D::dot(i * 2, Face2D::H - 1, CRGB::White);
    }

    void showLost(const Logic &game, int livesLeft) {
        for (int i = 0; i < 6; ++i) {
            clearAll();
            drawField(game, livesLeft);
            Face2D::dot(game.u, game.z, i % 2 ? CRGB::Black : CRGB::Red);
            showCube();
            delay(110);
        }
    }
    // A bright line runs up the face.
    void showSweep(const CRGB &color) {
        for (int z = 0; z < Face2D::H + 4; ++z) {
            clearAll();
            for (int tail = 0; tail < 4; ++tail) {
                CRGB c = color;
                c.nscale8(255 >> tail);
                for (int u = 0; u < Face2D::W; ++u) Face2D::dot(u, z - tail, c);
            }
            showCube();
            delay(35);
        }
    }
}

void Crossing2d::run() {
    Serial.println("Starting Crossing 2D...");
    Logic game;
    int level = 1, lives = LIVES;
    game.start(level, millis());
    Face2D::Dir last = {0, 0};
    uint32_t hoppedMs = 0;

    while (true) {
        const GamepadState pad = Face2D::pad();
        if (pad.connected && pad.miscButtons) return;

        Logic::Event event = game.tick(millis());
        // One hop for each press; holding repeats it.
        const Face2D::Dir dir = Face2D::steer(pad);
        if (event == Logic::Event::None && dir && (!(dir == last) || uint32_t(millis() - hoppedMs) >= 260)) {
            hoppedMs = millis();
            event = game.hop(dir.du, dir.dz);
        }
        last = dir;

        clearAll();
        drawField(game, lives);
        Face2D::dot(game.u, game.z, CRGB::White);
        showCube();

        if (event == Logic::Event::Won) {
            showSweep(CRGB(0, 255, 120));
            game.start(++level, millis());
        } else if (event == Logic::Event::Lost) {
            showLost(game, --lives);
            if (lives > 0) {
                game.home();
            } else {
                showSweep(CRGB::Red);
                level = 1;
                lives = LIVES;
                game.start(level, millis());
            }
        }
        delay(5);
    }
}

void Crossing2d::renderIcon(TextureState &) {
    Logic game;
    game.start(1, 0);
    drawField(game, 0);
    Face2D::dot(Face2D::W / 2, Logic::STRIP, CRGB::White);
}
