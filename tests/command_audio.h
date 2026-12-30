#pragma once
// The command board's audio code as one unit, so host programs can also reach
// the parts each file keeps to itself. The firmware builds the files separately.
#include "AudioTuning.cpp"
#include "I2SInput.cpp"
#include "MusicPlayer.cpp"
#include "AudioSource.cpp"
#include "LevelMeter.cpp"
#include "AudioDebug.cpp"
#include "Calibration.cpp"
#include "AudioProcessor.cpp"
#include "RenderLink.cpp"
#include "SoundInput.cpp"
#include "SerialCommands.cpp"
#include "SignalAcquisition.cpp"
