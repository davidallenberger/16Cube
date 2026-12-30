#pragma once
#include "AudioAnalysis.h"
#include "AudioSource.h"

// Calibration profiles. A profile describes one hardware configuration: an
// audio source feeding a converter (e.g. "bt-pcm1808": Bluetooth receiver into
// this PCM1808 module; "mic-inmp441"; later "dj-pcm1808"). Each source is
// assigned one profile; selecting the source loads it. Correct per-profile data
// lets one visual tuning serve every configuration.
//
// tools/audio_replay/calibrate.py measures them over USB serial and stores them
// in settings memory under "cal-<name>", so a hardware change needs a rerun,
// not a reflash. Values never saved come from AudioSource.cpp; once a
// configuration is final, copy its values there.
//
// Replies start with "CAL ", which calibrate.py reads. Acquisition task only.
namespace Calibration {
    constexpr size_t PROFILE_NAME_BYTES = 12; // Settings namespaces are <= 15 characters with "cal-".

    // Load the profile assigned to this source, before it is opened. Null: none.
    void select(const AudioSource *source);
    bool selected();
    const char *profile(); // Empty when no source is selected.

    // Any source, selected or not: the profile it will load.
    void assign(const AudioSource &source, const char *name);
    void assigned(const AudioSource &source, char *name, size_t size);
    bool measured(const char *name); // Saved values, not the compiled ones.

    // These need a selected source.
    void useProfile(const char *name); // Assign it to the source and load it.
    void load();
    void save();
    void restoreDefaults(); // In use now; not saved.
    void forget();          // Erase the saved values.
    bool set(const char *key, float value); // gate, corr_hz, agc_ref or kick_min.
    bool validName(const char *name);

    void print(const char *what); // "CAL <what> profile=... gate=..."

    // Timed measurement, reported in one "CAL MEASURE" line.
    extern AudioAnalysis::CalibrationMeter meter;
    void reportMeasurement();
}
