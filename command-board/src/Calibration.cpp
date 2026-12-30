#include "Calibration.h"
#include "AudioDebug.h"
#include "AudioProcessor.h"
#include "AudioTuning.h"
#include <Preferences.h>
#include <stdio.h>
#include <string.h>

AudioAnalysis::CalibrationMeter Calibration::meter;

namespace {
    constexpr const char *ASSIGNMENTS = "cubina-audio"; // Settings namespace: source -> profile.
    const AudioSource *current = nullptr;
    char profileName[Calibration::PROFILE_NAME_BYTES] = "";

    // With no source selected, the values shown are the line input's.
    const AudioSource &shown() { return current ? *current : AudioSources::LineInput; }

    CalibrationValues valuesInUse() {
        return {shown().noiseFloor, uiInputCorrectionHz, uiAutoGainSettings.referenceRms, uiKickMinRMS};
    }
    void apply(const CalibrationValues &v) {
        shown().noiseFloor = v.gateRms;
        uiInputCorrectionHz = v.correctionHz;
        uiAutoGainSettings.referenceRms = v.agcReference;
        uiKickMinRMS = v.kickMinRms;
        AudioProcessor::inputCorrectionChanged();
    }

    struct ProfileSpace {
        char name[16];
        explicit ProfileSpace(const char *profile) { snprintf(name, sizeof(name), "cal-%s", profile); }
    };

    // Load the named profile's stored values, or the source's defaults.
    void loadNamed(const char *name) {
        CalibrationValues v = shown().defaults;
        Preferences prefs;
        const bool stored = prefs.begin(ProfileSpace(name).name, true);
        if (stored) {
            v.gateRms = prefs.getFloat("gate", v.gateRms);
            v.correctionHz = prefs.getFloat("corr_hz", v.correctionHz);
            v.agcReference = prefs.getFloat("agc_ref", v.agcReference);
            v.kickMinRms = prefs.getFloat("kick_min", v.kickMinRms);
            prefs.end();
        }
        if (name != profileName) {
            snprintf(profileName, sizeof(profileName), "%s", name);
        }
        apply(v);
        Calibration::print(stored ? "LOADED" : "COMPILED");
    }
}

void Calibration::assign(const AudioSource &source, const char *name) {
    Preferences prefs;
    if (prefs.begin(ASSIGNMENTS, false)) {
        prefs.putString(source.profileKey, name);
        prefs.end();
    }
}
void Calibration::assigned(const AudioSource &source, char *name, size_t size) {
    name[0] = '\0';
    Preferences prefs;
    if (prefs.begin(ASSIGNMENTS, true)) {
        prefs.getString(source.profileKey, name, size);
        prefs.end();
    }
    if (!name[0]) snprintf(name, size, "%s", source.defaultProfile);
}

bool Calibration::measured(const char *name) {
    Preferences prefs;
    if (!prefs.begin(ProfileSpace(name).name, true)) return false;
    const bool found = prefs.getFloat("gate", -1.0f) > 0.0f;
    prefs.end();
    return found;
}

void Calibration::select(const AudioSource *source) {
    current = source;
    profileName[0] = '\0';
    if (!source) {
        return;
    }
    char name[PROFILE_NAME_BYTES];
    assigned(*source, name, sizeof(name));
    loadNamed(name);
}
bool Calibration::selected() { return current != nullptr; }
const char *Calibration::profile() { return profileName; }

void Calibration::useProfile(const char *name) {
    assign(shown(), name);
    loadNamed(name);
}
void Calibration::load() { loadNamed(profileName); }
void Calibration::restoreDefaults() {
    apply(shown().defaults);
    print("VALUES");
}

void Calibration::save() {
    Preferences prefs;
    if (!profileName[0] || !prefs.begin(ProfileSpace(profileName).name, false)) {
        AudioDebug::clear();
        Serial.printf("CAL ERR save failed (select an audio input first)\r\n");
        return;
    }
    const CalibrationValues v = valuesInUse();
    prefs.putFloat("gate", v.gateRms);
    prefs.putFloat("corr_hz", v.correctionHz);
    prefs.putFloat("agc_ref", v.agcReference);
    prefs.putFloat("kick_min", v.kickMinRms);
    prefs.end();
    assign(shown(), profileName);
    print("SAVED");
}

void Calibration::forget() {
    Preferences prefs;
    if (prefs.begin(ProfileSpace(profileName).name, false)) {
        prefs.clear();
        prefs.end();
    }
}

bool Calibration::set(const char *key, float value) {
    CalibrationValues v = valuesInUse();
    if (strcmp(key, "gate") == 0) {
        v.gateRms = constrain(value, 1.0e-6f, 0.01f);
    } else if (strcmp(key, "corr_hz") == 0) {
        v.correctionHz = constrain(value, 0.0f, 15000.0f);
    } else if (strcmp(key, "agc_ref") == 0) {
        v.agcReference = constrain(value, 1.0e-5f, 0.5f);
    } else if (strcmp(key, "kick_min") == 0) {
        v.kickMinRms = constrain(value, 1.0e-6f, 0.05f);
    } else {
        return false;
    }
    apply(v);
    print("VALUES");
    return true;
}

bool Calibration::validName(const char *name) {
    const size_t length = strlen(name);
    if (length == 0 || length >= PROFILE_NAME_BYTES) {
        return false;
    }
    for (size_t i = 0; i < length; ++i) {
        const char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) {
            return false;
        }
    }
    return true;
}

void Calibration::print(const char *what) {
    AudioDebug::clear();
    const CalibrationValues v = valuesInUse();
    Serial.printf("CAL %s profile=%s source=%s gate=%.7f corr_hz=%.1f agc_ref=%.6f kick_min=%.7f\r\n",
                  what, profileName[0] ? profileName : "-", shown().inputName, double(v.gateRms),
                  double(v.correctionHz), double(v.agcReference), double(v.kickMinRms));
}

// All levels in dBFS. "bands" are the analysis band RMS values; "bins" are the
// largest published display bytes.
void Calibration::reportMeasurement() {
    AudioDebug::clear();
    Serial.printf("CAL MEASURE hops=%u rms=%.2f rmsmax=%.2f gate=%.2f gatemax=%.2f vraw=%u bands=",
                  meter.hops, double(meter.rmsDb()), double(meter.rmsMaxDb()), double(meter.gateDb()),
                  double(meter.gateMaxDb()), unsigned(meter.volumeRawMax));
    for (size_t band = 0; band < AudioAnalysis::SpectrumBands; ++band) {
        Serial.printf(band ? ",%.2f" : "%.2f", double(meter.bandDb(band)));
    }
    Serial.printf(" bins=");
    for (size_t band = 0; band < AudioAnalysis::SpectrumBands; ++band) {
        Serial.printf(band ? ",%u" : "%u", unsigned(meter.binMax[band]));
    }
    Serial.printf("\r\n");
}
