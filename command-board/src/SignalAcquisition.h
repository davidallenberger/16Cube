#pragma once
#include "AudioSource.h"
#include "SharedProtocol.h"

// The command board's main task: it owns the mode, the buttons, the audio input
// and the serial commands. UARTSender sends the results from its own task.
namespace SignalAcquisition {
    void begin();

    // Called from the task itself (buttons, serial commands).
    // The same source again means "next visual": the audio keeps running.
    void listenTo(const AudioSource &source);
    void selectMode(CubinaWire::Mode mode); // Animation, Game or Depth.
    // The cube's page started an audio animation: listen, unless it does.
    void wantMusic();
    // The owner's page: the sound now comes from here. Loads its calibration
    // at once if something is listening, else when it next does.
    void chooseInput(CubinaWire::InputId input);
    void inputChanged(); // After a profile change over serial: tell the page.
}
