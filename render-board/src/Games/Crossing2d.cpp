#include "Crossing2d.h"
#include "GameSound.h"
#include "CrossingLogic.h"
#include "Face2D.h"

// Frogger (owner's name, 2026-12-20). Everything is drawn in 2x2 blocks.
namespace {
    typedef CrossingLogic<Face2D::W, Face2D::H> Logic;
    constexpr int LIVES = 3;
    constexpr uint32_t HOP_MS = 90;  // in mid-air, half way, like the arcade frog

    const CRGB CARS[6] = {CRGB(255, 0, 60), CRGB(255, 170, 0), CRGB(160, 0, 255),
                          CRGB(0, 255, 120), CRGB(255, 60, 0), CRGB(0, 200, 255)};
    const CRGB LOG(255, 110, 0), WATER(0, 0, 70), GRASS(0, 45, 0), HEDGE(0, 110, 0);

    // The frog cycles through the rainbow at full value.
    CRGB frogColor() {
        CRGB c;
        hsv2rgb_rainbow(CHSV(uint8_t(millis() / 8), 255, 255), c);
        const uint8_t peak = max(c.r, max(c.g, c.b));
        return CRGB(c.r * 255 / peak, c.g * 255 / peak, c.b * 255 / peak);
    }
    void square(int u, int z, const CRGB &c) {
        for (int i = 0; i < 4; ++i) Face2D::dot(u + (i & 1), z + (i >> 1), c);
    }

    void drawField(const Logic &game, int lives) {
        for (int r = 0; r < Logic::ROWS; ++r) {
            for (int u = 0; u < Face2D::W; ++u) {
                CRGB c = GRASS;
                switch (Logic::kind(r)) {
                    case Logic::ROAD: c = game.covered(u, r) ? CARS[(r + game.item(u, r)) % 6] : CRGB::Black; break;
                    case Logic::RIVER: c = game.covered(u, r) ? LOG : WATER; break;
                    case Logic::HOMES: {
                        const int h = Logic::homeOver(u);
                        c = h < 0 ? HEDGE : game.filled[h] ? frogColor() : CRGB::Black;
                        break;
                    }
                    default: break;
                }
                Face2D::dot(u, 2 * r, c);
                Face2D::dot(u, 2 * r + 1, c);
            }
        }
        // Lives left, along the bottom right.
        for (int i = 0; i < lives; ++i) Face2D::dot(Face2D::W - 1 - 2 * i, 0, CRGB::White);
    }

    void drawFrog(const Logic &game) {
        // Half way through a hop for a moment, then landed.
        if (uint32_t(millis() - game.hopMs) < HOP_MS)
            square((game.u + game.fromU) / 2, game.row + game.fromRow, frogColor());
        else
            square(game.u, 2 * game.row, frogColor());
    }

    // A new frog: its tune, then the music from the beginning.
    void playNewFrog() {
        GameSound::background(GameSound::None);
        GameSound::play(GameSound::FrogNew);
        GameSound::background(GameSound::FrogMusic);
    }

    void showLost(const Logic &game, int livesLeft) {
        for (int i = 0; i < 6; ++i) {
            clearAll();
            drawField(game, livesLeft);
            square(game.u, 2 * game.row, i % 2 ? CRGB::Black : CRGB::Red);
            showCube();
            delay(110);
        }
    }
    // A bright band runs up the face.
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
    Serial.println("Starting Frogger...");
    Logic game;
    int level = 1, lives = LIVES;
    game.start(level, millis());
    GameSound::play(GameSound::FrogOpening);
    GameSound::background(GameSound::FrogMusic);
    Face2D::Dir last = {0, 0};

    while (true) {
        const GamepadState pad = Face2D::pad();
        if (pad.connected && pad.miscButtons) return;

        Logic::Event event = game.tick(millis());
        // One hop for each new swipe or press; holding does not repeat.
        const Face2D::Dir dir = Face2D::steer(pad);
        if (event == Logic::Event::None && dir && !(dir == last)) {
            const int u = game.u, row = game.row;
            event = game.hop(dir.du, dir.dz, millis());
            if (game.u != u || game.row != row) GameSound::play(GameSound::FrogHop);
        }
        last = dir;

        clearAll();
        drawField(game, lives);
        if (event != Logic::Event::Home && event != Logic::Event::Won) drawFrog(game);
        showCube();

        if (event == Logic::Event::Home) {
            playNewFrog();
            delay(250);
            game.home();
        } else if (event == Logic::Event::Won) {
            playNewFrog();
            delay(400);
            showSweep(CRGB(0, 255, 120));
            game.start(++level, millis());
        } else if (event == Logic::Event::Lost) {
            GameSound::background(GameSound::None);
            GameSound::play(Logic::kind(game.row) == Logic::ROAD ? GameSound::FrogSquashed : GameSound::FrogSplash);
            showLost(game, --lives);
            if (lives > 0) {
                playNewFrog();
                game.home();
            } else {
                GameSound::play(GameSound::FrogGameOver);
                GameSound::background(GameSound::FrogMusic);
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
    game.filled[1] = true;
    drawField(game, 0);
    square(Face2D::W / 2 - 1, 2 * Logic::STRIP, frogColor());
}
