#pragma once
#include "I2SInput.h"
#include "SharedProtocol.h"

// The measured values that make two setups look alike (see Calibration.h).
struct CalibrationValues {
    float gateRms;       // The converter's noise floor.
    float correctionHz;  // uiInputCorrectionHz
    float agcReference;  // uiAutoGainSettings.referenceRms
    float kickMinRms;    // uiKickMinRMS
};

// Something Cubina can listen to. Everything after the converter is the same
// for all of them. To add one (a DJ deck behind the relay, say), describe it in
// AudioSource.cpp and give it a button or a serial command.
struct AudioSource {
    CubinaWire::Mode mode; // What the render board is told.
    const I2SConverter &converter;
    const char *inputName; // "adc" or "mic" in CAL replies (calibrate.py).
    float &inputGain;
    float &noiseFloor;
    // Calibration: the settings-memory key that remembers this source's
    // profile, the profile to start with, and its values if never saved.
    const char *profileKey;
    const char *defaultProfile;
    CalibrationValues defaults;
    // Make it play and stop it. Null when it plays by itself.
    void (*start)();
    void (*stop)();
};

namespace AudioSources {
    extern const AudioSource LineInput;  // Whatever is plugged in, e.g. the Bluetooth receiver.
    extern const AudioSource SongPlayer; // The DFPlayer. No relay yet: the same input as LineInput.
    extern const AudioSource Microphone;
}
