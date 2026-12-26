// Message page rules (MessageLogic.h): what the cube accepts, what it turns
// it into, and that the page's picture list matches the cube's.
#include "../render-board/src/Games/MessageLogic.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

static bool ok(const char *msg, std::string *out = nullptr, int *cols = nullptr) {
    MessageLogic::Settings s;
    char text[MessageLogic::MAX_OUT + 1];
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
    CHECK(ok("msg:1:0:0:0:`R27` CUBINA `L27``R31``32`", &t, &cols));
    CHECK(t == "`R(77.78.79.80)` CUBINA `L(77.78.79.80)``R93``94`");
    CHECK(cols == 16 * 4 + 8 * 16);
    CHECK(ok("msg:0:15:7:6:I `C7` YOU", &t, &cols) && t == "I `C21` YOU" && cols == 6 * 12 + 16);
    CHECK(ok("msg:1:0:0:0:`CL0`", &t) && t == "`CL(1.2.3)`");
    // Refused: Hebrew, raw frame numbers or frame lists, unknown pictures,
    // the Star of David by any route, non-ASCII, bad settings, empty.
    CHECK(!ok("msg:1:0:0:0:`HeM`"));
    // 29 is the page's Butterfly, not frame 29 (the Star of David).
    CHECK(ok("msg:1:0:0:0:`29`", &t) && t == "`(85.86.87.88)`");
    CHECK(!ok("msg:1:0:0:0:`45`"));
    CHECK(!ok("msg:1:0:0:0:`(29)`"));
    CHECK(!ok("msg:1:0:0:0:`{29,1}`"));
    CHECK(!ok("msg:1:0:0:0:`B3`"));
    CHECK(!ok("msg:1:0:0:0:`3"));
    CHECK(!ok("msg:1:0:0:0:caf\xc3\xa9"));
    CHECK(!ok("msg:2:0:0:0:HI"));
    CHECK(!ok("msg:1:16:0:0:HI"));
    CHECK(!ok("msg:1:0:8:0:HI"));
    CHECK(!ok("msg:1:0:0:7:HI"));
    CHECK(!ok("msg:1:0:0:0:"));
    CHECK(!ok("nope"));
    // With no text, only a background (owner, 2026-12-26).
    {
        MessageLogic::Settings s;
        CHECK(MessageLogic::parseLook("now:1:9:3:2:", s) && s.background == 3 && s.palette == 2 && s.color == 9);
        CHECK(!MessageLogic::parseLook("now:1:9:3:2:HI", s) && !MessageLogic::parseLook("msg:1:9:3:2:", s));
        CHECK(!MessageLogic::parseLook("now:1:9:8:0:", s) && !ok("now:1:9:3:2:"));
        // The usual look: flowing rainbow, no background.
        const MessageLogic::Settings usual;
        CHECK(usual.color == MessageLogic::TEXT_COLORS && usual.background == MessageLogic::OFF);
        CHECK(ok((std::string("now:1:9:7:0:") + MessageLogic::STARTER).c_str(), &t) && t == "`(4.5.6)` CUBINA `(4.5.6)`");
    }
    // No picture of the page's list is the Star of David (frame 29) or Hebrew.
    for (int i = 0; i < MessageLogic::PICTURE_COUNT; ++i) {
        const MessageLogic::Picture &p = MessageLogic::PICTURES[i];
        CHECK(!(p.first <= 29 && 29 < p.first + p.count));
        CHECK(p.first + p.count <= 103);
    }
    // Limit: 40 letters and pictures, in any mix, even the longest ones.
    const std::string head = "msg:1:0:0:0:", pic = "`CR31`", wide = "`CR30`";
    std::string all = head, mixed = head;
    for (int i = 0; i < 40; ++i) { all += wide; mixed += i % 2 ? "A" : pic; }
    CHECK(int(all.size()) <= MessageLogic::MAX_WIRE);
    CHECK(ok(all.c_str(), &t, &cols) && cols == 640 && int(t.size()) <= MessageLogic::MAX_OUT);
    CHECK(ok(mixed.c_str()));
    CHECK(!ok((all + "A").c_str()));
    CHECK(!ok((mixed + pic).c_str()));
    CHECK(ok((head + std::string(40, 'A')).c_str()));
    CHECK(!ok((head + std::string(41, 'A')).c_str()));
    // The disco ball is gone (owner, 2026-12-21).
    for (const MessageLogic::Picture &p : MessageLogic::PICTURES) CHECK(!std::strstr(p.name, "Disco"));
    // While it is typed: "now:" is the same message, shown at once.
    {
        MessageLogic::Settings s;
        char out[MessageLogic::MAX_OUT + 1];
        int c = 0;
        CHECK(MessageLogic::compile("now:1:0:0:0:HI", s, out, sizeof(out), c) && s.live && c == 32);
        CHECK(MessageLogic::compile("msg:1:0:0:0:HI", s, out, sizeof(out), c) && !s.live);
        // Each letter typed shows at once; the ones before it stay put.
        using MessageLogic::livePosition;
        int pos = livePosition(0, 0, 16, 80);
        CHECK(pos == 15);
        CHECK(livePosition(pos + 4, 80, 32, 96) == 31);    // fast typing: up to the corner
        CHECK(livePosition(pos + 30, 80, 32, 96) == 45);   // slow: the new letter joins the text where it is
        CHECK(livePosition(45, 96, 16, 80) == 45);         // a letter taken away
        CHECK(livePosition(95, 96, 16, 80) == 15);         // past the end: comes in again
        for (int p = 0; p < 96; ++p) for (int columns : {16, 28, 44}) {
            const int q = livePosition(p, 96, columns, columns + 64);
            CHECK(q >= columns - 1 && q < columns + 64);   // the last letter is on the cube
        }
    }
    // Blank columns (one letter is the scroller's own) reach around the cube,
    // so the message goes by once: 60 lights, and 36 on the narrow face.
    for (int perimeter : {60, 36}) for (int size = 0; size < 2; ++size) {
        const int lead = MessageLogic::leadSpaces(uint8_t(size), perimeter);
        CHECK(lead >= 0 && lead <= MessageLogic::MAX_LEAD);
        CHECK((lead + 1) * MessageLogic::letterWidth(uint8_t(size)) >= perimeter);
    }
    // The page's picture list is the cube's.
    std::ifstream f("render-board/src/TouchPadPage.h");
    std::stringstream ss;
    ss << f.rdbuf();
    const std::string page = ss.str();
    // Same plain colors, white last, and the same backgrounds and palettes as Message.cpp.
    CHECK(page.find("const INK=[[255,0,0],[255,110,0],[255,230,0],[0,255,40],[0,220,255],[0,40,255],[150,0,255],[255,0,140],[255,255,255]];") != std::string::npos);
    CHECK(page.find("const BGS=['Flow','Clouds','Hiphotic','Waves','Lava lamp','Glitter','Soap','Off'];") != std::string::npos);
    CHECK(page.find("const PALS=['Rainbow','Party','Ocean','Lava','Forest','Heat','Cloud'];") != std::string::npos);
    CHECK(page.find("white-space:pre;") != std::string::npos);  // a space stays a space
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
