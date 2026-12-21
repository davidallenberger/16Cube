// Touch game pad (render-board/src/TouchPad.h) and how it reaches the games
// through RemoteInputs, with the command-board receiver compiled out (as on
// the BurnCube).
#include "UARTReceiver.cpp"
#include <cstdio>
#include <cstdlib>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

static bool say(TouchPad &pad, uint32_t client, const char *text, uint32_t now) {
    TouchPad::Sample s;
    return TouchPad::parse(text, s) && pad.update(client, s, now);
}

static void testPad() {
    TouchPad pad;
    CHECK(!pad.takeFrame(0).connected);

    // Malformed text is refused and claims nothing.
    const char *bad[] = {"pad:", "pad:zz:0:0", "pad:1:2", "pad:1:2:3x", "pad:1234:0:0", "play:1", ""};
    for (const char *b : bad) CHECK(!say(pad, 1, b, 100));
    CHECK(!pad.owned(100));

    // Held buttons stay; each page bit lands on its own button.
    CHECK(say(pad, 1, "pad:1:0:0", 1000));
    GamepadState s = pad.takeFrame(1010);
    CHECK(s.connected && s.dpad == CubinaInput::DpadUp && !s.a && !s.miscButtons);
    CHECK(pad.takeFrame(1030).dpad == CubinaInput::DpadUp);
    CHECK(say(pad, 1, "pad:ff0:0:0", 1040));
    s = pad.takeFrame(1050);
    CHECK(s.a && s.b && s.x && s.y && s.l1 && s.l2 && s.r1 && s.r2 && !s.dpad);

    // A tap shorter than one frame still counts, exactly once.
    CHECK(say(pad, 1, "pad:0:0:0", 1100));
    pad.takeFrame(1101);
    CHECK(say(pad, 1, "pad:10:0:0", 1102) && say(pad, 1, "pad:0:0:0", 1104));
    CHECK(pad.takeFrame(1110).a);
    CHECK(!pad.takeFrame(1126).a);

    // Axes clamp to the gamepad range.
    CHECK(say(pad, 1, "pad:0:9999:-999", 1200));
    s = pad.takeFrame(1201);
    CHECK(s.axisX == 512 && s.axisY == -512);

    // Silence releases everything, including a tap that was still waiting.
    CHECK(say(pad, 1, "pad:14:0:0", 1300));
    CHECK(pad.takeFrame(1300 + TouchPad::FRESH_MS).connected);
    CHECK(say(pad, 1, "pad:20:0:0", 2000));
    CHECK(!pad.takeFrame(2001 + TouchPad::FRESH_MS).connected);
    CHECK(say(pad, 1, "pad:0:0:0", 2600));
    s = pad.takeFrame(2601);
    CHECK(s.connected && !s.b && !s.dpad);

    // One player at a time; the pad is free after closing or a long silence.
    CHECK(!say(pad, 2, "pad:1:0:0", 2700) && !pad.takeFrame(2701).dpad);
    pad.drop(2);
    CHECK(pad.ownedBy(1, 2700));
    pad.drop(1);
    CHECK(!pad.takeFrame(2702).connected && say(pad, 2, "pad:2:0:0", 2710));
    CHECK(!pad.claim(3, 2710 + TouchPad::LEASE_MS) && pad.claim(3, 2711 + TouchPad::LEASE_MS));
    CHECK(!pad.takeFrame(2712 + TouchPad::LEASE_MS).connected);

    // Clock wrap.
    pad.release();
    CHECK(say(pad, 4, "pad:4:0:0", 0xFFFFFFF0u));
    CHECK(pad.takeFrame(0x20).dpad == CubinaInput::DpadRight);
}

static void testMergeAndReceiver() {
    GamepadState bt, touch;
    bt.connected = true; bt.b = true; bt.axisX = 300;
    CHECK(mergePads(bt, touch).axisX == 300);
    touch.connected = true; touch.dpad = CubinaInput::DpadLeft;
    GamepadState m = mergePads(bt, touch);
    CHECK(m.b && m.dpad == CubinaInput::DpadLeft && m.axisX == 300);
    touch.axisX = -40;
    CHECK(mergePads(bt, touch).axisX == -40);
    CHECK(padInUse(m) && !padInUse(GamepadState()));

    CHECK(!RemoteInputs::gamepad(ROLE_MASTER).connected);
    RemoteInputs::setTouchPad(touch);
    CHECK(RemoteInputs::gamepad(ROLE_MASTER).dpad == CubinaInput::DpadLeft);
    CHECK(!RemoteInputs::gamepad(ROLE_PLAYER_2).connected);
    CHECK(!RemoteInputs::heldGamepad(ROLE_MASTER).connected);
    RemoteInputs::setTouchPad(GamepadState());
    CHECK(!RemoteInputs::gamepad(ROLE_MASTER).connected);
}

static void testSession() {
    typedef PlaySession::Step Step;
    PlaySession p;
    // From the page: pauses when the pad goes, runs when it is back, and
    // returns to the show after a minute without one.
    p.start(1000, true);
    CHECK(p.update(1010, false, false) == Step::Run);
    CHECK(p.update(1100, true, true) == Step::Run);
    CHECK(p.update(1200, false, false) == Step::Pause);
    CHECK(p.update(5000, true, false) == Step::Run);
    CHECK(p.update(5000 + PlaySession::LOST_MS, false, false) == Step::Pause);
    CHECK(p.update(5001 + PlaySession::LOST_MS, false, false) == Step::Quit);
    // Connected but untouched.
    p.start(0, true);
    CHECK(p.update(PlaySession::IDLE_MS, true, false) == Step::Run);
    CHECK(p.update(PlaySession::IDLE_MS + 1, true, false) == Step::Quit);
    p.start(0, true);
    CHECK(p.update(PlaySession::IDLE_MS - 5, true, true) == Step::Run);
    CHECK(p.update(PlaySession::IDLE_MS + 5, true, false) == Step::Run);
    // A message going around: a minute without a touch, tablet or not.
    p.start(0, true);
    CHECK(p.update(100, true, true, true) == Step::Run);
    CHECK(p.update(30000, false, false, true) == Step::Run);
    CHECK(p.update(100 + PlaySession::SHOW_MS, false, false, true) == Step::Run);
    CHECK(p.update(101 + PlaySession::SHOW_MS, false, false, true) == Step::Quit);
    CHECK(p.update(90000, true, true, true) == Step::Run);
    CHECK(p.update(90000 + PlaySession::SHOW_MS, true, false, true) == Step::Run);
    CHECK(p.update(90001 + PlaySession::SHOW_MS, true, false, true) == Step::Quit);
    // From the Bluetooth menu: pauses, never quits.
    p.start(0, false);
    CHECK(p.update(10, true, true) == Step::Run);
    CHECK(p.update(100000000u, false, false) == Step::Pause);
    CHECK(p.update(100000001u, true, false) == Step::Run);
}

int main() {
    testPad();
    testMergeAndReceiver();
    testSession();
    if (failures) return EXIT_FAILURE;
    std::puts("Touch pad: taps, release on silence, one player, pause and return to the show: OK");
    return 0;
}
