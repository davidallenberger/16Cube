// Phone web remote (CUBINA_WEB_REMOTE=1 only). See WebRemote.h and
// docs/ideas/WEB_REMOTE.md.
#include "WebRemote.h"
#include "UARTReceiver.h"
#if CUBINA_WEB_REMOTE
// Real time here: this file runs on core 0 and never touches scene timing.
#undef millis
#undef micros
#undef delay

#include "TouchPad.h"
#include "SoundQueue.h"
#include "TouchPadPage.h"
#include "PageNames.h"
#include "AnimationArt.h"
#include "MusicArt.h"
#include "ShowMode.h"
#include "TestDemo.h"
#include "Games/Message.h"
#include "Games/MessageLogic.h"
#include "SavedMessages.h"
#include "CubeSecrets.h"  // tools/cube_secrets.py, in the ignored build folder
#include "CubeCore.h"
#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <new>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#ifndef CUBINA_WIFI_SSID
#define CUBINA_WIFI_SSID "Cubina"
#endif
#ifndef CUBINA_WIFI_CHANNEL
#define CUBINA_WIFI_CHANNEL 6
#endif
// Which cube the page's amp estimate is for (estimateRemotePower).
#ifdef HARDWARE_BURNCUBE
#define CUBINA_SUPPLY_TEXT "BurnCube, 24 V"
static constexpr int kBurn = 1;  // which side of the cube players face
#else
#define CUBINA_SUPPLY_TEXT "desktop cube, 5 V"
static constexpr int kBurn = 0;
#endif
// Below this much free heap after Wi-Fi starts, the remote turns itself off
// and the cube keeps playing without it.
#ifndef CUBINA_REMOTE_MIN_HEAP
#define CUBINA_REMOTE_MIN_HEAP 60000
#endif

// web/game_icons.jpg, put in flash by the build (platformio.ini).
extern const uint8_t gameIconsStart[] asm("_binary_web_game_icons_jpg_start");
extern const uint8_t gameIconsEnd[] asm("_binary_web_game_icons_jpg_end");
// web/game_sounds.bin, the same way (tools/pack_game_sounds.py). May be empty.
extern const uint8_t gameSoundsStart[] asm("_binary_web_game_sounds_bin_start");
extern const uint8_t gameSoundsEnd[] asm("_binary_web_game_sounds_bin_end");
// web/piano.bin: the piano's recordings (tools/pack_piano.py).
extern const uint8_t pianoStart[] asm("_binary_web_piano_bin_start");
extern const uint8_t pianoEnd[] asm("_binary_web_piano_bin_end");

namespace {
    // Without the command board there is nothing to hear (BurnCube).
    constexpr bool kMusic = CUBINA_ENABLE_UART_RECEIVER;

    portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

    // ---- Requests: web task writes, render task takes (under lock) ----
    constexpr uint8_t kQueue = 8;
    struct Request {
        WebRemote::Action action;
        uint8_t line, index;
        uint32_t serial;
    };
    Request queue[kQueue];
    uint8_t queueHead = 0, queueCount = 0;
    ShowMode show;                // random play at power-on
    bool jumpAtRandom = false;    // random play took over: start a new card
    uint8_t reqBrightness = 100;
    uint16_t reqSpeed = 100;
    ShowSettings settings;        // the owner's, until the cube is switched off

    // ---- Status: render task writes, web task reads (under lock) ----
    struct Status {
        char name[64] = "Starting";
        char shader[48] = "";
        char color[96] = "";
        char speed[24] = "";
        char speedConstant[40] = "";
        char detail[72] = "";
        struct Variant {
            char label[20] = "";
            char options[200] = "";
            int8_t selected = -1;
            bool tappable = false;
        };
        Variant variants[WebRemote::kVariantLines];
        char strip[WebRemote::kMaxStrip + 1] = "";
        int8_t shaderPos = -1, shaderCount = 0, colorPos = -1, colorCount = 0;
        int16_t step = 0, total = 0;
        uint32_t cardStartMs = 0, cardDurationMs = 0;
        uint8_t ceiling = 0, setBrightness = 0, appliedBrightness = 0;
        float litAmps = 0, darkAmps = 0;
        bool held = false, ambient = true;
        uint8_t musicCard = 0, bpm = 0, input = 0, askedInput = 0, pattern = 0;
        bool inputMeasured = false, remix = false;
        WebRemote::Heard heard = WebRemote::Heard::NoLink;
        uint16_t fps10 = 0, gapMs = 0;  // frames a second x 10, longest gap; the last second
        uint32_t cardSerial = 0;
    } status;

    bool running = false;
    DNSServer dns;
    AsyncWebServer server(80);
    AsyncWebSocket ws("/ws");      // the owner's page
    AsyncWebSocket guestWs("/show"); // the guest page's Animations
    AsyncWebSocket padWs("/pad");

    // ---- Touch games (all under lock) ----
    TouchPad touch;
    SoundQueue sounds;            // for the player's page
    uint32_t soundPack = 0;       // names the pack, so pages may keep it; 0 = none
    int playRequest = -1;         // the latest tap wins
    int playIndex = 0;
    bool playPaused = false;
    const char *gameNames[WebRemote::kMaxGames] = {};
    uint8_t gameCount = 0;
    int firstGame = 1;
    bool playUsed = false, playWatching = false;
    constexpr uint8_t kTurns = 12;
    WebRemote::Turn turns[kTurns];
    uint8_t turnHead = 0, turnCount = 0;
    bool turning = false;         // taken by the game, stickers not yet sent
    char stickers[55] = "";
    // Shape Fun: shapes picked on the page, waiting for the cube.
    constexpr uint8_t kShapes = 8;
    uint8_t shapes[kShapes];
    uint8_t shapeHead = 0, shapeCount = 0;
    PianoLogic::Inbox piano;
    // The longest: a message from the message page (MessageLogic.h).
    using WebRemote::kMaxMessage;
    bool watchAsked = false;
    char message[kMaxMessage + 1] = "";
    bool messageUp = false;
    bool messageStop = false;  // the page's Stop, until the cube is ready again
    // The 15 puzzle and 2048: taps and swipes waiting, and the board.
    constexpr uint8_t kMoves = 8;
    uint8_t moves[kMoves];
    uint8_t moveHead = 0, moveCount = 0;
    char board[WebRemote::kMaxBoard + 1] = "";
    uint16_t messagePercent = 100;  // the page's speed slider
    // Breakout: how far the finger moved, in lights, not yet taken.
    float nudgeX = 0, nudgeY = 0;  // the longest is a ping

    // ---- Saved messages and the PIN (SavedMessages.h) ----
    // Flash must never be written, erased or read with the usual calls while
    // a frame is going out: each stops the flash cache, and with it the LED
    // refill. So reading goes through mapped memory, writing happens on the
    // render task between frames (saveMessages), erasing before the LEDs start.
    struct SavedFlash {
        const esp_partition_t *part = nullptr;
        const uint8_t *data = nullptr;
        uint32_t size = 0;
        bool open() {
            // The data partition of huge_app.csv, unused otherwise and
            // blanked by every upload (tools/blank_saved_messages.py).
            part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
            if (!part || part->address != 0x310000 || part->size != 0xE0000) return false;
            const void *mapped = nullptr;
            spi_flash_mmap_handle_t handle;
            if (esp_partition_mmap(part, 0, part->size, SPI_FLASH_MMAP_DATA, &mapped, &handle) != ESP_OK) return false;
            data = static_cast<const uint8_t *>(mapped);
            size = part->size;
            return true;
        }
        bool write(uint32_t at, const void *bytes, uint32_t n) {
            return esp_partition_write(part, at, bytes, n) == ESP_OK;
        }
        bool erase(uint32_t at, uint32_t n) { return esp_partition_erase_range(part, at, n) == ESP_OK; }
    } savedFlash;
    SavedMessages::Log<SavedFlash> savedLog(savedFlash);  // changed by the render task only
    static_assert(MessageLogic::MAX_WIRE - MessageLogic::MAX_HEAD <= int(SavedMessages::MAX_BODY),
                  "the longest message fits");
    // Under lock: what the pages asked for, waiting for the render task.
    SavedMessages::Typing typing;
    struct ToSave {
        uint32_t time;
        char body[SavedMessages::MAX_BODY + 1];
    };
    constexpr uint8_t kToSave = 4;
    ToSave toSave[kToSave];
    uint8_t toSaveHead = 0, toSaveCount = 0;
    int8_t askedSaving = -1;      // 0 off, 1 on
    bool askedClear = false;
    bool saveFailed = false;      // since the last switch or clearing
    uint32_t clockSec = 0, clockMs = 0;  // the time a page last told us
    SavedMessages::PinGate gate;

    // Under lock.
    void queueToSave(const char *body) {
        if (!savedLog.saving()) return;
        if (toSaveCount == kToSave) {
            saveFailed = true;
            return;
        }
        ToSave &m = toSave[(toSaveHead + toSaveCount++) % kToSave];
        m.time = clockSec ? clockSec + uint32_t(millis() - clockMs) / 1000 : 0;
        SavedMessages::copyBody(m.body, sizeof(m.body), body);
    }

    // The cookie the owner's page sends with every request.
    bool ownerPass(AsyncWebServerRequest *request) {
        if (!request->hasHeader("Cookie")) return false;
        const String &cookies = request->getHeader("Cookie")->value();
        portENTER_CRITICAL(&lock);
        const bool ok = gate.allowed(cookies.c_str(), millis());
        portEXIT_CRITICAL(&lock);
        return ok;
    }

    void copyText(char *dst, size_t size, const char *src) {
        strncpy(dst, src ? src : "", size - 1);
        dst[size - 1] = 0;
    }

    void push(WebRemote::Action a, uint8_t line = 0, uint8_t index = 0, uint32_t serial = 0) {
        portENTER_CRITICAL(&lock);
        if (queueCount < kQueue) {
            queue[(queueHead + queueCount) % kQueue] = {a, line, index, serial};
            ++queueCount;
        }
        portEXIT_CRITICAL(&lock);
    }

    // Back to random play; now = with a new animation at once. Under lock.
    void startShow(bool now) {
        show.show();
        reqSpeed = 100;
        jumpAtRandom = now;
    }

