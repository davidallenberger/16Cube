// The audio deck's shared state (see AudioCards.h).
#include "AudioCards.h"

namespace AudioCards {
    CubeLightAudio sharedCubeLight;
    SongRange sharedSongRange;
}
using namespace AudioCards;

namespace {
    uint32_t sharedLastMs = 0, sharedLoudMs = 0;
    bool sharedStarted = false;
    CubinaWire::Mode sharedSource = CubinaWire::Mode::Animation;
}

void Audio::keepAudioState() {
    const uint32_t now = millis();
    if (sharedStarted && uint32_t(now - sharedLastMs) < 5) return; // Once per frame.
    const auto audio = RemoteInputs::audio();
    const CubinaWire::Mode source = RemoteInputs::control().mode;
    if (audio.volumeSm > 0) sharedLoudMs = now;
    const bool stale = !sharedStarted || uint32_t(now - sharedLastMs) > 1000 || source != sharedSource ||
                       uint32_t(now - sharedLoudMs) > 3000;
    if (stale) {
        sharedCubeLight = CubeLightAudio{};
        sharedSongRange = SongRange{};
        sharedLastMs = now;
        sharedLoudMs = now;
    }
    const float dt = fminf(0.1f, float(uint32_t(now - sharedLastMs)) / 1000.0f);
    sharedCubeLight.update(audio, now, dt);
    if (audio.volumeSm > 2) sharedSongRange.update(float(audio.volumeSm), dt);
    sharedLastMs = now;
    sharedSource = source;
    sharedStarted = true;
    debugIfQuiet(); // Every card shows the current BPM.
}
