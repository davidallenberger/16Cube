// Saved messages and the owner's PIN (SavedMessages.h) on a pretend flash that
// behaves like the real one: writing only turns 1s into 0s, only erasing
// brings them back, and the power can go at any byte.
#include "../render-board/src/SavedMessages.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace SavedMessages;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

struct FakeFlash {
    std::vector<uint8_t> bytes = std::vector<uint8_t>(0xE0000, 0xFF);
    const uint8_t *data = bytes.data();
    uint32_t size = 0xE0000;
    long power = -1;  // bytes written (or blocks erased) until it goes; -1 never
    int erases = 0, writes = 0;
    bool write(uint32_t at, const void *from, uint32_t n) {
        ++writes;
        CHECK(at % 4 == 0 && n % 4 == 0 && at + n <= size);
        for (uint32_t i = 0; i < n; ++i) {
            if (!power) return false;
            if (power > 0) --power;
            bytes[at + i] &= static_cast<const uint8_t *>(from)[i];
        }
        return true;
    }
    bool erase(uint32_t at, uint32_t n) {
        CHECK(at % 65536 == 0 && n % 4096 == 0 && at + n <= size);
        if (!power) return false;
        if (power > 0) --power;
        ++erases;
        std::memset(&bytes[at], 0xFF, n);
        return true;
    }
};
typedef Log<FakeFlash> TestLog;
static const char BUILD_A[16] = "build a", BUILD_B[16] = "build b";

static std::vector<std::string> all(const TestLog &log) {
    std::vector<std::string> out;
    uint32_t at = log.first(), time;
    const char *body;
    size_t n;
    while (log.next(at, log.end(), time, body, n)) out.push_back(std::to_string(time) + " " + std::string(body, n));
    return out;
}
static bool contains(const FakeFlash &f, const std::string &text) {
    return std::string(f.bytes.begin(), f.bytes.end()).find(text) != std::string::npos;
}

static void testLog() {
    FakeFlash f;
    {
        TestLog log(f);
        CHECK(!log.add(1, "before it starts"));
        CHECK(log.begin(BUILD_A) && f.erases == 0);  // blank after an upload: quick
        CHECK(!log.saving() && !log.add(1, "off at first"));
        CHECK(log.setSaving(true) && log.saving());
        CHECK(log.add(100, "hello") && log.add(200, "second one") && log.count() == 2);
    }
    {
        TestLog log(f);  // power back on: still saving, still there
        CHECK(log.begin(BUILD_A) && log.saving() && log.count() == 2);
        CHECK((all(log) == std::vector<std::string>{"100 hello", "200 second one"}));
        CHECK(log.clear() && log.count() == 0 && all(log).empty() && log.saving());
        CHECK(log.add(300, "after") && log.count() == 1);
        CHECK(f.erases == 0);  // never while the LEDs run
    }
    {
        TestLog log(f);  // the cleared ones are blotted out, the later one stays
        CHECK(log.begin(BUILD_A) && log.count() == 1 && all(log)[0] == "300 after");
        CHECK(!contains(f, "hello") && !contains(f, "second one"));
        CHECK(log.clear());
    }
    {
        TestLog log(f);  // nothing left: the space comes back
        CHECK(log.begin(BUILD_A) && log.saving() && log.end() == TestLog::DATA && f.erases > 0);
        CHECK(!contains(f, "after"));
        CHECK(log.add(400, "a secret"));
    }
    {
        TestLog log(f);  // other firmware: gone, and saving is off again
        CHECK(log.begin(BUILD_B) && !log.saving() && log.count() == 0 && !contains(f, "a secret"));
    }
}

static void testFull() {
    FakeFlash f;
    TestLog log(f);
    CHECK(log.begin(BUILD_A) && log.setSaving(true));
    const std::string longest(MAX_BODY, 'x');
    uint32_t n = 0;
    while (!log.full()) { CHECK(log.add(n, longest.c_str())); ++n; }
    CHECK(n == TestLog::MAX_MESSAGES);
    CHECK(!log.add(1, "one more") && log.count() == n);
    CHECK(all(log).size() == n);
    TestLog again(f);
    CHECK(again.begin(BUILD_A) && again.count() == n && again.full());
    CHECK(again.clear());
    // Short of space rather than count: refuses, and never writes past the end.
    CHECK(!again.full());
    uint32_t more = 0;
    while (again.add(more, longest.c_str())) ++more;
    CHECK(again.full() && more > 100 && again.end() <= f.size);
    std::printf("Saved messages: %u of the longest fit, and %u more after clearing without a restart\n", n, more);
    TestLog switches(f);
    CHECK(switches.begin(BUILD_A) && switches.count() == more);
}

