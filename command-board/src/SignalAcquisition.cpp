#include "SignalAcquisition.h"
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "AudioDebug.h"
#include "AudioProcessor.h"
#include "BoardConfig.h"
#include "Calibration.h"
#include "CommandState.h"
#include "DepthCamera.h"
#include "LevelMeter.h"
#include "ModeButton.h"
#include "MusicPlayer.h"
#include "Pcm1808.h"
#include "RenderLink.h"
#include "SerialCommands.h"
#include "SoundInput.h"

// Everything here runs on one task, so nothing below needs a lock. How sound
// becomes levels and beats is in AudioProcessor.cpp.
namespace {
    using CommandButtons::ModeButton;
    using CubinaWire::Mode;

    Mode selected = Mode::Animation;
    const AudioSource *listening = nullptr; // Null outside the audio modes.

    // Every change of mode or source goes through here.
    void demand(Mode mode, const AudioSource *source) {
        // Never start a mode message inside a half-sent debug line.
        AudioDebug::clear();

        if (source && source == listening && I2SInput::ready()) {
            // Next visual: keep the I2S driver, clocks, filter history and live
            // measurements. Only a real source change needs the restart below.
            // A failed setup still gets retried.
            CommandState::repeatModeDemand();
            Serial.printf("Demand next audio routine: %s; I2S kept running\r\n", CubinaWire::modeName(mode));
            return;
        }

        if (listening && listening != source && listening->stop) {
            listening->stop();
        }
        if (source && source->start) {
            source->start();
        }
        listening = source;
        selected = mode;
        const AudioSource &input = source ? *source : SoundInput::chosen();
        CommandState::selectMode(mode, SoundInput::of(input), SoundInput::measured(input));
        AudioProcessor::stop();
        Calibration::select(source);
        if (source) {
            AudioProcessor::start(*source);
        }
        // Audio and depth become ready with their first data.
        CommandState::setReady(mode == Mode::Animation || mode == Mode::Game);
        Serial.printf("Demand mode: %s (%u)%s\r\n", CubinaWire::modeName(mode), unsigned(mode),
                      MusicPlayer::songsOn() ? " from DFPlayer" : "");
    }

    // The Mic button runs the DFPlayer: the first press starts it, later presses
    // skip to the next song. (The microphone is on serial: "mode mic".) In a
    // game it goes back to the songs' visuals, which ends the game and its music.
    void playerButton() {
        if (MusicPlayer::songsOn() && !MusicPlayer::gameMusic()) {
            MusicPlayer::nextSong();
            AudioDebug::clear();
            Serial.printf("DFPlayer: next song\r\n");
        } else {
            SignalAcquisition::listenTo(AudioSources::SongPlayer);
        }
    }

    // Temporary: in an audio mode, Game steps back one routine so adjacent
    // cards can be compared. Elsewhere it selects Game mode.
    void gameButton() {
        if (!CubinaWire::audioMode(selected)) {
            SignalAcquisition::selectMode(Mode::Game);
        } else if (I2SInput::ready()) { // Not up yet: ignore.
            AudioDebug::clear();
            CommandState::repeatModeDemand(true);
            Serial.printf("Demand previous audio routine: %s\r\n", CubinaWire::modeName(selected));
        }
    }

    // While the DFPlayer runs, this is "next visual" and the song keeps playing.
    // Animation or Game stops the player.
    void lineInputButton() {
        SignalAcquisition::listenTo(MusicPlayer::songsOn() ? AudioSources::SongPlayer
                                                           : AudioSources::LineInput);
    }

    void animationButton() { SignalAcquisition::selectMode(Mode::Animation); }

    // Temporary debugging: the Depth button is a Hold toggle. Acquisition and
    // the audio source keep running.
    void depthButton() { CommandState::togglePlaybackHold(); }

    // Every button is a plain debounced press; holding one means nothing extra.
    struct Button {
        ModeButton input;
        void (*pressed)();
    };
    Button buttons[] = {
        {ModeButton(COMMAND_BTN_ANIMATION), animationButton},
        {ModeButton(COMMAND_BTN_MIC), playerButton},
        {ModeButton(COMMAND_BTN_ADC), lineInputButton},
        {ModeButton(COMMAND_BTN_GAME), gameButton},
        {ModeButton(COMMAND_BTN_DEPTH), depthButton},
    };
    void pollButtons() {
        for (Button &button : buttons) {
            if (button.input.poll() == CommandButtons::Event::Press) {
                button.pressed();
            }
        }
    }

    void pollDepthCamera() {
        static uint8_t bits[CubinaWire::DEPTH_BYTES];
        static uint32_t lastRead = 0;
        if (uint32_t(millis() - lastRead) < 33) {
            return;
        }
        lastRead = millis();
        if (DepthCamera::read(bits)) {
            CommandState::publishDepth(bits);
        }
    }

    void task(void *) {
        for (const Button &button : buttons) {
            if (button.input.pin >= 0) {
                pinMode(button.input.pin, INPUT_PULLUP);
            }
        }
        Pcm1808::startMasterClock();
        LevelMeter::begin();
        MusicPlayer::begin();
        SoundInput::begin();
        SignalAcquisition::selectMode(Mode::Animation);
        for (;;) {
            MusicPlayer::service(millis());
            AudioDebug::service();
            SerialCommands::poll();
            RenderLink::poll();
            pollButtons();
            if (listening) {
                AudioProcessor::processHop();
            } else if (selected == Mode::Depth) {
                pollDepthCamera();
            }
            vTaskDelay(1); // yielding, not an unbounded busy spin
        }
    }
} // namespace

void SignalAcquisition::listenTo(const AudioSource &source) { demand(source.mode, &source); }
void SignalAcquisition::selectMode(Mode mode) { demand(mode, nullptr); }
void SignalAcquisition::wantMusic() {
    if (!listening) listenTo(SoundInput::chosen());
}
void SignalAcquisition::chooseInput(CubinaWire::InputId input) {
    const AudioSource *const source = SoundInput::choose(input);
    if (!source) return;
    if (listening && listening != source) {
        listenTo(*source);
    } else if (listening) {
        char profile[Calibration::PROFILE_NAME_BYTES];
        Calibration::assigned(*source, profile, sizeof(profile));
        Calibration::useProfile(profile); // The samples keep coming.
    }
    inputChanged();
    AudioDebug::clear();
    Serial.printf("Sound input %u chosen on the page%s\r\n", unsigned(input), listening ? "" : ", for later");
}
void SignalAcquisition::inputChanged() {
    const AudioSource &input = listening ? *listening : SoundInput::chosen();
    CommandState::setInput(SoundInput::of(input), SoundInput::measured(input));
}

void SignalAcquisition::begin() {
    BaseType_t ok = xTaskCreatePinnedToCore(task, "SignalAcquisition", 16384, nullptr, 1, nullptr,
                                            COMMAND_ACQUISITION_CORE);
    configASSERT(ok == pdPASS);
}
