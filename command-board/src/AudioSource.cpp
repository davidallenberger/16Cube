#include "AudioSource.h"
#include "AudioTuning.h"
#include "Inmp441.h"
#include "MusicPlayer.h"
#include "Pcm1808.h"

namespace {
    // Low-pass measured at about 235 Hz on this PCM1808 module.
    constexpr CalibrationValues LINE_DEFAULTS = {0.0002f, 235.0f, 0.0055f, 0.0003f};
    constexpr CalibrationValues MIC_DEFAULTS = {0.00010f, 0.0f, 0.0055f, 0.0003f}; // Assumed flat.
}

// The profile keys and names are stored in settings memory: do not rename them.
const AudioSource AudioSources::LineInput = {
    CubinaWire::Mode::AudioLine, Pcm1808::Converter, "adc", uiInputGainADC, uiNoiseFloorRMSADC,
    "adc", "bt-pcm1808", LINE_DEFAULTS, nullptr, nullptr};

const AudioSource AudioSources::SongPlayer = {
    CubinaWire::Mode::AudioLine, Pcm1808::Converter, "adc", uiInputGainADC, uiNoiseFloorRMSADC,
    "dfp", "dfp-pcm1808", LINE_DEFAULTS, MusicPlayer::startSongs, MusicPlayer::stopSongs};

const AudioSource AudioSources::Microphone = {
    CubinaWire::Mode::AudioMic, Inmp441::Converter, "mic", uiInputGainMic, uiNoiseFloorRMSMic,
    "mic", "mic-inmp441", MIC_DEFAULTS, nullptr, nullptr};