// The power goes after every possible number of bytes.
static void testPowerLoss() {
    int kept = 0;
    for (long cut = 0; cut <= 40; ++cut) {
        FakeFlash f;
        {
            TestLog log(f);
            CHECK(log.begin(BUILD_A) && log.setSaving(true) && log.add(1, "first message"));
            f.power = cut;
            log.add(2, "interrupted one");
        }
        f.power = -1;
        TestLog log(f);
        CHECK(log.begin(BUILD_A) && log.saving());
        const auto got = all(log);
        CHECK(got.size() == log.count() && (got.size() == 1 || got.size() == 2) && got[0] == "1 first message");
        kept += got.size() == 2;
        CHECK(log.add(3, "next") && all(log).back() == "3 next");
        TestLog again(f);
        CHECK(again.begin(BUILD_A) && all(again).back() == "3 next" && again.count() == log.count());
    }
    CHECK(kept > 0 && kept < 41);
    // During the erase after clearing: nothing comes back.
    for (long cut = 0; cut < 60; ++cut) {
        FakeFlash f;
        {
            TestLog log(f);
            CHECK(log.begin(BUILD_A) && log.setSaving(true));
            for (int i = 0; i < 2000; ++i) CHECK(log.add(i, std::string(200, 'p').c_str()));
            CHECK(log.clear());
        }
        f.power = cut;
        { TestLog log(f); log.begin(BUILD_A); }
        f.power = -1;
        TestLog log(f);
        CHECK(log.begin(BUILD_A) && log.count() == 0 && !contains(f, "ppp"));
        CHECK(log.setSaving(true) && log.add(5, "fine") && log.count() == 1);
    }
}

static void testTyping() {
    std::vector<std::string> saved;
    const auto save = [&](const char *b) { saved.push_back(b); };
    const auto type = [&](Typing &t, const std::string &text, uint32_t &ms) {
        for (size_t i = 1; i <= text.size(); ++i) t.typed(text.substr(0, i).c_str(), ms += 200, save);
    };
    const auto rub = [&](Typing &t, const std::string &text, uint32_t &ms) {
        for (size_t i = text.size() - 1; i; --i) t.typed(text.substr(0, i).c_str(), ms += 100, save);
        t.ended(true, save);
    };
    uint32_t ms = 0xFFFFF000u;  // the clock wraps on the way
    const auto expect = [&](std::vector<std::string> want) { if (saved != want) { CHECK(false); for (auto &s : saved) std::printf("  \"%s\"\n", s.c_str()); } saved.clear(); };
    { Typing t; type(t, "hello world", ms); t.rest(ms + REST_MS - 1, save); expect({}); t.rest(ms + REST_MS, save); t.rest(ms + 2 * REST_MS, save); expect({"hello world"}); rub(t, "hello world", ms); expect({}); }
    { Typing t; type(t, "hello world", ms); t.sent("hello world", ms, save); t.sent("hello world", ms, save); expect({"hello world"}); t.ended(true, save); expect({}); }
    { Typing t; type(t, "burn on", ms); t.ended(true, save); expect({"burn on"}); }                       // Clear
    { Typing t; type(t, "burn on", ms); rub(t, "burn on", ms); type(t, "dust", ms); t.ended(true, save); expect({"burn on", "dust"}); }
    { Typing t; type(t, "hello wrl", ms); t.typed("hello w", ms, save); t.typed("hello wo", ms, save); t.typed("hello world", ms, save); t.ended(true, save); expect({"hello world"}); }
    { Typing t; type(t, "good night", ms); t.typed("Party `CR3`", ms, save); t.ended(true, save); expect({"good night", "Party `CR3`"}); }  // an example tapped
    { Typing t; type(t, "same", ms); t.ended(false, save); t.typed("same", ms, save); t.ended(true, save); expect({"same"}); }  // link dropped
    { Typing t; type(t, "hi", ms); t.ended(true, save); type(t, "hi", ms); t.ended(true, save); expect({"hi", "hi"}); }
    { Typing t; type(t, "not kept", ms); t.forget(); t.ended(true, save); expect({}); }

    CHECK(!std::strcmp(bodyOf("msg:1:0:0:0:Hi: you"), "Hi: you"));
    CHECK(!std::strcmp(bodyOf("now:1:15:7:6:`CR42`"), "`CR42`"));
    for (const char *bad : {"msg:1:0:0:0:", "msg:1:0:0:hi", "msg:1:115:0:0:hi", "msg:1::0:0:hi", "msg:1:0:0:", "msg:", "pad:1:0:0:0:x", "msg:1:0:0:0:a\tb", "msg:1:0:0:0:a\nb", "msg:1:0:0:0:\xC3\xA9"})
        CHECK(!bodyOf(bad));
    CHECK(bodyOf(("msg:1:0:0:0:" + std::string(MAX_BODY, 'a')).c_str()));
    CHECK(!bodyOf(("msg:1:0:0:0:" + std::string(MAX_BODY + 1, 'a')).c_str()));
}

