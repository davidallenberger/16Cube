#pragma once
// Touch game pad from the /play web page (docs/ideas/GAMES.md). Pure logic:
// no Wi-Fi, clock or lock here, so tests/touch_pad_test.cpp runs all of it.
// WebRemote.cpp owns the one TouchPad (under its lock); CubeSystem.cpp owns
// the one PlaySession (render task only). Times are real milliseconds.
#include <stdint.h>
#include <stdio.h>
#include "GamepadState.h"

// One player at a time: the first page to press Play holds the pad until it
// closes, or until nothing has been heard from it for LEASE_MS.
class TouchPad {
  public:
    // The page repeats its state every 100 ms while a game is on screen.
    // Silence longer than this releases every button and pauses the game.
    static constexpr uint32_t FRESH_MS = 500;
    static constexpr uint32_t LEASE_MS = 3000;

    // Bits sent by the page: 0-3 d-pad (as CubinaInput::Dpad*), 4-7 A B X Y,
    // 8-11 L1 L2 R1 R2. No Home/Select/Start: the page has its own Exit.
    static constexpr uint16_t ALL_BITS = 0x0FFF;

    bool claim(uint32_t client, uint32_t now) {
        if (owned(now) && owner != client) return false;
        if (owner != client || !hasOwner) {
            held = pressed = 0;
            axisX = axisY = 0;
            hasPad = false;
        }
        hasOwner = true;
        owner = client;
        heardMs = now;
        return true;
    }

    struct Sample { uint16_t bits; int16_t x, y; };

    // "pad:<hex bits>:<x>:<y>". False if malformed. Separate from update()
    // so no text is parsed while WebRemote's lock is held.
    static bool parse(const char *text, Sample &out) {
        unsigned bits = 0;
        int x = 0, y = 0, used = 0;
        if (sscanf(text, "pad:%3x:%4d:%4d%n", &bits, &x, &y, &used) != 3 || text[used]) return false;
        out.bits = uint16_t(bits & ALL_BITS);
        out.x = clampAxis(x);
        out.y = clampAxis(y);
        return true;
    }

    // False if it is not this page's turn.
    bool update(uint32_t client, const Sample &in, uint32_t now) {
        if (!claim(client, now)) return false;
        // Buttons that went down since the last message stay latched until a
        // frame has used them, so a tap shorter than a frame still counts.
        pressed |= uint16_t(in.bits & ~held);
        held = in.bits;
        axisX = in.x;
        axisY = in.y;
        padMs = now;
        hasPad = true;
        return true;
    }

    // The page closed or its socket dropped.
    void drop(uint32_t client) {
        if (hasOwner && owner == client) release();
    }
    void release() {
        hasOwner = hasPad = false;
        held = pressed = 0;
        axisX = axisY = 0;
    }

    bool owned(uint32_t now) const { return hasOwner && uint32_t(now - heardMs) <= LEASE_MS; }
    uint32_t player() const { return owner; }  // while owned()
    bool ownedBy(uint32_t client, uint32_t now) const { return owned(now) && owner == client; }

    // Render task, once per frame: held buttons plus latched taps.
    GamepadState takeFrame(uint32_t now) {
        GamepadState s;
        if (!hasPad || uint32_t(now - padMs) > FRESH_MS) {
            held = pressed = 0;  // a late tap must not land after the pause
            axisX = axisY = 0;
            return s;
        }
        const uint16_t b = held | pressed;
        pressed = 0;
        s.connected = true;
        s.dpad = uint8_t(b & 0x0F);
        s.a = b & 0x010; s.b = b & 0x020; s.x = b & 0x040; s.y = b & 0x080;
        s.l1 = b & 0x100; s.l2 = b & 0x200; s.r1 = b & 0x400; s.r2 = b & 0x800;
        s.axisX = axisX;
        s.axisY = axisY;
        return s;
    }

  private:
    static int16_t clampAxis(int v) { return int16_t(v < -512 ? -512 : v > 512 ? 512 : v); }

    bool hasOwner = false, hasPad = false;
    uint32_t owner = 0, heardMs = 0, padMs = 0;
    uint16_t held = 0, pressed = 0;
    int16_t axisX = 0, axisY = 0;
};

// Player 1 = Bluetooth pad and touch pad together; either one works.
inline GamepadState mergePads(GamepadState s, const GamepadState &touch) {
    if (!touch.connected) return s;
    s.connected = true;
    s.dpad |= touch.dpad;
    s.a |= touch.a; s.b |= touch.b; s.x |= touch.x; s.y |= touch.y;
    s.l1 |= touch.l1; s.l2 |= touch.l2; s.r1 |= touch.r1; s.r2 |= touch.r2;
    if (touch.axisX || touch.axisY) {
        s.axisX = touch.axisX;
        s.axisY = touch.axisY;
    }
    return s;
}

inline bool padInUse(const GamepadState &p) {
    return p.connected && (p.dpad || p.a || p.b || p.x || p.y || p.l1 || p.l2 || p.r1 || p.r2 ||
                           p.miscButtons || p.axisX > 200 || p.axisX < -200 ||
                           p.axisY > 200 || p.axisY < -200);
}

// Whether the running game should run, wait, or give the cube back.
class PlaySession {
  public:
    enum class Step : uint8_t { Run, Pause, Quit };
    // Games started from the page return to the show by themselves.
    static constexpr uint32_t IDLE_MS = 60000;   // connected, nobody touching
    // Puzzles need thinking time (Rubik's, 15 Puzzle, 2048), and a game the
    // cube plays by itself (Watch) is worth a look (owner, 2026-12-21).
    static constexpr uint32_t THINK_MS = 180000;
    static constexpr uint32_t LOST_MS = 60000;   // no pad at all
    // A message going around the cube (owner, 2026-12-21): it keeps going,
    // tablet or not, until a minute passes with nobody touching.
    static constexpr uint32_t SHOW_MS = 60000;

    void start(uint32_t now, bool startedFromPage, uint32_t idle = IDLE_MS) {
        idleMs = idle;
        fromPage = startedFromPage;
        hadPad = false;
        usedMs = seenMs = now;
    }

    Step update(uint32_t now, bool connected, bool inUse, bool showing = false,
                bool watching = false) {
        if (connected) {
            hadPad = true;
            seenMs = now;
        }
        if (inUse) usedMs = now;
        if (showing) {
            seenMs = now;
            return fromPage && uint32_t(now - usedMs) > SHOW_MS ? Step::Quit : Step::Run;
        }
        if (connected) {
            return fromPage && uint32_t(now - usedMs) > (watching ? THINK_MS : idleMs) ? Step::Quit : Step::Run;
        }
        if (fromPage && uint32_t(now - seenMs) > LOST_MS) return Step::Quit;
        // A game that never had a pad (Rubik's scramble, say) just runs.
        return hadPad ? Step::Pause : Step::Run;
    }

  private:
    bool fromPage = false, hadPad = false;
    uint32_t usedMs = 0, seenMs = 0, idleMs = IDLE_MS;
};
