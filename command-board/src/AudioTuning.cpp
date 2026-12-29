#include "AudioTuning.h"

float uiMasterSensitivity = 1.0f;
float uiInputGainADC = 1.0f;
float uiInputGainMic = 4.0f;

// Starting values, not measured properties of any source.
float uiFullScaleRMS = 0.02f;
// Measured: the Bluetooth receiver idle hiss/hum reaches ~1.3e-4 RMS;
// the quietest musical passage at the usual volume is ~8e-4. Gate between.
float uiNoiseFloorRMSADC = 0.0002f;
float uiNoiseFloorRMSMic = 0.00010f;
float uiSpectrumGamma = 0.60f;

float uiVolumeAttackMs = 16.0f;
float uiVolumeReleaseMs = 50.0f;
float uiBandAttackMs = 16.0f;
float uiBandReleaseMs = 50.0f;
float uiAverageMs = 800.0f;
float binEQ[16] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

bool uiAutoGain = true;
AudioAnalysis::AutoGain::Settings uiAutoGainSettings;
float uiInputCorrectionHz = 235.0f;
float uiKickMinRMS = 0.0003f;

HitDetector::Settings uiHitSettings;
PhraseTracker::Settings uiPhraseSettings;
VoiceTracker::Settings uiVoiceSettings;
AudioFeatures::Settings uiFeatureSettings;

bool uiPairNew = true;
bool uiPhrase = true;
bool uiVoice = true;
bool uiSections = true;
