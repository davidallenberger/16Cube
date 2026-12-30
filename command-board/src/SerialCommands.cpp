#include "SerialCommands.h"
#include "AudioDebug.h"
#include "AudioProcessor.h"
#include "AudioTuning.h"
#include "Calibration.h"
#include "I2SInput.h"
#include "MusicPlayer.h"
#include "RenderLink.h"
#include "SignalAcquisition.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {
    bool is(const char *a, const char *b) { return strcmp(a, b) == 0; }
    bool onOrOff(const char *a) { return is(a, "on") || is(a, "off"); }

    void reply(const char *text, const char *argument = "") {
        AudioDebug::clear();
        Serial.printf("CAL %s %s\r\n", text, argument);
    }

    void changeMode(const char *name) {
        if (is(name, "adc")) {
            SignalAcquisition::listenTo(AudioSources::LineInput);
        } else if (is(name, "mic")) {
            SignalAcquisition::listenTo(AudioSources::Microphone);
        } else if (is(name, "player")) {
            SignalAcquisition::listenTo(AudioSources::SongPlayer);
        } else if (is(name, "anim")) {
            SignalAcquisition::selectMode(CubinaWire::Mode::Animation);
        } else {
            reply("ERR mode", name);
            return;
        }
        reply("OK mode", name);
    }

    bool needsSource(const char *command) {
        return is(command, "set") || is(command, "profile") || is(command, "save") ||
               is(command, "load") || is(command, "defaults") || is(command, "forget");
    }

    void handle(const char *line) {
        char command[16] = {};
        char argument[24] = {};
        char third[24] = {};
        const int fields = sscanf(line, "%15s %23s %23s", command, argument, third);
        if (fields < 1) {
            return;
        }
        const float value = fields >= 3 ? float(atof(third)) : 0.0f;

        if (is(command, "link")) {
            RenderLink::print();
        } else if (is(command, "ping")) {
            reply("OK", "ping");
        } else if (is(command, "mode")) {
            changeMode(argument);
        } else if (is(command, "player") && MusicPlayer::songsOn() && !MusicPlayer::gameMusic() &&
                   is(argument, "next")) {
            MusicPlayer::nextSong();
            reply("OK player", argument);
        } else if (is(command, "player") && MusicPlayer::songsOn() && is(argument, "volume") && fields == 3) {
            MusicPlayer::setVolume(uint8_t(constrain(value, 0.0f, 30.0f)));
            reply("OK player volume", third);
        } else if (is(command, "phrase") && onOrOff(argument)) {
            uiPhrase = is(argument, "on");
            reply("OK phrase", argument);
        } else if (is(command, "voice") && onOrOff(argument)) {
            uiVoice = is(argument, "on");
            reply("OK voice", argument);
        } else if (is(command, "drops") && onOrOff(argument)) {
            uiSections = is(argument, "on");
            reply("OK drops", argument);
        } else if (is(command, "pair") && (is(argument, "new") || is(argument, "old"))) {
            uiPairNew = is(argument, "new");
            AudioProcessor::pairCuesChanged();
            reply("OK pair", argument);
        } else if (is(command, "debug") && onOrOff(argument)) {
            AudioDebug::enabled = is(argument, "on");
            reply("OK debug", argument);
        } else if (is(command, "get") || (is(command, "profile") && fields == 1)) {
            Calibration::print("VALUES");
        } else if (needsSource(command) && !Calibration::selected()) {
            reply("ERR", "select an audio input first (mode adc|mic)");
        } else if (is(command, "profile") && is(argument, "use") && fields == 3) {
            if (Calibration::validName(third)) {
                Calibration::useProfile(third);
                SignalAcquisition::inputChanged();
            } else {
                reply("ERR profile name (a-z, 0-9, '-', at most 11)", third);
            }
        } else if (is(command, "set") && fields == 3 && isfinite(value)) {
            if (!Calibration::set(argument, value)) {
                reply("ERR set", argument);
            }
        } else if (is(command, "measure")) {
            const float seconds = float(atof(argument));
            if (!I2SInput::ready() || !(seconds > 0.0f)) {
                reply("ERR measure", "needs an audio mode and seconds > 0");
                return;
            }
            Calibration::meter.start(constrain(seconds, 0.05f, 60.0f));
            reply("OK measure", argument);
        } else if (is(command, "save")) {
            Calibration::save();
            SignalAcquisition::inputChanged();
        } else if (is(command, "load")) {
            Calibration::load();
        } else if (is(command, "defaults")) {
            Calibration::restoreDefaults();
        } else if (is(command, "forget")) {
            Calibration::forget();
            SignalAcquisition::inputChanged();
            reply("OK forget", Calibration::profile());
        } else {
            reply("ERR unknown", line);
        }
    }
}

void SerialCommands::poll() {
    static char line[64];
    static size_t length = 0;
    while (Serial.available() > 0) {
        const int c = Serial.read();
        if (c < 0) {
            break;
        }
        if (c == '\n' || c == '\r') {
            if (length > 0) {
                line[length] = '\0';
                length = 0;
                handle(line);
            }
        } else if (length < sizeof(line) - 1) {
            line[length++] = char(c);
        }
    }
}