static void testPin() {
    PinGate g;
    const char *pin = "407193";
    uint32_t ms = 0xFFFF0000u;
    CHECK(!g.anyLeft(ms));
    CHECK(g.tryPin("407193", pin, ms));
    for (const char *bad : {"", "40719", "4071933", "407194"}) CHECK(!g.tryPin(bad, pin, ms));
    CHECK(g.wait(ms) == 0 && g.tryPin(pin, pin, ms));  // the count starts over
    for (int i = 0; i < 5; ++i) CHECK(!g.tryPin("000000", pin, ms));
    const int minutes[] = {1, 2, 4, 8, 15, 15, 15};
    for (int m : minutes) {
        CHECK(g.wait(ms) == uint32_t(m) * 60);
        CHECK(!g.tryPin(pin, pin, ms + 1000));  // even the right one waits
        ms += uint32_t(m) * 60000 - 1;
        CHECK(g.wait(ms) == 1);
        CHECK(g.wait(++ms) == 0 && !g.tryPin("000000", pin, ms));
    }
    ms += 15 * 60000;
    CHECK(g.tryPin(pin, pin, ms));

    const uint32_t r1[4] = {1, 2, 3, 0xDEADBEEF}, r2[4] = {5, 6, 7, 8}, r3[4] = {9, 9, 9, 9};
    const std::string a = std::string("cubina=") + g.give(r1, ms);
    CHECK(a == "cubina=000000010000000200000003deadbeef");
    CHECK(g.allowed(a.c_str(), ms) && g.allowed(("x=1; " + a + "; y=2").c_str(), ms));
    for (const std::string &bad : {std::string(""), std::string("cubina="), a.substr(0, a.size() - 1), a + "0", "cubina=" + std::string(32, '0')})
        CHECK(!g.allowed(bad.c_str(), ms));
    const std::string b = std::string("cubina=") + g.give(r2, ms + 1000);
    CHECK(g.allowed(("cubina=" + std::string(32, 'f') + "; " + b).c_str(), ms + 1000));
    g.giveUp(b.c_str(), ms + 1000);
    CHECK(!g.allowed(b.c_str(), ms + 1000) && g.allowed(a.c_str(), ms + 1000));
    for (int i = 0; i < PinGate::PASSES; ++i) g.give(r3, ms + 2000 + i);
    CHECK(!g.allowed(a.c_str(), ms + 3000));  // the oldest made room
    CHECK(g.anyLeft(ms + 3000) && !g.anyLeft(ms + 3000 + PinGate::PASS_MS));
    const std::string c = std::string("cubina=") + g.give(r1, ms);
    CHECK(g.allowed(c.c_str(), ms + PinGate::PASS_MS - 1) && !g.allowed(c.c_str(), ms + PinGate::PASS_MS));
    // Locked out by someone else: a pass already given keeps working.
    const std::string d = std::string("cubina=") + g.give(r1, ms);
    for (int i = 0; i < 9; ++i) g.tryPin("111112", pin, ms);
    CHECK(g.wait(ms) && g.allowed(d.c_str(), ms));
}

int main() {
    testLog();
    testFull();
    testPowerLoss();
    testTyping();
    testPin();
    if (failures) { std::printf("%d failures\n", failures); return 1; }
    std::printf("Saved messages, power loss, typing and PIN checks passed\n");
}