    // Commands are short text: next, prev, remix, go:<card>, random,
    // music:<card>, musicrandom, hold:0|1,
    // spd:25..400, use; only the owner's page: manage, guest, input:N, bri:0..100,
    // save:0|1, clearsaved, pattern:1|2, and how the cube plays by itself (ShowSettings). Every value is clamped here and again where it is
    // used.
    void handleCommand(const char *msg, bool owner) {
        const uint32_t now = millis();
        if (!owner && !strcmp(msg, "use")) {
            // Looking around the list: not idle, but the cube plays on.
            portENTER_CRITICAL(&lock);
            show.guestActive(now);
            portEXIT_CRITICAL(&lock);
            return;
        }
        portENTER_CRITICAL(&lock);
        if (!owner) show.guest(now);
        else if (!strcmp(msg, "guest")) startShow(true);
        else show.manage(now);
        portEXIT_CRITICAL(&lock);
        if (!strncmp(msg, "go:", 3)) {
            const int card = atoi(msg + 3);
            portENTER_CRITICAL(&lock);
            const int total = status.total;
            portEXIT_CRITICAL(&lock);
            if (card >= 1 && card <= total) push(WebRemote::Action::Go, 0, 0, uint32_t(card));
        }
        else if (!strncmp(msg, "music:", 6)) {
            const int card = atoi(msg + 6);
            const char *group, *name, *text;
            if (kMusic && TestDemo::audioCardText(card, group, name, text))
                push(WebRemote::Action::Music, 0, 0, uint32_t(card));
        }
        else if (!strcmp(msg, "musicrandom")) {
            if (kMusic) push(WebRemote::Action::MusicRandom);
        }
        else if (!strcmp(msg, "random")) push(WebRemote::Action::Random);
        else if (!strcmp(msg, "next")) push(WebRemote::Action::Next);
        else if (!strcmp(msg, "prev")) push(WebRemote::Action::Previous);
        else if (!strcmp(msg, "remix")) push(WebRemote::Action::Remix);
        else if (!strncmp(msg, "pick:", 5)) {
            // pick:line:index:serial. Accepted only for a version the page
            // was really offered on the card now playing.
            unsigned line = 0, index = 0;
            unsigned long serial = 0;
            if (sscanf(msg + 5, "%3u:%3u:%10lu", &line, &index, &serial) != 3 ||
                line >= WebRemote::kVariantLines) return;
            unsigned options = 0;
            portENTER_CRITICAL(&lock);
            const Status::Variant &v = status.variants[line];
            if (v.tappable && v.options[0] && serial == status.cardSerial) {
                options = 1;
                for (const char *c = v.options; *c; ++c) options += *c == '|';
            }
            portEXIT_CRITICAL(&lock);
            if (index < options) push(WebRemote::Action::Pick, uint8_t(line), uint8_t(index), uint32_t(serial));
        }
        else if (!strncmp(msg, "look:", 5)) {
            // look:0|1 (shader|color):0|1 (back|on):card number. Quick taps
            // each count, so this checks the card and not the showing.
            unsigned color = 0, on = 0;
            unsigned long step = 0;
            if (sscanf(msg + 5, "%1u:%1u:%5lu", &color, &on, &step) != 3 || color > 1 || on > 1) return;
            portENTER_CRITICAL(&lock);
            const bool offered = status.step == int(step) &&
                (color ? status.colorCount : status.shaderCount) > 1;
            portEXIT_CRITICAL(&lock);
            if (offered) push(WebRemote::Action::Look, uint8_t(color), uint8_t(on), uint32_t(step));
        }
        else if (!strncmp(msg, "hold:", 5)) {
            portENTER_CRITICAL(&lock);
            show.setHold(msg[5] == '1');
            portEXIT_CRITICAL(&lock);
        } else if (owner && !strncmp(msg, "save:", 5)) {
            portENTER_CRITICAL(&lock);
            askedSaving = msg[5] == '1';
            portEXIT_CRITICAL(&lock);
        } else if (owner && !strcmp(msg, "clearsaved")) {
            portENTER_CRITICAL(&lock);
            askedClear = true;
            toSaveCount = 0;
            typing.forget();
            portEXIT_CRITICAL(&lock);
        } else if (owner && !strncmp(msg, "input:", 6)) {
            // What is plugged in. The command board switches and reports back.
            const int input = atoi(msg + 6);
            if (kMusic && input > 0 && input < 8) RemoteInputs::requestInput(CubinaWire::InputId(input));
        } else if (owner && !strncmp(msg, "pattern:", 8)) {
            push(WebRemote::Action::Pattern, 0, msg[8] == '2');
        } else if (owner && !strncmp(msg, "bri:", 4)) {
            const long v = constrain(atol(msg + 4), 0L, 100L);
            portENTER_CRITICAL(&lock);
            reqBrightness = uint8_t(v);
            portEXIT_CRITICAL(&lock);
        } else if (owner) {
            portENTER_CRITICAL(&lock);
            const bool changed = settings.command(msg);
            const ShowSettings set = settings;
            portEXIT_CRITICAL(&lock);
            if (changed) Serial.printf("Show: %s, %u s each, words and icons %u times around; music %s, %u s each\n",
                                       set.inOrder ? "in order" : "random", set.seconds, set.laps,
                                       set.musicInOrder ? "in order" : "random", set.musicSeconds);
        }
        if (!strncmp(msg, "spd:", 4)) {
            const long v = constrain(atol(msg + 4), 25L, 400L);
            portENTER_CRITICAL(&lock);
            reqSpeed = uint16_t(v);
            portEXIT_CRITICAL(&lock);
        }
    }

    // Both pages with animation controls: /ws (owner) and /show (guest).
    void onWsEvent(AsyncWebSocket *socket, AsyncWebSocketClient *, AwsEventType type,
                   void *arg, uint8_t *data, size_t len) {
        if (type == WS_EVT_CONNECT || type == WS_EVT_DISCONNECT) {
            Serial.printf("WebRemote: %s link %s (%u open)\n", socket == &ws ? "owner" : "guest",
                          type == WS_EVT_CONNECT ? "opened" : "closed", unsigned(socket->count()));
        }
        if (type != WS_EVT_DATA) return;
        const AwsFrameInfo *info = static_cast<AwsFrameInfo *>(arg);
        if (!info->final || info->index != 0 || info->len != len ||
            info->opcode != WS_TEXT || len >= 32) return;
        char msg[32];
        memcpy(msg, data, len);
        msg[len] = 0;
        handleCommand(msg, socket == &ws);
    }

    // /pad messages: pad:<bits>:<x>:<y>, play:<number>, exit, use,
    // turn:<axis>:<layer>:<0|1>, shape:<0-9>, keys:... (PianoLogic.h), watch, msg:..., now:..., msgstop,
    // time:<seconds since 1970>, and ping:<page time>, whose answer carries the state the page shows (so
    // this socket never sends anything the page did not ask for).
    void handlePad(AsyncWebSocketClient *client, const char *msg) {
        const uint32_t now = millis();
        const uint32_t id = client->id();
        if (!strncmp(msg, "pad:", 4)) {
            TouchPad::Sample sample;
            if (!TouchPad::parse(msg, sample)) return;
            portENTER_CRITICAL(&lock);
            touch.update(id, sample, now);
            portEXIT_CRITICAL(&lock);
        } else if (!strncmp(msg, "nudge:", 6)) {
            // nudge:<x>:<y> in hundredths of a light, since the last one.
            int x = 0, y = 0;
            if (sscanf(msg + 6, "%d:%d", &x, &y) != 2 || abs(x) > 3200 || abs(y) > 3200) return;
            portENTER_CRITICAL(&lock);
            if (touch.claim(id, now)) {
                nudgeX = constrain(nudgeX + x / 100.0f, -32.0f, 32.0f);
                nudgeY = constrain(nudgeY + y / 100.0f, -32.0f, 32.0f);
                playUsed = true;
            }
            portEXIT_CRITICAL(&lock);
        } else if (!strncmp(msg, "keys:", 5)) {
            PianoLogic::Held held;
            if (!PianoLogic::parse(msg, held)) return;
            portENTER_CRITICAL(&lock);
            if (touch.claim(id, now)) {
                piano.update(held);
                playUsed |= held.any();
            }
            portEXIT_CRITICAL(&lock);
        } else if (!strncmp(msg, "shape:", 6)) {
            const int kind = atoi(msg + 6);
            if (kind < 0 || kind > 9) return;
            portENTER_CRITICAL(&lock);
            if (touch.claim(id, now) && shapeCount < kShapes) {
                shapes[(shapeHead + shapeCount++) % kShapes] = uint8_t(kind);
                playUsed = true;
            }
            portEXIT_CRITICAL(&lock);
        } else if (!strncmp(msg, "msg:", 4) || !strncmp(msg, "now:", 4)) {
            // Checked again by the cube; only the newest one waits, and it
            // ends the one showing.
            portENTER_CRITICAL(&lock);
            if (touch.claim(id, now)) {
                copyText(message, sizeof(message), msg);
                messageStop = false;
                playUsed = true;
                const char *body = savedLog.saving() ? SavedMessages::bodyOf(msg) : nullptr;
                if (!body || !strcmp(body, MessageLogic::STARTER)) {
                    typing.ended(true, queueToSave);  // nothing written, or taken down
                    body = nullptr;
                }
                if (body && msg[0] == 'm') typing.sent(body, now, queueToSave);
                else if (body) typing.typed(body, now, queueToSave);
            }
            portEXIT_CRITICAL(&lock);
        } else if (!strcmp(msg, "watch")) {
            portENTER_CRITICAL(&lock);
            if (touch.claim(id, now)) watchAsked = playUsed = true;
            portEXIT_CRITICAL(&lock);
        } else if (!strncmp(msg, "move:", 5)) {
            const int move = atoi(msg + 5);
            if (move < 0 || move > 63) return;
            portENTER_CRITICAL(&lock);
            if (touch.claim(id, now) && board[0] && moveCount < kMoves) {
                moves[(moveHead + moveCount++) % kMoves] = uint8_t(move);
                playUsed = true;
            }
            portEXIT_CRITICAL(&lock);
        } else if (!strncmp(msg, "msgspeed:", 9)) {
            const int percent = atoi(msg + 9);
            if (percent < 50 || percent > 400) return;
            portENTER_CRITICAL(&lock);
            if (touch.claim(id, now)) {
                messagePercent = uint16_t(percent);
                playUsed = true;
            }
            portEXIT_CRITICAL(&lock);
        } else if (!strcmp(msg, "msgstop")) {
            portENTER_CRITICAL(&lock);
            if (touch.claim(id, now)) {
                messageStop = messageUp;
                playUsed = true;
                message[0] = 0;
                typing.ended(true, queueToSave);
            }
            portEXIT_CRITICAL(&lock);
        } else if (!strncmp(msg, "play:", 5)) {
            const int index = atoi(msg + 5);
            portENTER_CRITICAL(&lock);
            if (index >= firstGame && index < firstGame + gameCount && touch.claim(id, now)) {
                playRequest = index;
                piano.clear();
                show.guest(now);
            }
            portEXIT_CRITICAL(&lock);
        } else if (!strncmp(msg, "turn:", 5)) {
            unsigned axis = 9, layer = 9, dir = 9;
            if (sscanf(msg + 5, "%1u:%1u:%1u", &axis, &layer, &dir) != 3 || axis > 2 || layer > 3 || dir > 1)
                return; // layer 3: the whole cube
            portENTER_CRITICAL(&lock);
            if (touch.claim(id, now) && stickers[0] && turnCount < kTurns) {
                turns[(turnHead + turnCount++) % kTurns] = {uint8_t(axis), uint8_t(layer), int8_t(dir ? 1 : -1)};
                playUsed = true;
            }
            portEXIT_CRITICAL(&lock);
        } else if (!strcmp(msg, "use")) {
            portENTER_CRITICAL(&lock);
            playUsed |= touch.ownedBy(id, now);
            portEXIT_CRITICAL(&lock);
        } else if (!strcmp(msg, "exit")) {
            portENTER_CRITICAL(&lock);
            if (touch.claim(id, now)) {
                touch.release();
                playRequest = 0;
                startShow(false);
                typing.ended(true, queueToSave);
            }
            portEXIT_CRITICAL(&lock);
        } else if (!strncmp(msg, "time:", 5)) {
            // Seconds since 1970, for the saved messages.
            const uint32_t sec = strtoul(msg + 5, nullptr, 10);
            if (sec < 1700000000UL) return;
            portENTER_CRITICAL(&lock);
            clockSec = sec;
            clockMs = now;
            portEXIT_CRITICAL(&lock);
        } else if (!strncmp(msg, "ping:", 5)) {
            const unsigned long stamp = strtoul(msg + 5, nullptr, 10);
            portENTER_CRITICAL(&lock);
            const bool mine = touch.ownedBy(id, now), busy = touch.owned(now) && !mine;
            const int index = playIndex, first = firstGame, games = gameCount;
            const bool paused = playPaused;
            const int waiting = turnCount + turning;
            const bool msgUp = messageUp;
            const int loop = mine ? sounds.current() : 0;
            char cube[55];
            memcpy(cube, stickers, sizeof(cube));
            char tiles[WebRemote::kMaxBoard + 1];
            memcpy(tiles, board, sizeof(tiles));
            portEXIT_CRITICAL(&lock);
            char buf[640];
            int n = snprintf(buf, sizeof(buf),
                "{\"t\":%lu,\"game\":%d,\"paused\":%d,\"mine\":%d,\"busy\":%d,\"first\":%d,"
                "\"burn\":%d,\"turns\":%d,\"cube\":\"%s\","
                "\"w\":%d,\"d\":%d,\"h\":%d,\"msg\":%d,\"loop\":%d,\"snd\":%lu,\"board\":\"%s\",\"games\":\"",
                stamp, index, paused, mine, busy, first, kBurn, waiting, cube,
                RNDR_X, RNDR_Y, RNDR_Z, msgUp, loop, (unsigned long)soundPack, tiles);
            // Names are set once at boot and never contain quotes.
            for (int i = 0; i < games && n < int(sizeof(buf)) - 40; ++i) {
                n += snprintf(buf + n, sizeof(buf) - n, "%s%.24s", i ? "|" : "", gameNames[i]);
            }
            n += snprintf(buf + n, sizeof(buf) - n, "\"}");
            client->text(buf, size_t(n));
        }
    }

