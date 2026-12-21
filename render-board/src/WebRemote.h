#pragma once
// Phone web remote (CUBINA_WEB_REMOTE=1 only). docs/ideas/WEB_REMOTE.md.
//
// The render board's radio runs an open access point "Cubina" and one page
// at http://192.168.4.1 that talks over a WebSocket. Threads:
//   - Wi-Fi, the web server and the status sender run on core 0. They only
//     write the request mailbox and read the status snapshot below.
//   - The render task (core 1) takes requests once per frame at
//     CubeSystem::frameCheckpoint() and publishes status. Only it touches
//     the deck, FastLED and the LED arrays.

#include <stdint.h>
#include "GamepadState.h"

#if CUBINA_WEB_REMOTE
namespace WebRemote {
    // setup(), BEFORE initCube(): Wi-Fi start may write PHY calibration to
    // flash, which must not happen while LED frames are going out.
    void begin();

    enum class Action : uint8_t { None, Next, Previous, Remix, Pick, Look };

    struct Controls {
        Action action;              // at most one per frame
        uint8_t pickLine, pickIndex; // Pick: the version tapped (publishVariant)
                                     // Look: 0 shader / 1 color; 0 back / 1 on
        bool hold;                  // page Hold latch (on at boot)
        uint8_t brightnessPercent;  // 0..100 of the build's ceiling
        uint16_t speedPercent;      // 25..400, 100 = tuned speed
    };
    // Render task, once per frame. A button press stays queued until a card
    // is running (takeAction), so quick presses each land on a real card.
    Controls takeControls(bool takeAction);

    // Render task: a card step started (wall clock), or was replayed.
    void cardStarted(uint32_t wallStartMs, uint32_t durationMs);
    // Render task: the fields of the per-card debug line.
    void publishCard(const char *name, int step, int total, const char *shader,
                     const char *color, const char *speed, const char *speedConstant,
                     const char *detail);
    // Render task, after publishCard (which clears them): one line of named
    // variations, "A|B|C", with the one now playing (-1 = several at once).
    constexpr uint8_t kVariantLines = 3;
    // tappable: the page may ask for any of them (Action::Pick).
    void publishVariant(uint8_t line, const char *label, const char *options, int selected,
                        bool tappable = true);
    // Render task, after publishCard (which clears it): where the shader and
    // color now playing sit in the lists the arrows step through (-1 = not
    // one of them). The page shows arrows for a list of two or more.
    void publishLook(int shader, int shaderCount, int color, int colorCount);
    // Render task: replace the shader and color lines, for effects that pick
    // their own after the card is published.
    void publishMaterial(const char *shader, const char *color);
    // Render task: the version shown on a tappable line, or -1.
    int shownVariant(uint8_t line);
    // ---- Touch games: page /play, WebSocket /pad (TouchPad.h) ----
    // setup(): the app registry's games, named for the page's tiles. The
    // strings must be permanent. Numbers are registry positions.
    constexpr uint8_t kMaxGames = 16;
    void setGames(int firstIndex, const char *const *names, uint8_t count);
    struct Play {
        int request;        // -1 none, 0 leave the game, else start this one
        GamepadState pad;   // this frame's touch pad (not connected = none)
        bool used;          // a layer was flicked or the view turned
    };
    // Render task, once per frame.
    Play takePlay();
    // Rubik's on the page. Layers flicked wait here until the cube has turned
    // them; the stickers (54 letters, RubiksTurn.h) tell the page the truth.
    struct Turn { uint8_t axis, layer; int8_t dir; };
    bool takeTurn(Turn &turn);
    void publishStickers(const char *stickers);  // "" = not ready, drops turns

    // Shape Fun: the next shape picked on the page (0-9, ShapeType order).
    bool takeShape(uint8_t &kind);
    // Breakout: lights the finger moved the paddle since the last call.
    bool takeNudge(float &x, float &y);
    // Tetris 3D: the page's Watch was tapped since the last call.
    bool takeWatch();
    // The cube is playing or showing something for someone: not idle.
    void keepPlaying();
    // Message: the latest message sent from the page (MessageLogic.h checks
    // it), and what the cube is doing with it: 0 ready, 1 counting 3-2-1
    // until endMs, 2 scrolling.
    constexpr size_t kMaxMessage = 260;  // the longest /pad message
    // "msg:" counts 3-2-1 first, "now:" goes up at once, while it is typed.
    bool takeMessage(char *out, size_t room);
    // A newer message or the page's Stop is waiting: end the one showing.
    // textOnly: a newer message, not Stop.
    bool messageWaiting(bool textOnly = false);
    void publishMessage(uint8_t state, uint32_t endMs);
    // The 15 puzzle and 2048: the next tap or swipe (TileLogic.h, move:N),
    // and the board the page draws ("" = none).
    bool takeMove(uint8_t &move);
    constexpr size_t kMaxBoard = 47;
    void publishBoard(const char *text);
    // The page's speed slider, in percent of the usual text speed.
    uint16_t messageSpeed();

    // Render task: the game now running (0 = none) and whether it waits.
    void publishPlay(int index, bool paused);

    // Render task, about four times a second.
    void publishFrame(uint8_t ceiling, uint8_t setBrightness, uint8_t appliedBrightness,
                      float litAmps, float darkAmps, bool held, bool ambient);
}
#endif
