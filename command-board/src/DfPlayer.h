#pragma once
#include <Arduino.h>

// DFPlayer Mini song player. It plays MP3s from its own card; this board only
// sends it commands (9600 baud, one wire). Its sound comes in through the
// PCM1808 like any other line input.
//
// The player drops commands sent too close together, so they wait in a short
// queue. service() sends at most one per call and never waits: it runs in the
// acquisition task, which must keep reading audio.
class DfPlayer {
  public:
    static constexpr uint8_t FrameBytes = 10;
    // The card's folders. Each start loops one folder, so the game music can
    // never turn up among the songs. The test sounds are in "mp3".
    enum Folder : uint8_t { Songs = 1, Tetris = 2 };

    void begin(HardwareSerial &serial, int txPin) {
        port = &serial;
        port->begin(9600, SERIAL_8N1, -1, txPin);
    }

    // Play every file in one folder, over and over. The full setup is sent each
    // time because the player may have been powered up after this board.
    void start(Folder folder, uint8_t volume) {
        clear();
        push(0x09, 2, 300);  // Source: the microSD card.
        setVolume(volume);
        push(0x17, folder, 700); // Loop the folder; needs time to open it.
    }
    void next() { push(0x01, 0); }
    void setVolume(uint8_t volume) { push(0x06, volume > 30 ? 30 : volume); }
    void stop() {
        clear();
        push(0x16, 0);
    }

    void service(uint32_t now) {
        if (!port || count == 0 || uint32_t(now - lastSent) < gap) {
            return;
        }
        const Command c = queue[head];
        head = (head + 1) % Capacity;
        --count;
        uint8_t frame[FrameBytes];
        encode(c.code, c.value, frame);
        port->write(frame, FrameBytes);
        lastSent = now;
        gap = c.gapMs;
    }

    static void encode(uint8_t code, uint16_t value, uint8_t (&f)[FrameBytes]) {
        f[0] = 0x7E;
        f[1] = 0xFF;
        f[2] = 0x06;
        f[3] = code;
        f[4] = 0x00;  // No reply wanted.
        f[5] = uint8_t(value >> 8);
        f[6] = uint8_t(value);
        uint16_t sum = 0;
        for (int i = 1; i <= 6; ++i) {
            sum += f[i];
        }
        sum = uint16_t(0u - sum);
        f[7] = uint8_t(sum >> 8);
        f[8] = uint8_t(sum);
        f[9] = 0xEF;
    }

  private:
    struct Command {
        uint8_t code;
        uint16_t value;
        uint16_t gapMs;
    };
    static constexpr uint8_t Capacity = 8;
    Command queue[Capacity] = {};
    uint8_t head = 0;
    uint8_t count = 0;
    HardwareSerial *port = nullptr;
    uint32_t lastSent = 0;
    uint16_t gap = 0;

    void clear() { count = 0; }
    void push(uint8_t code, uint16_t value, uint16_t gapMs = 120) {
        if (count < Capacity) {
            queue[(head + count) % Capacity] = {code, value, gapMs};
            ++count;
        }
    }
};