    void onPadEvent(AsyncWebSocket *, AsyncWebSocketClient *client, AwsEventType type,
                    void *arg, uint8_t *data, size_t len) {
        if (type == WS_EVT_CONNECT) {
            client->client()->setNoDelay(true);
            Serial.printf("WebRemote: game pad %u opened\n", unsigned(client->id()));
        } else if (type == WS_EVT_DISCONNECT) {
            portENTER_CRITICAL(&lock);
            if (touch.ownedBy(client->id(), millis())) typing.ended(false, queueToSave);
            if (touch.ownedBy(client->id(), millis())) piano.clear();
            touch.drop(client->id());
            portEXIT_CRITICAL(&lock);
            Serial.printf("WebRemote: game pad %u closed\n", unsigned(client->id()));
        }
        if (type != WS_EVT_DATA) return;
        const AwsFrameInfo *info = static_cast<AwsFrameInfo *>(arg);
        if (!info->final || info->index != 0 || info->len != len ||
            info->opcode != WS_TEXT || len > kMaxMessage) return;
        char msg[kMaxMessage + 1];
        memcpy(msg, data, len);
        msg[len] = 0;
        handlePad(client, msg);
    }

    // JSON string body with quotes and backslashes escaped.
    size_t putString(char *out, size_t room, const char *s) {
        size_t n = 0;
        if (n < room) out[n++] = '"';
        for (; *s && n + 3 < room; ++s) {
            const char c = *s;
            if (c == '"' || c == '\\') out[n++] = '\\';
            out[n++] = (uint8_t(c) < 0x20) ? ' ' : c;
        }
        if (n < room) out[n++] = '"';
        return n;
    }

