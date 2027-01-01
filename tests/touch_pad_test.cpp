// Touch game pad (render-board/src/TouchPad.h) and how it reaches the games
// through RemoteInputs, with the command-board receiver compiled out (as on
// the BurnCube).
#include "UARTReceiver.cpp"
#include "ShowMode.h"
#include "SoundQueue.h"
#include "TouchPad.h"
#include <string>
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

// Sounds on their way to the page.
static void testSounds() {
    SoundQueue q;
    char text[SoundQueue::TEXT];
    const auto next = [&] { return q.take(text, sizeof(text)) ? std::string(text) : std::string("-"); };
    // Outside a game (animation cards share code with games): nothing.
    q.play(3); q.background(4);
    CHECK(next() == "-" && !q.current());
    q.game(true);
    q.play(3); q.background(4); q.background(4); q.play(0);
    CHECK(next() == "x0,s3,l4" && q.current() == 4 && next() == "-");
    q.background(0); q.play(5); q.background(4);
    CHECK(next() == "l0,s5,l4");
    // Leaving drops what is still waiting and stops the loop.
    q.play(6);
    q.game(false);
    CHECK(next() == "x0" && !q.current());
    // Full: the rest is dropped, and the longest text fits.
    q.game(true);
    for (int i = 0; i < 40; ++i) q.play(200);
    std::string want = "x0";
    for (int i = 1; i < SoundQueue::SIZE; ++i) want += ",s200";
    CHECK(next() == want);
    CHECK(GameSound::Count - 1 < 1000 && GameSound::None == 0);
    CHECK(GameSound::Merge8192 - GameSound::Merge4 == 11 && GameSound::PacSiren5 - GameSound::PacSiren1 == 4);
    CHECK(GameSound::RubiksTurn10 - GameSound::RubiksTurn1 == 9 && GameSound::FifteenSlide5 - GameSound::FifteenSlide1 == 4);
}

static void testReceiver() {
    GamepadState touch;
    touch.connected = true;
    CHECK(!padInUse(touch) && !padInUse(GamepadState()));
    touch.dpad = CubinaInput::DpadLeft;
    CHECK(padInUse(touch));

    CHECK(!RemoteInputs::gamepad(ROLE_MASTER).connected);
    RemoteInputs::setTouchPad(touch);
    CHECK(RemoteInputs::gamepad(ROLE_MASTER).dpad == CubinaInput::DpadLeft);
    CHECK(!RemoteInputs::gamepad(ROLE_PLAYER_2).connected);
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
    // Puzzles get three minutes, and so does a game the cube plays (Watch).
    p.start(0, true, PlaySession::THINK_MS);
    CHECK(p.update(PlaySession::THINK_MS, true, false) == Step::Run);
    CHECK(p.update(PlaySession::THINK_MS + 1, true, false) == Step::Quit);
    p.start(0, true);
    CHECK(p.update(PlaySession::THINK_MS, true, false, false, true) == Step::Run);
    CHECK(p.update(PlaySession::THINK_MS + 1, true, false, false, true) == Step::Quit);
    // From the Bluetooth menu: pauses, never quits.
    p.start(0, false);
    CHECK(p.update(10, true, true) == Step::Run);
    CHECK(p.update(100000000u, false, false) == Step::Pause);
    CHECK(p.update(100000001u, true, false) == Step::Run);
}

static void testShowMode() {
    typedef ShowMode::Mode Mode;
    ShowMode m;
    // Power-on: random play, for good.
    CHECK(m.mode() == Mode::Show && !m.held() && !m.update(4000000000u) && m.mode() == Mode::Show);
    // A guest's first tap holds; Auto-play stays as they set it.
    m.guest(1000);
    CHECK(m.mode() == Mode::Guest && m.held());
    m.setHold(false);
    m.guest(2000);
    CHECK(!m.held());
    // A minute without a touch, Auto-play on or off, once.
    CHECK(!m.update(2000 + ShowMode::GUEST_MS));
    CHECK(m.update(2001 + ShowMode::GUEST_MS) && m.mode() == Mode::Show && !m.held());
    CHECK(!m.update(900000));
    // Looking and playing count as use, but start nothing.
    m.guestActive(900000);
    CHECK(m.mode() == Mode::Show);
    m.guest(900000);
    m.guestActive(950000);
    CHECK(!m.update(950000 + ShowMode::GUEST_MS) && m.held());
    // The owner takes over and stays, past any guest limit.
    m.setHold(false);
    m.manage(960000);
    CHECK(m.mode() == Mode::Manage && m.held());
    CHECK(!m.update(960000 + ShowMode::MANAGE_MS));
    CHECK(m.update(960001 + ShowMode::MANAGE_MS) && m.mode() == Mode::Show);
    // Auto-play through the whole deck is a review, not a forgotten page.
    m.manage(0);
    m.setHold(false);
    CHECK(!m.update(3 * ShowMode::MANAGE_MS) && m.mode() == Mode::Manage);
    // Across the clock's wrap.
    m.show();
    m.guest(0xfffffff0u);
    CHECK(!m.update(100) && m.update(ShowMode::GUEST_MS));
}

