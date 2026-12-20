// Message page rules (MessageLogic.h): what the cube accepts, what it turns
// it into, and that the page's picture list matches the cube's.
#include "../render-board/src/Games/MessageLogic.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

static bool ok(const char *msg, std::string *out = nullptr, int *cols = nullptr) {
    MessageLogic::Settings s;
    char text[200];
    int c = 0;
    const bool good = MessageLogic::compile(msg, s, text, sizeof(text), c);
    if (good && out) *out = text;
    if (good && cols) *cols = c;
    return good;
}

int main() {
    std::string t;
    int cols = 0;
    // What the page sent in the browser test.
    CHECK(ok("msg:1:0:0:0:`R27` CUBINA `L27``R32``33`", &t, &cols));
    CHECK(t == "`R(73.74.75.76)` CUBINA `L(73.74.75.76)``R93``94`");
    CHECK(cols == 16 * 4 + 8 * 16);
    CHECK(ok("msg:0:9:7:6:I `C7` YOU", &t, &cols) && t == "I `C21` YOU" && cols == 6 * 12 + 16);
    CHECK(ok("msg:1:0:0:0:`CL0`", &t) && t == "`CL(1.2.3)`");
    // Refused: Hebrew, raw frame numbers or frame lists, unknown pictures,
    // the Star of David by any route, non-ASCII, bad settings, empty.
    CHECK(!ok("msg:1:0:0:0:`HeM`"));
    // 29 is the page's Heartbeat, not frame 29 (the Star of David).
    CHECK(ok("msg:1:0:0:0:`29`", &t) && t == "`(81.82.83.84)`");
    CHECK(!ok("msg:1:0:0:0:`34`"));
    CHECK(!ok("msg:1:0:0:0:`(29)`"));
    CHECK(!ok("msg:1:0:0:0:`{29,1}`"));
    CHECK(!ok("msg:1:0:0:0:`B3`"));
    CHECK(!ok("msg:1:0:0:0:`3"));
    CHECK(!ok("msg:1:0:0:0:caf\xc3\xa9"));
    CHECK(!ok("msg:2:0:0:0:HI"));
    CHECK(!ok("msg:1:10:0:0:HI"));
    CHECK(!ok("msg:1:0:8:0:HI"));
    CHECK(!ok("msg:1:0:0:7:HI"));
    CHECK(!ok("msg:1:0:0:0:"));
    CHECK(!ok("nope"));
    // No picture of the page's list is the Star of David (frame 29) or Hebrew.
    for (int i = 0; i < MessageLogic::PICTURE_COUNT; ++i) {
        const MessageLogic::Picture &p = MessageLogic::PICTURES[i];
        CHECK(!(p.first <= 29 && 29 < p.first + p.count));
        CHECK(p.first + p.count <= 95);
    }
    // Limits: 40 letters, 6 pictures, 320 columns.
    CHECK(ok("msg:0:0:0:0:ABCDEFGHIJKLMNOPQRSTUVWXYZ"));
    CHECK(!ok("msg:1:0:0:0:ABCDEFGHIJKLMNOPQRSTU"));  // 21 x 16 = 336 columns
    CHECK(ok("msg:1:0:0:0:`1``2``3``4``5``6`"));
    CHECK(!ok("msg:1:0:0:0:`1``2``3``4``5``6``7`"));
    // Passes: two, or around the cube twice for a short message.
    CHECK(MessageLogic::passes(200, 1, 60) == 2);
    CHECK(MessageLogic::passes(16, 1, 60) == 4);  // 32 columns: 120 / 32 -> 4
    // The page's picture list is the cube's.
    std::ifstream f("render-board/src/TouchPadPage.h");
    std::stringstream ss;
    ss << f.rdbuf();
    const std::string page = ss.str();
    const size_t a = page.find("const PICS=["), b = page.find("]];", a);
    CHECK(a != std::string::npos && b != std::string::npos);
    std::string list = page.substr(a, b - a);
    int n = 0;
    for (size_t at = list.find("['"); at != std::string::npos; at = list.find("['", at + 1), ++n) {
        char name[40] = "";
        unsigned first = 0, count = 0;
        if (std::sscanf(list.c_str() + at, "['%39[^']',%u,%u]", name, &first, &count) != 3) { CHECK(false); break; }
        if (n >= MessageLogic::PICTURE_COUNT) { CHECK(false); break; }
        const MessageLogic::Picture &p = MessageLogic::PICTURES[n];
        CHECK(std::string(name) == p.name && first == p.first && count == p.count);
    }
    CHECK(n == MessageLogic::PICTURE_COUNT);
    std::printf("Message: %d pictures, page and cube agree; refused Hebrew, frame lists, unknown pictures and non-ASCII\n", n);
    return failures ? 1 : 0;
}