    size_t buildStatus(char *buf, size_t size) {
        Status s;
        bool hold;
        uint8_t bri;
        uint16_t spd;
        ShowMode::Mode mode;
        ShowSettings set;
        portENTER_CRITICAL(&lock);
        set = settings;
        s = status;
        hold = show.held();
        mode = show.mode();
        bri = reqBrightness;
        spd = reqSpeed;
        portEXIT_CRITICAL(&lock);

        const uint32_t now = millis();
        const uint32_t elapsed = now - s.cardStartMs;
        const int32_t leftMs = s.cardDurationMs > elapsed ? int32_t(s.cardDurationMs - elapsed) : 0;

        size_t n = 0;
        auto lit = [&](const char *t) { n += snprintf(buf + n, size - n, "%s", t); };
        auto str = [&](const char *key, const char *v) {
            n += snprintf(buf + n, size - n, "\"%s\":", key);
            n += putString(buf + n, size - n, v);
            lit(",");
        };
        lit("{");
        str("name", s.name);
        str("shader", s.shader);
        str("color", s.color);
        str("speed", s.speed);
        str("speedConst", s.speedConstant);
        str("detail", s.detail);
        lit("\"variants\":[");
        bool first = true;
        for (const auto &v : s.variants) {
            if (!v.options[0]) continue;
            if (!first) lit(",");
            first = false;
            lit("{");
            str("label", v.label);
            n += snprintf(buf + n, size - n, "\"line\":%d,", int(&v - s.variants));
            str("options", v.options);
            n += snprintf(buf + n, size - n, "\"sel\":%d,\"tap\":%d}", v.selected, v.tappable);
        }
        lit("],");
        n += snprintf(buf + n, size - n,
            "\"sp\":%d,\"sn\":%d,\"cp\":%d,\"cn\":%d,"
            "\"step\":%d,\"total\":%d,\"left\":%ld,\"dur\":%lu,\"serial\":%lu,"
            "\"held\":%d,\"holdReq\":%d,\"ambient\":%d,\"mode\":%d,\"strip\":\"%s\","
            "\"music\":%u,\"heard\":%u,\"bpm\":%u,\"inp\":%u,\"ask\":%u,\"meas\":%d,\"remix\":%d,"
            "\"ceil\":%u,\"briSet\":%u,\"briApplied\":%u,\"briPct\":%u,"
            "\"ord\":%d,\"secs\":%u,\"secs0\":%u,\"laps\":%u,\"laps0\":%u,"
            "\"mord\":%d,\"msecs\":%u,\"msecs0\":%u,\"pat\":%u,"
            "\"supply\":\"" CUBINA_SUPPLY_TEXT "\",\"lit\":%.1f,\"dark\":%.1f,\"spd\":%u,"
            "\"fps\":%.1f,\"gap\":%u,\"heap\":%u,\"heapMin\":%u,\"heapBlock\":%u,\"clients\":%u}",
            s.shaderPos, s.shaderCount, s.colorPos, s.colorCount,
            s.step, s.total, long(leftMs), (unsigned long)s.cardDurationMs,
            (unsigned long)s.cardSerial, s.held, hold, s.ambient, int(mode), s.strip,
            s.musicCard, unsigned(s.heard), s.bpm, s.input, s.askedInput, s.inputMeasured, s.remix,
            s.ceiling, s.setBrightness, s.appliedBrightness, bri,
            set.inOrder, set.seconds, unsigned(ShowSettings::SECONDS), set.laps, unsigned(ShowSettings::LAPS),
            set.musicInOrder, set.musicSeconds, unsigned(ShowSettings::MUSIC_SECONDS), s.pattern,
            s.litAmps, s.darkAmps, spd, s.fps10 / 10.0f, unsigned(s.gapMs),
            unsigned(ESP.getFreeHeap()), unsigned(ESP.getMinFreeHeap()),
            unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)),
            unsigned(ws.count()));
        return n < size ? n : size - 1;
    }

    // Out of memory must not restart the cube (a page's unsent data used up the
    // heap, one status message could not be allocated, and the board rebooted
    // in the middle of a game; crash record decoded). Wi-Fi frees its buffers
    // within moments, so C++ allocations wait for that, up to 2 s, before
    // giving up as they did before.
    void waitForMemory() {
        static uint32_t since = 0, last = 0;
        const uint32_t now = millis();
        if (!since || uint32_t(now - last) > 500) since = now;
        last = now;
        if (uint32_t(now - since) > 2000) throw std::bad_alloc();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    // Below this, status messages are skipped: they are only for show.
    constexpr uint32_t kStatusHeap = 40000;

    // What the game wants heard, to the player's page at once. Other pages
    // stay quiet.
    void sendSounds() {
        char text[SoundQueue::TEXT];
        portENTER_CRITICAL(&lock);
        const bool any = sounds.take(text, sizeof(text)), owned = touch.owned(millis());
        const uint32_t player = touch.player();
        portEXIT_CRITICAL(&lock);
        if (any && owned && soundPack && ESP.getFreeHeap() >= kStatusHeap && padWs.availableForWrite(player))
            padWs.text(player, text);
    }

    // Core 0: captive DNS, sounds, status four times a second, socket cleanup.
    void statusTask(void *) {
        static char buf[2460];
        uint32_t lastSend = 0;
        for (;;) {
            dns.processNextRequest();
            sendSounds();
            const uint32_t now = millis();
            if (uint32_t(now - lastSend) >= 250) {
                lastSend = now;
                ws.cleanupClients(3);
                padWs.cleanupClients(3);
                guestWs.cleanupClients(3);
                if ((ws.count() || guestWs.count()) && ESP.getFreeHeap() >= kStatusHeap) {
                    size_t n = buildStatus(buf, sizeof(buf));
                    if (guestWs.count() && guestWs.availableForWriteAll()) guestWs.textAll(buf, n);
                    // Only the owner hears about the saved messages.
                    if (n && buf[n - 1] == '}' && n + 80 < sizeof(buf)) {
                        portENTER_CRITICAL(&lock);
                        const bool failed = saveFailed;
                        portEXIT_CRITICAL(&lock);
                        n += snprintf(buf + n - 1, sizeof(buf) - n + 1,
                                      ",\"saved\":{\"ok\":%d,\"on\":%d,\"n\":%u,\"full\":%d,\"failed\":%d}}",
                                      savedLog.ready(), savedLog.saving(), unsigned(savedLog.count()),
                                      savedLog.full(), failed) - 1;
                    }
                    if (ws.count() && ws.availableForWriteAll()) ws.textAll(buf, n);
                }
                // An owner's page never outlives the last pass.
                portENTER_CRITICAL(&lock);
                const bool pass = gate.anyLeft(now);
                portEXIT_CRITICAL(&lock);
                if (!pass && ws.count()) ws.closeAll();
            }
            // With a page open: memory and links, for finding a slow leak.
            static uint32_t lastLog = 0;
            if ((ws.count() || padWs.count() || guestWs.count()) && uint32_t(now - lastLog) >= 5000) {
                lastLog = now;
                Serial.printf("WebRemote: heap=%u min=%u control=%u pads=%u\n",
                              unsigned(ESP.getFreeHeap()), unsigned(ESP.getMinFreeHeap()),
                              unsigned(ws.count()), unsigned(padWs.count()));
            }
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }

    const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>Cubina</title>
<style>
body{margin:0;background:#0b0b0f;color:#e8e8ee;font:16px -apple-system,system-ui,sans-serif}
main{max-width:520px;margin:0 auto;padding:14px}
h1{font-size:24px;margin:4px 0 2px}
.sub{color:#9a9aa8;font-size:14px;margin:2px 0}
.big{font-size:36px;font-variant-numeric:tabular-nums;margin:8px 0}
.row{display:flex;gap:10px;margin:10px 0}
button{flex:1;font-size:20px;padding:18px 0;border:0;border-radius:12px;background:#24243a;color:#fff}
button:active{background:#3b3b60}button:disabled{opacity:.35}
#hold{font-size:17px}#hold.on{background:#3d5afe}
.card{background:#16161f;border-radius:12px;padding:12px;margin:12px 0}
label{display:flex;justify-content:space-between;font-size:15px;color:#c8c8d4}
input[type=range]{width:100%;height:36px}
.mono{font:13px ui-monospace,Menlo,monospace;color:#b8b8c8;white-space:pre-wrap}
.look{display:flex;align-items:center;gap:10px;margin:6px 0;color:#c8c8d4;font-size:15px}
.look span{flex:1}.look button{flex:0 0 52px;font-size:18px;padding:11px 0}
#vars div{font-size:15px;color:#85859a;margin:5px 0}#vars b{color:#fff}
#vars button{flex:none;font-size:15px;padding:9px 12px;margin:4px 6px 2px 0;border-radius:9px;color:#b8b8c8}
#vars button.on{background:#3d5afe;color:#fff;font-weight:700}
.top{display:flex;flex-wrap:wrap;gap:8px;margin:22px 0 8px}
:is(#list,#mlist){margin:8px 0}:is(#list,#mlist) h2{font-size:14px;color:#9a9aa8;margin:14px 0 4px}
:is(#list,#mlist) button{display:block;width:100%;text-align:left;font-size:17px;padding:11px 14px;margin:4px 0;border-radius:9px}
:is(#list,#mlist) b{display:inline-block;width:34px;color:#9a9aa8;font-weight:400}:is(#list,#mlist) button.on{background:#3d5afe}:is(#list,#mlist) button.on b{color:#fff}
[hidden]{display:none!important}
#msglist div{padding:7px 0;border-top:1px solid #2a2a38;overflow-wrap:anywhere}#msglist small{display:block;color:#9a9aa8}
#msgsave.on{background:#3d5afe}
#conn{position:fixed;top:8px;right:10px;font-size:12px;color:#888}
#conn.bad{color:#f55}
textarea{width:100%;height:110px;background:#0b0b0f;color:#ddd;border:1px solid #333;border-radius:8px;font:12px ui-monospace,Menlo,monospace}
.grid{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin:10px 0}
.two{grid-template-columns:1fr 1fr}.grid .on,.row .on,.top .on{background:#3d5afe}
.small{flex:0 0 auto;font-size:15px;padding:10px 14px}
</style></head><body><main>
<div id="conn">connecting…</div>
<div class="top"><button class="small" id="all">All animations</button><button class="small" id="mall" hidden>All music animations</button><button class="small" id="cont" hidden></button><button class="small" id="guest">Back to guest mode</button></div>
<div class="sub" id="mode"></div>
<div id="list" hidden></div>
<div id="mlist" hidden></div>
<h1 id="name">—</h1>
<div class="sub" id="step"></div>
<div class="sub" id="fps"></div>
<div class="look"><button id="s0">◀</button><span id="shader"></span><button id="s1">▶</button></div>
<div class="look"><button id="c0">◀</button><span id="color"></span><button id="c1">▶</button></div>
<div class="sub" id="detail"></div>
<div id="vars"></div>
<div class="big" id="left">—</div>
<div class="row"><button id="prev">◀ Prev</button><button id="hold">Auto-play</button><button id="next">Next ▶</button></div>
<div class="row"><button id="remix">Remix</button></div>
<div class="sub">Remix: next version of this animation, new random choices. Or tap a version above.</div>
<div class="card">
<label><span>Test pattern, for photos</span><span></span></label>
<div class="row"><button class="small" id="pat1">All colors, still</button><button class="small" id="pat2">Sequence</button></div>
<div class="sub">All colors: the full cube, 16 sheets of color, as when it starts. Sequence: that, then one sheet at a time, repeating. Next goes back to the animations.</div>
</div>
<div class="card" id="aplay">
<label><span>Animations: how they play by themselves</span><span></span></label>
<div class="sub" id="usualn"></div>
<div class="grid two" id="order"></div>
<div class="sub" id="ordern"></div>
<div class="sub">Each animation, in seconds</div>
<div class="grid" id="secs"></div>
<div class="sub">Words and icons, times around the cube</div>
<div class="grid" id="laps"></div>
<div class="sub" id="shown"></div>
<div class="row"><button class="small" id="start"></button><button class="small" id="usual">Back to the default</button></div>
</div>
<div class="card" id="mplay" hidden>
<label><span>Music animations: how they play by themselves</span><span></span></label>
<div class="sub" id="musualn"></div>
<div class="grid two" id="morder"></div>
<div class="sub" id="mordern"></div>
<div class="sub">Each music animation, in seconds</div>
<div class="grid" id="msecs"></div>
<div class="sub" id="mshown"></div>
<div class="row"><button class="small" id="mstart"></button><button class="small" id="musual">Back to the default</button></div>
<div class="sub">To start from another one: All music animations, at the top of the page.</div>
</div>
<div class="card" id="sound" hidden>
<label><span>What is plugged in?</span><span id="heard"></span></label>
<div class="grid two" id="inputs"></div>
<div class="sub" id="inputnote"></div>
</div>
<div class="card">
<label><span>Speed</span><span id="spdv"></span></label>
<div class="sub" id="nospeed" hidden>Music animations follow the music. Speed only changes the other animations.</div>
<div id="speeds">
<input type="range" id="spd" min="25" max="400" step="5" value="100">
<div class="grid">
<button class="small" id="s100">100%</button>
<button class="small" id="s125">125%</button>
<button class="small" id="s150">150%</button>
<button class="small" id="s200">200%</button>
<button class="small" id="s250">250%</button>
<button class="small" id="s300">300%</button>
<button class="small" id="s400">400%</button>
</div>
<div class="sub" id="native"></div>
<div class="mono" id="tune"></div>
</div>
</div>
<div class="card">
<label><span>Brightness</span><span id="briv"></span></label>
<input type="range" id="bri" min="0" max="100" value="100">
<div class="sub" id="brin"></div>
<div class="row"><button class="small" id="b50">50%</button><button class="small" id="b100">100%</button></div>
<div class="sub" id="amps"></div>
</div>
<div class="row"><button id="save">Save brightness + speed</button></div>
<div class="card">
<label><span>Saved animation settings</span><span></span></label>
<textarea id="saved" readonly></textarea>
<div class="row"><button class="small" id="copy">Copy</button><button class="small" id="clear">Clear</button></div>
</div>
<div class="card">
<label><span>Messages people send</span><span id="msgn"></span></label>
<div class="row"><button class="small" id="msgsave">…</button><button class="small" id="msgview">Read</button></div>
<div class="sub" id="msgnote"></div>
<div id="msgbox" hidden><div id="msglist"></div>
<div class="row"><button class="small" id="msgmore">Show more</button></div>
<div class="row"><button class="small" id="msgfile">Download</button><button class="small" id="msgclear">Delete all</button></div></div>
</div>
<div class="row"><button class="small" id="lock">Lock this page</button></div>
<div class="sub" id="heap"></div>
</main><script src="/names.js"></script><script>
let opened=false,cards=null,seenStep=0,varKey='',ws,st={},lastSend=0;const drag={bri:0,spd:0};
const $=id=>document.getElementById(id);
function connect(){
 ws=new WebSocket('ws://'+location.host+'/ws');
 ws.onopen=()=>{check();if(!opened){opened=true;send('manage')}$('conn').textContent='live';$('conn').className=''};
 ws.onclose=()=>{$('conn').textContent='reconnecting…';$('conn').className='bad';setTimeout(connect,1000);
  // The pass may have run out: the page then asks for the PIN again.
  fetch('/pass',{cache:'no-store'}).then(r=>{if(r.status==401)location.reload()}).catch(()=>{})};
 ws.onmessage=e=>{st=JSON.parse(e.data);show()};
}
function send(m){if(ws&&ws.readyState==1)ws.send(m)}
function scaled(s,p){
 let m=s.match(/^Spd:\s*(\d+)/);
 if(m){const v=Math.round(m[1]*p/100);return{now:'Spd '+m[1],at:'Spd '+Math.min(255,v)+(v>255?' (max 255)':'')}}
 m=s.match(/^([\d.]+)\s*ms$/);
 if(m)return{now:m[1]+' ms/step',at:Math.max(1,Math.round(m[1]*100/p))+' ms/step'};
 m=s.match(/^([\d.]+)\s*(RPS|RPM|step|phase|vel|x)$/);
 if(m)return{now:(+m[1]).toFixed(2)+' '+m[2],at:(m[1]*p/100).toFixed(3)+' '+m[2]};
 return null;
}
function show(){
 $('name').textContent=paint(st.name);
 $('step').textContent=st.ambient?('Animation '+st.step+' / '+st.total):st.music&&songs?'Music: '+(songs[st.music-1]||[])[1]:st.pat?'For photos':'Not playing animations';
 // Under about 20 a second, motion looks jerky.
 $('fps').textContent=st.fps?Math.round(st.fps)+' frames a second · longest gap '+st.gap+' ms':'';
 $('fps').style.color=st.fps&&st.fps<20?'#f55':'';
 $('mode').textContent=st.mode==2?'':'Guest mode: '+(st.mode?'someone is using the guest page.':'random play.')+' Tap anything to take over.';
 review();messages();sound();plays();modes();
 [1,2].forEach(n=>$('pat'+n).className='small'+(st.pat==n?' on':''));
 look('s','shader',st.music?'':'Paintbrush: '+paint(st.shader,st.color),st.sp,st.sn);
 look('c','color',st.music?'':'Color: '+st.color,st.cp,st.cn);$('remix').disabled=!!st.music&&!st.remix;
 $('detail').textContent=st.detail;
 const key=JSON.stringify([st.serial,st.variants]);
 if(key!=varKey){varKey=key;showVariants()}
 $('left').textContent=st.held?'Stays on this one until you press Next':!st.dur?'Next one after '+st.laps+' times around':('Next one in '+Math.ceil(st.left/1000)+' s');
 $('left').className=st.held?'sub':'big';
 $('hold').className=st.holdReq?'':'on';
 $('hold').textContent='Auto-play '+(st.holdReq?'Off':'On');
 if(!drag.bri)$('bri').value=st.briPct;
 if(!drag.spd)$('spd').value=st.spd;
 $('briv').textContent=$('bri').value+'%';
 let b='Setting '+st.briSet+'/255 (ceiling '+st.ceil+'/255)';
 if(st.briApplied<st.briSet)b+=' · power cap trims this frame to '+st.briApplied+'/255';
 $('brin').textContent=b;
 $('amps').textContent='Estimated ('+st.supply+'): '+st.lit.toFixed(1)+' A lit + '+st.dark.toFixed(1)+' A dark = '+(st.lit+st.dark).toFixed(1)+' A';
 const p=+$('spd').value;
 $('spdv').textContent=p+'%';
 const sc=scaled(st.speed||'',p);
 $('native').textContent='Card speed: '+(sc?(sc.now+' → '+sc.at+' at '+p+'%'):(st.speed||'N/A')+' (no step speed; % still scales its clock)');
 $('tune').textContent=st.speedConst?('In code: '+st.speedConst+(sc?'\nNew value for '+p+'%: '+sc.at:'')):'';
 $('heap').textContent='Heap '+(st.heap/1024).toFixed(0)+' KB free, min '+(st.heapMin/1024).toFixed(0)+' KB, block '+(st.heapBlock/1024).toFixed(0)+' KB · '+st.clients+' phone(s)';
}
function look(k,id,text,pos,n){
 $(id).textContent=text+(n>1?(pos>=0?' · '+(pos+1)+' of '+n:' · '+n+' to step through'):'');
 for(const b of [$(k+'0'),$(k+'1')])b.style.display=n>1?'':'none';
}
function showVariants(){
 const box=$('vars'),serial=st.serial;box.textContent='';
 for(const v of st.variants||[]){
  const d=document.createElement('div');d.append(v.label+': ');
  v.options.split('|').forEach((o,i)=>{
   if(v.label=='Paintbrush')o=o.replace(/^(.*?)( \d+%)$/,(_,n,p)=>paint(n,'any')+p);
   else if(v.label=='Textures'||/ \+ /.test(o))o=paint(o);
   if(v.tap){
    const b=document.createElement('button');b.textContent=o;b.className=i==v.sel?'on':'';
    b.onclick=()=>send('pick:'+v.line+':'+i+':'+serial);d.append(b);return;
   }
   if(i)d.append(' · ');
   if(i==v.sel){const b=document.createElement('b');b.textContent=o;d.append(b)}else d.append(o);
  });
  box.append(d);
 }
}
function slider(id,cmd){
 const el=$(id);
 el.addEventListener('input',()=>{drag[id]=1;const t=Date.now();if(t-lastSend>120){lastSend=t;send(cmd+el.value)}show()});
 el.addEventListener('change',()=>{send(cmd+el.value);setTimeout(()=>drag[id]=0,600)});
}
slider('bri','bri:');slider('spd','spd:');
// Every animation by number, in the order Next follows. The page remembers
// the last one looked at, for going on with a review another day.
const getCards=()=>fetch('/cards.json',{cache:'no-store'}).then(r=>r.json());
// The two cubes share a Wi-Fi name and address but not the list: on a new link,
// start over if it changed.
function check(){if(cards)getCards().then(c=>{if(''+c!=''+cards)location.reload()}).catch(()=>{})}
getCards().then(c=>{cards=c;const box=$('list');let g='';
 c.forEach(([group,name],i)=>{if(group!=g){g=group;const h=document.createElement('h2');h.textContent=g;box.append(h)}
  const b=document.createElement('button'),n=document.createElement('b');n.textContent=i+1;b.append(n,name);b.onclick=()=>{go(i+1);$('list').hidden=true;scrollTo(0,0)};box.append(b)});show()});
// Asked again if it did not arrive: without it the music group stays hidden.
let songs=null;const getSongs=()=>fetch('/music.json',{cache:'no-store'}).then(r=>r.json()).then(c=>{songs=c}).catch(()=>setTimeout(getSongs,2000));getSongs();
// The cube cannot tell what is plugged in, so the owner says. The sound board
// switches and reports what it uses: only that lights a button.
const INPUTS=['','Bluetooth','Mac cable','DFPlayer','Microphone'];let want=0,wantAt=0;
INPUTS.forEach((n,i)=>{if(!i)return;const b=document.createElement('button');b.className='small';b.textContent=n;b.onclick=()=>{want=i;wantAt=Date.now();send('input:'+i);sound()};$('inputs').append(b)});
function sound(){
 const link=st.heard>0,waiting=st.ask||Date.now()-wantAt<1000;
 [...$('inputs').children].forEach((b,i)=>{b.className='small'+(link&&st.inp==i+1?' on':'');b.disabled=!link});
 if(link&&st.inp==want||Date.now()-wantAt>15000)want=0;
 $('heard').textContent=!st.music||!link?'':st.heard==1?'Listening…':st.heard==2?'Hears silence':'Hears music, '+st.bpm+' a minute';
 $('inputnote').textContent=!link?'The sound board does not answer. Check its power and cable.':
  want&&waiting?'Switching to '+INPUTS[want]+'…':want?'The sound board did not switch. Try again.':
  !INPUTS[st.inp]?'Another sound profile is in use, chosen over USB.':
  'The cube cannot tell by itself.'+(st.meas?'':' '+INPUTS[st.inp]+' has not been measured yet, so it uses standard values.')}
function go(n){send('go:'+n)}
// One set of controls at a time, animations or music (owner, 2027-01-01): that
// of what the cube plays, until a list button at the top asks for the other.
let view=0,was=-1;
function modes(){
 const has=!!songs&&songs.length>0,now=st.music?1:st.ambient?0:was;
 if(now!=was){was=now;view=now}
 const m=has&&view==1;
 $('mall').hidden=!has;$('all').className='small'+(has&&!m?' on':'');$('mall').className='small'+(m?' on':'');
 $('aplay').hidden=m;$('mplay').hidden=$('sound').hidden=!m;
 $('speeds').hidden=$('spdv').hidden=m;$('nospeed').hidden=!m;
 if(m)$('cont').hidden=true;
}
// How the cube plays by itself: kept until it is switched off.
function choices(box,cmd,list){list.forEach(([v,t])=>{const b=document.createElement('button');b.className='small';b.textContent=t;b.value=v;b.onclick=()=>send(cmd+v);$(box).append(b)})}
choices('order','order:',[[0,'Random'],[1,'In order']]);
choices('secs','secs:',[10,15,20,30,45,60,90,120].map(v=>[v,v]));
choices('laps','laps:',[1,2,3,4].map(v=>[v,v]));
choices('morder','morder:',[[0,'Random'],[1,'In order']]);
choices('msecs','msecs:',[10,15,20,30,45,60,90,120].map(v=>[v,v]));
function plays(){
 // The default is marked on its button too.
 const mark=(box,v,usual)=>[...$(box).children].forEach(b=>{b.className='small'+(b.value==v?' on':'');if(b.value==usual&&!b.firstElementChild){const d=document.createElement('div');d.style.fontSize='11px';d.textContent='default';b.append(d)}});
 mark('order',st.ord,0);mark('secs',st.secs,st.secs0);mark('laps',st.laps,st.laps0);
 $('usualn').textContent='Default: random, '+st.secs0+' seconds each, words and icons '+st.laps0+' times around.';
 $('ordern').textContent=st.ord?'The list from top to bottom, starting from this one: all 9 Boxes and every version of each shape.':'Every animation, a few of them twice, and all 9 Boxes, in a new order each round. Words and icons come after them.';
 const note=(id,out,usual)=>{$(id).disabled=usual;$(out).textContent=(usual?'Now: the default. ':'Changed until the cube is switched off, then the default again. ')+'A new time starts with the next animation.'};
 note('usual','shown',!st.ord&&st.secs==st.secs0&&st.laps==st.laps0);
 $('start').textContent=st.ord?'Start from the first':'Start playing';
 [...$('mlist').querySelectorAll('button')].forEach((b,i)=>b.className=i+1==st.music?'on':'');
 mark('morder',st.mord,0);mark('msecs',st.msecs,st.msecs0);
 $('musualn').textContent='Default: random, '+st.msecs0+' seconds each.';
 $('mordern').textContent=st.mord?'The Music app\'s list from top to bottom, each one once.':'Every music animation once, in a new order each round.';
 note('musual','mshown',!st.mord&&st.msecs==st.msecs0);
 $('mstart').textContent=st.mord?'Start from the first':'Start playing'}
$('usual').onclick=()=>send('usual');$('musual').onclick=()=>send('musual');
// One tap for a demo: it starts, with Auto-play on.
const begin=m=>{send(m);send('hold:0');scrollTo(0,0)};
$('start').onclick=()=>begin(st.ord?'go:1':'random');
$('mstart').onclick=()=>begin(st.mord?'music:1':'musicrandom');
$('mall').onclick=()=>{view=1;modes();const l=$('mlist');l.hidden=!l.hidden;$('list').hidden=true;if(l.hidden||l.firstChild)return;let g='';
 (songs||[]).forEach(([group,name],i)=>{if(group!=g){g=group;const h=document.createElement('h2');h.textContent=g;l.append(h)}
  const b=document.createElement('button'),n=document.createElement('b');n.textContent=i+1;b.append(n,name);b.onclick=()=>{send('music:'+(i+1));l.hidden=true;scrollTo(0,0)};l.append(b)})};
const lastCard=()=>localStorage.getItem('cubinaLast')||'';
function review(){
 if(!cards||!st.ambient)return;
 const at=cards[st.step-1],n=cards.findIndex(c=>c[1]==lastCard())+1;
 // Only once something was chosen here: opening the page is not a review.
 if(st.mode==2){if(seenStep&&seenStep!=st.step&&at)localStorage.setItem('cubinaLast',at[1]);seenStep=st.step}else seenStep=0;
 $('cont').hidden=!n||n==st.step;$('cont').textContent='Continue from '+n+' · '+(n?cards[n-1][1]:'');$('cont').onclick=()=>go(n);
 if(!$('list').hidden)[...$('list').querySelectorAll('button')].forEach((b,i)=>b.className=i+1==st.step?'on':'');
}
$('all').onclick=()=>{view=0;show();const l=$('list');l.hidden=!l.hidden;$('mlist').hidden=true;if(!l.hidden){review();const b=l.querySelector('.on');if(b)b.scrollIntoView({block:'center'})}};
[1,2].forEach(n=>{$('pat'+n).onclick=()=>send('pattern:'+n)});
$('guest').onclick=()=>{send('guest');setTimeout(()=>location.href='/',300)};
{let t=0;addEventListener('pointerdown',()=>{if(Date.now()-t>10000){t=Date.now();send('use')}})}
$('next').onclick=()=>send('next');$('prev').onclick=()=>send('prev');
$('remix').onclick=()=>send('remix');
['s','c'].forEach((k,c)=>[0,1].forEach(on=>{$(k+on).onclick=()=>send('look:'+c+':'+on+':'+st.step)}));
$('hold').onclick=()=>send('hold:'+(st.holdReq?0:1));
[50,100].forEach(p=>{$('b'+p).onclick=()=>{$('bri').value=p;$('briv').textContent=p+'%';send('bri:'+p)}});
[100,125,150,200,250,300,400].forEach(p=>{$('s'+p).onclick=()=>{st.spd=p;show();send('spd:'+p)}});
// Messages people sent: the cube has them oldest first, a line each, after a
// line of picture names.
let msgs=[],shown=0;
const when=t=>t?new Date(t*1000).toLocaleString([],{weekday:'short',month:'short',day:'numeric',hour:'numeric',minute:'2-digit'}):'time unknown';
function messages(){const m=st.saved;if(!m)return;
 $('msgn').textContent=m.n+' of 3000';
 $('msgsave').textContent='Saving '+(m.on?'On':'Off');$('msgsave').className='small'+(m.on?' on':'');$('msgsave').disabled=!m.ok;
 $('msgnote').textContent=!m.ok?'Saving is not available: the storage did not start.':
  m.full?'Full: new messages are not saved. Download, delete all, then switch the cube off and on.':
  m.failed?'At least one message could not be saved.':'Flashing the cube deletes them all, so download first.'}
function more(){for(const [t,x] of msgs.slice(shown,shown+100)){const d=document.createElement('div'),s=document.createElement('small');s.textContent=when(t);d.append(s,x);$('msglist').append(d)}
 shown=Math.min(shown+100,msgs.length);$('msgmore').hidden=shown>=msgs.length}
function fetchMessages(){return fetch('/saved',{cache:'no-store'}).then(r=>{if(!r.ok)throw 0;return r.text()}).then(text=>{
 const lines=text.split('\n'),pics=lines.shift().split('|');
 msgs=lines.filter(l=>l).map(l=>{const i=l.indexOf('\t');return[+l.slice(0,i),l.slice(i+1).replace(/`C?[RL]?(\d+)`/g,(_,k)=>'['+(pics[k]||'picture')+']')]}).reverse();
 $('msglist').textContent=msgs.length?'':'Nothing saved.';shown=0;more()})}
const failed=()=>{$('msglist').textContent='Could not read them. Try again.'};
$('msgsave').onclick=()=>send('save:'+(st.saved&&st.saved.on?0:1));
$('msgview').onclick=()=>{const b=$('msgbox');b.hidden=!b.hidden;$('msgview').textContent=b.hidden?'Read':'Close';if(!b.hidden){$('msglist').textContent='Reading…';fetchMessages().catch(failed)}};
$('msgmore').onclick=more;
$('msgfile').onclick=()=>fetchMessages().then(()=>{const a=document.createElement('a');
 a.href=URL.createObjectURL(new Blob([msgs.map(([t,x])=>when(t)+'\t'+x+'\n').join('')],{type:'text/plain'}));a.download='cubina-messages.txt';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),60000)}).catch(failed);
$('msgclear').onclick=()=>{if(confirm('Delete all saved messages? This cannot be undone.')){send('clearsaved');msgs=[];shown=0;$('msglist').textContent='Deleted.';$('msgmore').hidden=true}};
$('lock').onclick=()=>fetch('/lock',{method:'POST'}).finally(()=>location.href='/');
function loadSaved(){$('saved').value=localStorage.getItem('cubinaSpeeds')||''}
function cardLabel(){
 const picks=(st.variants||[]).filter(v=>v.sel>=0).map(v=>v.options.split('|')[v.sel].replace(/ \d+%$/,'')).filter(p=>!st.name.includes(p));
 return st.name+(picks.length?' ['+picks.join(', ')+']':'');
}
function addSaved(line){localStorage.setItem('cubinaSpeeds',(localStorage.getItem('cubinaSpeeds')||'')+line+'\n');loadSaved()}
$('save').onclick=()=>{
 const b=+$('bri').value,n=Math.round(b*st.ceil/100),p=+$('spd').value,sc=scaled(st.speed||'',p);
 addSaved(cardLabel()+' | brightness '+b+'% = '+n+'/'+st.ceil+' | speed '+p+'% | '+(st.speedConst||'no constant')+' | '+(sc?sc.now+' -> '+sc.at:(st.speed||'N/A')));
};
$('copy').onclick=()=>{const t=$('saved');t.removeAttribute('readonly');t.select();document.execCommand('copy');t.setAttribute('readonly','')};
$('clear').onclick=()=>{if(confirm('Clear saved animation settings?')){localStorage.removeItem('cubinaSpeeds');loadSaved()}};
loadSaved();connect();
</script></body></html>)HTML";

    // USB-serial diagnostics (desktop; the BurnCube's serial is unusable).
    void logRequest(const char *what, AsyncWebServerRequest *request) {
        Serial.printf("WebRemote: %s %s http://%s%s from %s\n", what, request->methodToString(),
                      request->host().c_str(), request->url().c_str(),
                      request->client()->remoteIP().toString().c_str());
    }

    // A list of animations: [[group, name, sentence], ...] in viewing order.
    // Written a card at a time, so it needs no memory of its own.
    typedef bool (*CardText)(int, const char *&, const char *&, const char *&);
    void sendList(AsyncWebServerRequest *request, CardText card) {
        struct {
            int step = 0;
            char line[200];
            size_t length = 0, sent = 0;
            bool done = false;
        } at;
        request->send(request->beginChunkedResponse("application/json",
            [at, card](uint8_t *out, size_t room, size_t) mutable -> size_t {
                size_t n = 0;
                while (n < room) {
                    if (at.sent == at.length) {
                        if (at.done) break;
                        const char *group, *name, *text;
                        at.sent = 0;
                        if (card && card(++at.step, group, name, text)) {
                            at.length = size_t(snprintf(at.line, sizeof(at.line), "%s[\"%s\",\"%s\",\"%s\"]",
                                                        at.step == 1 ? "[" : ",", group, name, text));
                        } else {
                            at.length = size_t(snprintf(at.line, sizeof(at.line), at.step > 1 ? "]" : "[]"));
                            at.done = true;
                        }
                    }
                    const size_t take = min(room - n, at.length - at.sent);
                    memcpy(out + n, at.line + at.sent, take);
                    n += take;
                    at.sent += take;
                }
                return n;
            }));
    }

    void sendCards(AsyncWebServerRequest *request) { sendList(request, TestDemo::remoteCardText); }
    void sendMusic(AsyncWebServerRequest *request) {
        sendList(request, kMusic ? TestDemo::audioCardText : nullptr);  // none: the page leaves the app out
    }

    // Fetched fresh with each page: both cubes serve these at one address.
    void sendScript(AsyncWebServerRequest *request, const char *script) {
        AsyncWebServerResponse *r = request->beginResponse(200, "text/javascript",
                                                           reinterpret_cast<const uint8_t *>(script), strlen(script));
        r->addHeader("Cache-Control", "no-store");
        request->send(r);
    }

    // Shown at /admin until the right PIN is given. The %s is a short note.
    const char PIN_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cubina</title><style>
body{margin:0;background:#0b0b0f;color:#e8e8ee;font:18px -apple-system,system-ui,sans-serif}
main{max-width:320px;margin:15vh auto 0;padding:14px;text-align:center}
input,button{box-sizing:border-box;width:100%%;font-size:28px;padding:14px;margin:8px 0;border:0;border-radius:12px;color:#fff;background:#24243a;text-align:center}
button{font-size:20px;background:#3d5afe}p{color:#ff8a80;min-height:1.4em}
</style></head><body><main><h1>Owner PIN</h1><form method="post" action="/admin">
<input name="pin" type="password" inputmode="numeric" maxlength="6" autocomplete="off" autofocus aria-label="PIN">
<button>Open</button></form><p>%s</p></main></body></html>)HTML";

    void sendPinPage(AsyncWebServerRequest *request, int code, const char *note) {
        char page[sizeof(PIN_PAGE) + 80];
        snprintf(page, sizeof(page), PIN_PAGE, note);
        AsyncWebServerResponse *r = request->beginResponse(code, "text/html", page);
        r->addHeader("Cache-Control", "no-store");
        request->send(r);
    }

    void sendPage(AsyncWebServerRequest *request) {
        if (!ownerPass(request)) {
            logRequest("PIN page", request);
            sendPinPage(request, 200, "");
            return;
        }
        logRequest("page", request);
        AsyncWebServerResponse *r =
            request->beginResponse(200, "text/html", reinterpret_cast<const uint8_t *>(PAGE), strlen(PAGE));
        r->addHeader("Cache-Control", "no-store");
        request->send(r);
    }

    void takePin(AsyncWebServerRequest *request) {
        const uint32_t now = millis();
        const uint32_t random[4] = {esp_random(), esp_random(), esp_random(), esp_random()};
        const AsyncWebParameter *given = request->getParam("pin", true);
        char pass[SavedMessages::PinGate::LENGTH + 1] = "", cookie[128];
        portENTER_CRITICAL(&lock);
        const bool ok = given && gate.tryPin(given->value().c_str(), CUBINA_OWNER_PIN, now);
        if (ok) SavedMessages::copyBody(pass, sizeof(pass), gate.give(random, now));
        const uint32_t wait = gate.wait(now);
        portEXIT_CRITICAL(&lock);
        logRequest(ok ? "right PIN" : "wrong PIN", request);
        if (!ok) {
            char note[64] = "That is not it.";
            if (wait) snprintf(note, sizeof(note), "Too many tries. Wait %lu:%02lu.",
                               (unsigned long)(wait / 60), (unsigned long)(wait % 60));
            sendPinPage(request, wait ? 429 : 403, note);
            return;
        }
        snprintf(cookie, sizeof(cookie), "cubina=%s; Path=/; Max-Age=43200; HttpOnly; SameSite=Strict", pass);
        AsyncWebServerResponse *r = request->beginResponse(303);
        r->addHeader("Location", "/admin");
        r->addHeader("Set-Cookie", cookie);
        r->addHeader("Cache-Control", "no-store");
        request->send(r);
    }

    // The saved messages, oldest first: a line of picture names, then
    // "<seconds since 1970>\t<text>" a line each.
    void sendSaved(AsyncWebServerRequest *request) {
        if (!ownerPass(request)) {
            request->send(401);
            return;
        }
        struct {
            uint32_t at, end;
            int picture;
            char line[SavedMessages::MAX_BODY + 16];
            size_t length, sent;
        } s;
        s.at = savedLog.first();
        s.end = savedLog.ready() ? savedLog.end() : s.at;
        s.picture = 0;
        s.length = s.sent = 0;
        AsyncWebServerResponse *r = request->beginChunkedResponse("text/plain; charset=utf-8",
            [s](uint8_t *out, size_t room, size_t) mutable -> size_t {
                size_t n = 0;
                while (n < room) {
                    if (s.sent == s.length) {
                        s.sent = 0;
                        uint32_t time;
                        const char *body;
                        size_t length;
                        if (s.picture < MessageLogic::PICTURE_COUNT) {
                            const char *name = MessageLogic::PICTURES[s.picture++].name;
                            s.length = size_t(snprintf(s.line, sizeof(s.line), "%s%c", name,
                                                       s.picture == MessageLogic::PICTURE_COUNT ? '\n' : '|'));
                        } else if (s.at < s.end && savedLog.next(s.at, s.end, time, body, length)) {
                            s.length = size_t(snprintf(s.line, sizeof(s.line), "%lu\t%.*s\n", (unsigned long)time,
                                                       int(length), body));
                        } else {
                            s.length = 0;
                            break;
                        }
                    }
                    const size_t take = min(room - n, s.length - s.sent);
                    memcpy(out + n, s.line + s.sent, take);
                    n += take;
                    s.sent += take;
                }
                return n;
            });
        r->addHeader("Cache-Control", "no-store");
        request->send(r);
    }
}

namespace WebRemote {
    void begin() {
        static_assert(sizeof(CUBINA_OWNER_PIN) == 7, "the PIN is 6 digits");
        static_assert(sizeof(CUBINA_WIFI_PASSWORD) > 12, "the Wi-Fi has a password");
        // Before the LEDs start: the only time saved messages are erased,
        // among them any that another build saved.
        char build[SavedMessages::Log<SavedFlash>::BUILD];
        memcpy(build, esp_ota_get_app_description()->app_elf_sha256, sizeof(build));
        if (!savedFlash.open() || !savedLog.begin(build)) Serial.println("WebRemote: saving messages is not available");
        else Serial.printf("WebRemote: %u saved messages, saving %s\n", unsigned(savedLog.count()),
                           savedLog.saving() ? "on" : "off");
        // RAM-only Wi-Fi settings: no flash writes later (see header).
        WiFi.persistent(false);
        WiFi.mode(WIFI_AP);
        if (!WiFi.softAP(CUBINA_WIFI_SSID, CUBINA_WIFI_PASSWORD, CUBINA_WIFI_CHANNEL, 0, 4)) {
            Serial.println("WebRemote: softAP failed; remote off");
            WiFi.mode(WIFI_OFF);
            return;
        }
        const uint32_t heap = ESP.getFreeHeap();
        if (heap < CUBINA_REMOTE_MIN_HEAP) {
            Serial.printf("WebRemote: only %u bytes heap; remote off\n", unsigned(heap));
            WiFi.softAPdisconnect(true);
            WiFi.mode(WIFI_OFF);
            return;
        }
        WiFi.onEvent([](arduino_event_id_t event, arduino_event_info_t) {
            if (event == ARDUINO_EVENT_WIFI_AP_STACONNECTED) Serial.println("WebRemote: phone joined Wi-Fi");
            else if (event == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) Serial.println("WebRemote: phone left Wi-Fi");
            else if (event == ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED) Serial.println("WebRemote: phone got an address");
        });
        std::set_new_handler(waitForMemory);
        dns.start(53, "*", WiFi.softAPIP());
        ws.onEvent(onWsEvent);
        ws.handleHandshake(ownerPass);  // no pass, no owner's link
        server.addHandler(&ws);
        guestWs.onEvent(onWsEvent);
        server.addHandler(&guestWs);
        padWs.onEvent(onPadEvent);
        server.addHandler(&padWs);
        // The guest page is what anyone finds; /play is its older address.
        for (const char *path : {"/", "/play"}) {
            server.on(path, HTTP_GET, [](AsyncWebServerRequest *request) {
                logRequest("guest page", request);
                request->send(200, "text/html", reinterpret_cast<const uint8_t *>(TOUCH_PAD_PAGE),
                              strlen(TOUCH_PAD_PAGE));
            });
        }
        server.on("/names.js", HTTP_GET, [](AsyncWebServerRequest *request) {
            sendScript(request, PAGE_NAMES_JS);
        });
        server.on("/art.js", HTTP_GET, [](AsyncWebServerRequest *request) {
            sendScript(request, ANIMATION_ART_JS);
        });
        server.on("/musicart.js", HTTP_GET, [](AsyncWebServerRequest *request) {
            sendScript(request, MUSIC_ART_JS);
        });
        server.on("/cards.json", HTTP_GET, sendCards);
        server.on("/music.json", HTTP_GET, sendMusic);
        // The name changes when the picture does, so pages may keep it.
        server.on("/icons3.jpg", HTTP_GET, [](AsyncWebServerRequest *request) {
            AsyncWebServerResponse *r = request->beginResponse(200, "image/jpeg", gameIconsStart,
                                                               size_t(gameIconsEnd - gameIconsStart));
            r->addHeader("Cache-Control", "max-age=31536000");
            request->send(r);
        });
        // The game sounds. The page asks with the pack's number (state "snd"),
        // so it may keep them until they change.
        const size_t packed = size_t(gameSoundsEnd - gameSoundsStart);
        if (packed > 1000) {  // an empty pack is only its index
            soundPack = 2166136261u;
            for (size_t i = 0; i < packed; i += 7) soundPack = (soundPack ^ gameSoundsStart[i]) * 16777619u;
            soundPack |= 1;
        }
        server.on("/sounds.bin", HTTP_GET, [](AsyncWebServerRequest *request) {
            AsyncWebServerResponse *r = request->beginResponse(200, "application/octet-stream", gameSoundsStart,
                                                               size_t(gameSoundsEnd - gameSoundsStart));
            r->addHeader("Cache-Control", "max-age=31536000");
            request->send(r);
        });
        server.on("/piano1.bin", HTTP_GET, [](AsyncWebServerRequest *request) {
            AsyncWebServerResponse *r = request->beginResponse(200, "application/octet-stream", pianoStart,
                                                               size_t(pianoEnd - pianoStart));
            r->addHeader("Cache-Control", "max-age=31536000");
            request->send(r);
        });
        // The message page's preview art (pictures, font, colors, palettes),
        // read straight from flash.
        server.on("/art5.bin", HTTP_GET, [](AsyncWebServerRequest *request) {
            AsyncWebServerResponse *r = request->beginResponse("application/octet-stream", Message::artSize(),
                                                               [](uint8_t *buffer, size_t room, size_t from) -> size_t {
                                                                   return Message::art(buffer, room, from);
                                                               });
            r->addHeader("Cache-Control", "max-age=31536000");
            request->send(r);
        });
        server.on("/admin", HTTP_GET, sendPage);
        server.on("/admin", HTTP_POST, takePin);
        server.on("/pass", HTTP_GET,
                  [](AsyncWebServerRequest *request) { request->send(ownerPass(request) ? 204 : 401); });
        server.on("/saved", HTTP_GET, sendSaved);
        server.on("/lock", HTTP_POST, [](AsyncWebServerRequest *request) {
            if (!ownerPass(request)) {
                request->send(401);
                return;
            }
            const String &cookies = request->getHeader("Cookie")->value();
            portENTER_CRITICAL(&lock);
            gate.giveUp(cookies.c_str(), millis());
            portEXIT_CRITICAL(&lock);
            ws.closeAll();  // a page that still has a pass comes back by itself
            request->send(204);
        });
        // Phones test for internet when they join and leave a network that
        // fails (Android after a few seconds). Answer each check the way
        // the real service does, so the phone stays on Cubina.
        auto probe = [](const char *path, int code, const char *type, const char *body) {
            server.on(path, HTTP_GET, [code, type, body](AsyncWebServerRequest *request) {
                logRequest("internet check", request);
                request->send(code, type, body);
            });
        };
        probe("/generate_204", 204, "text/plain", "");          // Android
        probe("/gen_204", 204, "text/plain", "");               // Android
        probe("/hotspot-detect.html", 200, "text/html",         // Apple
              "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>");
        probe("/library/test/success.html", 200, "text/html",   // Apple (older)
              "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>");
        probe("/connecttest.txt", 200, "text/plain", "Microsoft Connect Test");
        server.on("/favicon.ico", HTTP_GET, [](AsyncWebServerRequest *request) {
            request->send(204);  // no icon; do not resend the page
        });
        probe("/ncsi.txt", 200, "text/plain", "Microsoft NCSI");
        // Any other address goes to the guest page.
        server.onNotFound([](AsyncWebServerRequest *request) {
            logRequest("redirect", request);
            request->redirect("http://" + WiFi.softAPIP().toString() + "/");
        });
        server.begin();
        xTaskCreatePinnedToCore(statusTask, "WebRemote", 4096, nullptr, 1, nullptr, 0);
        running = true;
        Serial.printf("WebRemote: \"%s\" on, channel %d, http://%s (owner: /admin)  heap %u\n",
                      CUBINA_WIFI_SSID, CUBINA_WIFI_CHANNEL,
                      WiFi.softAPIP().toString().c_str(), unsigned(ESP.getFreeHeap()));
    }

    void countFrame() {
        static uint32_t since = 0, last = 0, frames = 0, longest = 0;
        const uint32_t now = micros();
        if (uint32_t(now - last) > longest) longest = now - last;
        last = now;
        ++frames;
        const uint32_t span = now - since;
        if (span < 1000000) return;
        portENTER_CRITICAL(&lock);
        status.fps10 = uint16_t(uint64_t(frames) * 10000000 / span);
        status.gapMs = uint16_t(longest / 1000 > 9999 ? 9999 : longest / 1000);
        portEXIT_CRITICAL(&lock);
        since = now;
        frames = longest = 0;
    }

    void usbCommand(const char *msg) { handleCommand(msg, true); }

    void saveMessages() {
        static ToSave next;
        bool clear, any;
        portENTER_CRITICAL(&lock);
        const int8_t saving = askedSaving;
        askedSaving = -1;
        clear = saving < 0 && askedClear;
        if (clear) askedClear = false;
        if (saving == 0) {
            toSaveCount = 0;
            typing.forget();
        }
        if (saving >= 0 || clear) saveFailed = false;
        typing.rest(millis(), queueToSave);
        any = saving < 0 && !clear && toSaveCount;
        if (any) {
            next = toSave[toSaveHead];
            toSaveHead = (toSaveHead + 1) % kToSave;
            --toSaveCount;
        }
        portEXIT_CRITICAL(&lock);
        if (saving < 0 && !clear && !any) return;
        const uint32_t start = micros();
        const bool ok = saving >= 0 ? savedLog.setSaving(saving == 1)
                        : clear     ? savedLog.clear()
                                    : savedLog.add(next.time, next.body);
        const uint32_t took = micros() - start;
        if (!ok) {
            portENTER_CRITICAL(&lock);
            saveFailed = true;
            portEXIT_CRITICAL(&lock);
        }
        // The text itself stays out of the log.
        Serial.printf("WebRemote: %s %s, %lu us, %u saved\n",
                      saving >= 0 ? (saving ? "saving on" : "saving off")
                      : clear     ? "saved messages cleared"
                                  : "message saved",
                      ok ? "ok" : "failed", (unsigned long)took, unsigned(savedLog.count()));
    }

    Controls takeControls(bool takeAction) {
        Controls c;
        portENTER_CRITICAL(&lock);
        c.action = Action::None;
        c.pickLine = c.pickIndex = 0;
        c.card = 0;
        if (show.update(millis())) {
            startShow(true);
            queueCount = 0;
        }
        if (takeAction && jumpAtRandom) {
            c.action = Action::Random;
            jumpAtRandom = false;
        } else if (takeAction && queueCount) {
            const Request &r = queue[queueHead];
            // A tap meant for a card that has since changed is dropped.
            const bool stale = r.action == Action::Pick ? r.serial != status.cardSerial :
                               r.action == Action::Look && int(r.serial) != status.step;
            if (!stale) {
                c.action = r.action;
                c.pickLine = r.line;
                c.pickIndex = r.index;
                c.card = uint16_t(r.serial);
            }
            queueHead = (queueHead + 1) % kQueue;
            --queueCount;
        }
        c.hold = show.held();
        c.show = show.mode() == ShowMode::Mode::Show;
        c.settings = settings;
        c.brightnessPercent = reqBrightness;
        c.speedPercent = reqSpeed;
        portEXIT_CRITICAL(&lock);
        return c;
    }

    void setGames(int firstIndex, const char *const *names, uint8_t count) {
        portENTER_CRITICAL(&lock);
        firstGame = firstIndex;
        gameCount = count < kMaxGames ? count : kMaxGames;
        for (uint8_t i = 0; i < gameCount; ++i) gameNames[i] = names[i];
        portEXIT_CRITICAL(&lock);
    }

    Play takePlay() {
        Play p;
        const uint32_t now = millis();
        portENTER_CRITICAL(&lock);
        p.request = playRequest;
        playRequest = -1;
        p.pad = touch.takeFrame(now);
        p.used = playUsed;
        playUsed = false;
        p.watching = playWatching;
        playWatching = false;
        portEXIT_CRITICAL(&lock);
        return p;
    }

    bool takeTurn(Turn &turn) {
        portENTER_CRITICAL(&lock);
        const bool any = turnCount > 0;
        if (any) {
            turn = turns[turnHead];
            turnHead = (turnHead + 1) % kTurns;
            --turnCount;
            turning = true;
        }
        portEXIT_CRITICAL(&lock);
        return any;
    }

    void publishStickers(const char *s) {
        portENTER_CRITICAL(&lock);
        copyText(stickers, sizeof(stickers), s);
        turning = false;
        if (!stickers[0]) turnCount = 0;
        portEXIT_CRITICAL(&lock);
    }

    bool takeNudge(float &x, float &y) {
        portENTER_CRITICAL(&lock);
        x = nudgeX;
        y = nudgeY;
        nudgeX = nudgeY = 0;
        portEXIT_CRITICAL(&lock);
        return x != 0 || y != 0;
    }

    bool takeWatch() {
        portENTER_CRITICAL(&lock);
        const bool any = watchAsked;
        watchAsked = false;
        portEXIT_CRITICAL(&lock);
        return any;
    }

    void keepPlaying() {
        portENTER_CRITICAL(&lock);
        playUsed = true;
        portEXIT_CRITICAL(&lock);
    }

    void keepWatching() {
        portENTER_CRITICAL(&lock);
        playWatching = true;
        portEXIT_CRITICAL(&lock);
    }

    void gameLeft() {
        portENTER_CRITICAL(&lock);
        if (show.mode() == ShowMode::Mode::Guest) startShow(false);
        portEXIT_CRITICAL(&lock);
    }

    bool takeMessage(char *out, size_t room) {
        portENTER_CRITICAL(&lock);
        const bool any = message[0] != 0;
        if (any) {
            copyText(out, room, message);
            message[0] = 0;
        }
        portEXIT_CRITICAL(&lock);
        return any;
    }

    bool messageWaiting(bool textOnly) {
        portENTER_CRITICAL(&lock);
        const bool any = message[0] != 0 || (messageStop && !textOnly);
        portEXIT_CRITICAL(&lock);
        return any;
    }

    bool takeMove(uint8_t &move) {
        portENTER_CRITICAL(&lock);
        const bool any = moveCount > 0;
        if (any) {
            move = moves[moveHead];
            moveHead = (moveHead + 1) % kMoves;
            --moveCount;
        }
        portEXIT_CRITICAL(&lock);
        return any;
    }

    void publishBoard(const char *text) {
        portENTER_CRITICAL(&lock);
        copyText(board, sizeof(board), text);
        if (!board[0]) moveCount = 0;
        portEXIT_CRITICAL(&lock);
    }

    uint16_t messageSpeed() {
        portENTER_CRITICAL(&lock);
        const uint16_t percent = messagePercent;
        portEXIT_CRITICAL(&lock);
        return percent;
    }

    void publishMessage(bool up) {
        portENTER_CRITICAL(&lock);
        messageUp = up;
        if (!up) messageStop = false;
        portEXIT_CRITICAL(&lock);
    }

    void takeKeys(PianoLogic::Held &down, PianoLogic::Held &hit) {
        const uint32_t now = millis();
        portENTER_CRITICAL(&lock);
        if (!touch.owned(now)) piano.clear();
        piano.take(down, hit);
        portEXIT_CRITICAL(&lock);
    }

    bool takeShape(uint8_t &kind) {
        portENTER_CRITICAL(&lock);
        const bool any = shapeCount > 0;
        if (any) {
            kind = shapes[shapeHead];
            shapeHead = (shapeHead + 1) % kShapes;
            --shapeCount;
        }
        portEXIT_CRITICAL(&lock);
        return any;
    }

    void publishPlay(int index, bool paused) {
        portENTER_CRITICAL(&lock);
        playIndex = index;
        playPaused = paused;
        if (index) show.guestActive(millis());  // PlaySession watches games
        portEXIT_CRITICAL(&lock);
    }

    void cardStarted(uint32_t wallStartMs, uint32_t durationMs) {
        portENTER_CRITICAL(&lock);
        status.cardStartMs = wallStartMs;
        status.cardDurationMs = durationMs;
        ++status.cardSerial;
        portEXIT_CRITICAL(&lock);
    }

    void publishCard(const char *name, int step, int total, const char *shader,
                     const char *color, const char *speed, const char *speedConstant,
                     const char *detail) {
        Status s;
        portENTER_CRITICAL(&lock);
        s = status;
        portEXIT_CRITICAL(&lock);
        copyText(s.name, sizeof(s.name), name);
        copyText(s.shader, sizeof(s.shader), shader);
        copyText(s.color, sizeof(s.color), color);
        copyText(s.speed, sizeof(s.speed), speed);
        copyText(s.speedConstant, sizeof(s.speedConstant), speedConstant);
        copyText(s.detail, sizeof(s.detail), detail);
        portENTER_CRITICAL(&lock);
        memcpy(status.name, s.name, sizeof(s.name));
        memcpy(status.shader, s.shader, sizeof(s.shader));
        memcpy(status.color, s.color, sizeof(s.color));
        memcpy(status.speed, s.speed, sizeof(s.speed));
        memcpy(status.speedConstant, s.speedConstant, sizeof(s.speedConstant));
        memcpy(status.detail, s.detail, sizeof(s.detail));
        for (auto &v : status.variants) v.options[0] = 0;
        // Each new animation starts at its own speed, except for the owner.
        if (status.step != step && show.mode() != ShowMode::Mode::Manage) reqSpeed = 100;
        status.strip[0] = 0;
        status.shaderCount = status.colorCount = 0;
        status.step = int16_t(step);
        status.total = int16_t(total);
        portEXIT_CRITICAL(&lock);
    }

    void publishPattern(uint8_t which) {
        portENTER_CRITICAL(&lock);
        status.pattern = which;
        portEXIT_CRITICAL(&lock);
    }

    void publishMusicCard(const char *name, bool remix) {
        portENTER_CRITICAL(&lock);
        copyText(status.name, sizeof(status.name), name);
        status.shader[0] = status.color[0] = status.speed[0] = status.speedConstant[0] = status.detail[0] = 0;
        for (auto &v : status.variants) v.options[0] = 0;
        status.strip[0] = 0;
        status.shaderCount = status.colorCount = 0;
        status.remix = remix;
        portEXIT_CRITICAL(&lock);
    }

    void publishVariant(uint8_t line, const char *label, const char *options, int selected,
                        bool tappable) {
        if (line >= kVariantLines) return;
        portENTER_CRITICAL(&lock);
        Status::Variant &v = status.variants[line];
        copyText(v.label, sizeof(v.label), label);
        copyText(v.options, sizeof(v.options), options);
        v.selected = int8_t(selected);
        v.tappable = tappable;
        portEXIT_CRITICAL(&lock);
    }

    void publishLook(int shader, int shaderCount, int color, int colorCount) {
        portENTER_CRITICAL(&lock);
        status.shaderPos = int8_t(shader);
        status.shaderCount = int8_t(shaderCount);
        status.colorPos = int8_t(color);
        status.colorCount = int8_t(colorCount);
        portEXIT_CRITICAL(&lock);
    }

    void publishStrip(const char *hex) {
        portENTER_CRITICAL(&lock);
        copyText(status.strip, sizeof(status.strip), hex);
        portEXIT_CRITICAL(&lock);
    }

    void publishMaterial(const char *shader, const char *color) {
        portENTER_CRITICAL(&lock);
        copyText(status.shader, sizeof(status.shader), shader);
        copyText(status.color, sizeof(status.color), color);
        portEXIT_CRITICAL(&lock);
    }

    int shownVariant(uint8_t line) {
        if (line >= kVariantLines) return -1;
        portENTER_CRITICAL(&lock);
        const Status::Variant &v = status.variants[line];
        const int shown = v.options[0] && v.tappable ? v.selected : -1;
        portEXIT_CRITICAL(&lock);
        return shown;
    }

    void publishMusic(int card, Heard heard, float bpm) {
        portENTER_CRITICAL(&lock);
        status.musicCard = uint8_t(card);
        status.heard = heard;
        status.bpm = uint8_t(constrain(bpm + 0.5f, 0.0f, 255.0f));
        portEXIT_CRITICAL(&lock);
    }

    void publishInput(uint8_t input, uint8_t asked, bool measured) {
        portENTER_CRITICAL(&lock);
        status.input = input;
        status.askedInput = asked;
        status.inputMeasured = measured;
        portEXIT_CRITICAL(&lock);
    }

    void publishFrame(uint8_t ceiling, uint8_t setBrightness, uint8_t appliedBrightness,
                      float litAmps, float darkAmps, bool held, bool ambient) {
        portENTER_CRITICAL(&lock);
        status.ceiling = ceiling;
        status.setBrightness = setBrightness;
        status.appliedBrightness = appliedBrightness;
        status.litAmps = litAmps;
        status.darkAmps = darkAmps;
        status.held = held;
        status.ambient = ambient;
        portEXIT_CRITICAL(&lock);
    }
}

// Render task. The status task sends them within about 10 ms.
namespace GameSound {
    void play(Id id) {
        portENTER_CRITICAL(&lock);
        sounds.play(id);
        portEXIT_CRITICAL(&lock);
    }
    void background(Id id) {
        portENTER_CRITICAL(&lock);
        sounds.background(id);
        portEXIT_CRITICAL(&lock);
    }
    void game(bool on) {
        portENTER_CRITICAL(&lock);
        sounds.game(on);
        portEXIT_CRITICAL(&lock);
    }
}
#endif
