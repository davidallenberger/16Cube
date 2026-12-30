#include "SoundInput.h"
#include "Calibration.h"
#include <Preferences.h>
#include <string.h>

namespace {
    using CubinaWire::InputId;
    struct Row {
        InputId input;
        const AudioSource &source;
        const char *profile;
    };
    const Row ROWS[] = {
        {InputId::Bluetooth, AudioSources::LineInput, "bt-pcm1808"},
        {InputId::Cable, AudioSources::LineInput, "mac-pcm1808"},
        {InputId::Player, AudioSources::SongPlayer, "dfp-pcm1808"},
        {InputId::Microphone, AudioSources::Microphone, "mic-inmp441"},
    };
    constexpr const char *SPACE = "cubina-input";
    const AudioSource *source = &AudioSources::LineInput;

    const Row *find(InputId input) {
        for (const Row &row : ROWS) {
            if (row.input == input) return &row;
        }
        return nullptr;
    }
}

void SoundInput::begin() {
    Preferences prefs;
    if (!prefs.begin(SPACE, true)) return; // Never chosen: the line input.
    const Row *row = find(InputId(prefs.getUChar("input", 0)));
    prefs.end();
    if (row) source = &row->source;
}

const AudioSource &SoundInput::chosen() { return *source; }

const AudioSource *SoundInput::choose(InputId input) {
    const Row *row = find(input);
    if (!row) return nullptr;
    source = &row->source;
    Calibration::assign(*source, row->profile);
    Preferences prefs;
    if (prefs.begin(SPACE, false)) {
        prefs.putUChar("input", uint8_t(input));
        prefs.end();
    }
    return source;
}

InputId SoundInput::of(const AudioSource &from) {
    char profile[Calibration::PROFILE_NAME_BYTES];
    Calibration::assigned(from, profile, sizeof(profile));
    for (const Row &row : ROWS) {
        if (&row.source == &from && strcmp(row.profile, profile) == 0) return row.input;
    }
    return InputId::Other;
}

bool SoundInput::measured(const AudioSource &from) {
    char profile[Calibration::PROFILE_NAME_BYTES];
    Calibration::assigned(from, profile, sizeof(profile));
    return Calibration::measured(profile);
}
