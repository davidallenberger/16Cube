#include "RenderLink.h"
#include <Arduino.h>
#include "AudioDebug.h"
#include "MusicPlayer.h"
#include "RenderReport.h"
#include "SignalAcquisition.h"

namespace {
    RenderReport::Receiver report;
}

void RenderLink::poll() {
    while (Serial2.available() > 0) {
        const int b = Serial2.read();
        if (b < 0) {
            break;
        }
        report.feed(uint8_t(b), millis());
    }

    static bool wasLinked = false;
    const bool linked = report.linked(millis());
    if (linked != wasLinked) {
        wasLinked = linked;
        AudioDebug::clear();
        Serial.printf("Render board return wire: %s\r\n", linked ? "connected" : "silent");
    }

    static bool wasTetris = false;
    const bool tetris = report.activity(millis()) == RenderReport::Activity::Tetris;
    if (tetris != wasTetris) {
        wasTetris = tetris;
        MusicPlayer::setGameMusic(tetris);
        AudioDebug::clear();
        Serial.printf("Tetris %s, game music %s\r\n", tetris ? "started" : "ended", tetris ? "on" : "off");
    }

    static bool wasMusic = false;
    const bool music = report.activity(millis()) == RenderReport::Activity::Music;
    if (music != wasMusic) {
        wasMusic = music;
        if (music) SignalAcquisition::wantMusic();
    }

    static CubinaWire::InputId wasAsked = CubinaWire::InputId::Unknown;
    const CubinaWire::InputId asked = report.input(millis());
    if (asked != wasAsked) {
        wasAsked = asked;
        if (asked != CubinaWire::InputId::Unknown) SignalAcquisition::chooseInput(asked);
    }
}

void RenderLink::print() {
    AudioDebug::clear();
    Serial.printf("CAL OK link %s, %lu messages, activity %u\r\n",
                  report.linked(millis()) ? "connected" : "silent", (unsigned long)report.accepted,
                  unsigned(report.activity(millis())));
}