static void testMusicVisit() {
    MusicVisit v;
    CHECK(!v.active() && !v.update(900000, false, true));  // the button's: it stays
    v.start(1000);
    CHECK(v.active() && !v.update(1000 + MusicVisit::QUIET_MS, false, true));
    CHECK(!v.update(1001 + MusicVisit::QUIET_MS, false, false));  // someone is here
    CHECK(v.update(1001 + MusicVisit::QUIET_MS, false, true));
    CHECK(!v.update(500000, true, true));  // music: it goes on
    CHECK(!v.update(500000 + MusicVisit::QUIET_MS, false, true));
    CHECK(v.update(500001 + MusicVisit::QUIET_MS, false, true));
    v.start(0xfffffff0u);
    CHECK(!v.update(100, false, true) && v.update(MusicVisit::QUIET_MS, false, true));
    v.stop();
    CHECK(!v.active());
}

static void testSettings() {
    ShowSettings s;
    CHECK(!s.inOrder && s.seconds == ShowSettings::SECONDS && s.laps == 2);  // at power-on
    CHECK(s.command("order:1") && s.inOrder && s.command("secs:45") && s.seconds == 45 && s.command("laps:3") && s.laps == 3);
    CHECK(s.command("secs:0") && s.seconds == 10 && s.command("secs:99999") && s.seconds == 600);
    CHECK(s.command("laps:-1") && s.laps == 1 && s.command("laps:999") && s.laps == 10);
    CHECK(!s.command("bri:10") && !s.command("") && !s.command("order") && s.inOrder);
    // Music has its own; each goes back to its default alone.
    CHECK(!s.musicInOrder && s.musicSeconds == 30 && s.command("morder:1") && s.command("msecs:15"));
    CHECK(s.command("usual") && !s.inOrder && s.seconds == ShowSettings::SECONDS && s.laps == 2);
    CHECK(s.musicInOrder && s.musicSeconds == 15 && s.command("msecs:1") && s.musicSeconds == 10);
    CHECK(s.command("order:1") && s.command("musual") && !s.musicInOrder && s.musicSeconds == 30 && s.inOrder);
}

static uint32_t testRandom() {
    static uint32_t x = 1;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return x;
}

static void testShuffle() {
    ShuffleDeal deal;
    uint8_t current = 255, first[2] = {0, 0};
    for (int round = 0; round < 500; ++round) {
        bool seen[80] = {};
        for (int i = 0; i < 80; ++i) {
            const uint8_t card = deal.next(80, 74, current, testRandom);
            CHECK(card < 80 && card != current && !seen[card]);
            CHECK((card < 74) == (i < 74));  // animations, then words and icons
            seen[card] = true;
            current = card;
            if (!i && round < 2) first[round] = card;
        }
    }
    CHECK(first[0] != first[1]);
    // Places 0-8 hold one animation, 9 and 10 another: all dealt, and the same
    // one never twice running while another is left.
    ShuffleDeal repeats;
    const auto animation = [](uint8_t place) { return place < 9 ? 0 : place < 11 ? 1 : int(place); };
    const auto same = [animation](uint8_t a, uint8_t b) { return animation(a) == animation(b); };
    int running = 0;
    current = 255;
    for (int round = 0; round < 500; ++round) {
        bool seen[80] = {};
        for (int i = 0; i < 80; ++i) {
            const uint8_t card = repeats.next(80, 74, current, testRandom, same);
            CHECK(card < 80 && !seen[card] && (card < 74) == (i < 74));
            seen[card] = true;
            if (current < 80 && same(card, current)) ++running;
            current = card;
        }
    }
    CHECK(running < 50);
    // Guests pick cards in between: still never the one now playing.
    for (int i = 0; i < 100000; ++i) {
        if (testRandom() % 3 == 0) current = uint8_t(testRandom() % 80);
        const uint8_t card = deal.next(80, 74, current, testRandom);
        CHECK(card < 80 && card != current);
        current = card;
    }
}

int main() {
    testPad();
    testSounds();
    testReceiver();
    testSession();
    testShowMode();
    testMusicVisit();
    testSettings();
    testShuffle();
    if (failures) return EXIT_FAILURE;
    std::puts("Touch pad: taps, release on silence, one player, sounds, pause and return to the show, random play: OK");
    return 0;
}
