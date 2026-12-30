#pragma once
#include "AudioSource.h"

// The sound inputs the owner's page offers: a source and its calibration
// profile together. The board cannot tell what is plugged in, so somebody has
// to say. The choice is kept in settings memory. Acquisition task only.
//
// To add one (the mixer): measure its profile with calibrate.py --profile, add
// a row in SoundInput.cpp, its number in SharedProtocol.h and its name in the
// two pages.
namespace SoundInput {
    void begin();
    const AudioSource &chosen(); // What to listen to when the page wants music.
    // Remember it, and its profile for that source. Null: no such input.
    const AudioSource *choose(CubinaWire::InputId input);
    // The input this source now stands for, by its assigned profile.
    CubinaWire::InputId of(const AudioSource &source);
    bool measured(const AudioSource &source); // Its assigned profile.
}
