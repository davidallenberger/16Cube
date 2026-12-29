#pragma once
#include "AudioAnalysis.h"
#include "AudioFeatures.h"
#include "HitDetector.h"
#include "PhraseTracker.h"
#include "VoiceTracker.h"

// Every control over how sound becomes display levels and events. They change
// the visuals only, never the speakers or the converter's range.
//
// Readings are normalized: 1.0 is the converter's full-scale peak.

// Sensitivity: the master and one multiplier per converter.
extern float uiMasterSensitivity;
extern float uiInputGainADC;
extern float uiInputGainMic;
// At unity gain, this RMS maps to 255. Adjust the source gain first.
extern float uiFullScaleRMS;
// Below these the input counts as silence.
extern float uiNoiseFloorRMSADC;
extern float uiNoiseFloorRMSMic;
extern float uiSpectrumGamma; // Lifts weaker bands; 1 is off.

// Smoothing of the volume, the bands and the slow average.
extern float uiVolumeAttackMs;
extern float uiVolumeReleaseMs;
extern float uiBandAttackMs;
extern float uiBandReleaseMs;
extern float uiAverageMs;
extern float binEQ[16];

// Automatic gain control for display levels (volume and bands) only. The
// reference is the loud-section RMS that, with the settings above, gives the
// look the effects were tuned for. false leaves AGC out (tests).
extern bool uiAutoGain;
extern AudioAnalysis::AutoGain::Settings uiAutoGainSettings;

// Corner of the converter module's measured input low-pass (see
// AudioAnalysis::InputCorrection). 0 for a flat module. Kicks and the silence
// gate always use the uncorrected input.
extern float uiInputCorrectionHz;

// Kick-band floor: independent of visual gain and display compression.
// Calibrate in silence.
extern float uiKickMinRMS;

// Applied whenever a source starts.
extern HitDetector::Settings uiHitSettings;
extern PhraseTracker::Settings uiPhraseSettings;
extern VoiceTracker::Settings uiVoiceSettings;
extern AudioFeatures::Settings uiFeatureSettings;

// Serial switches, to compare with and without. Off sends "unknown" or zero;
// the trackers keep running.
extern bool uiPairNew;  // Strong/weak beats with the treble backbeat cues.
extern bool uiPhrase;   // The beat's place in an 8-beat phrase.
extern bool uiVoice;    // Voice level and syllables.
extern bool uiSections; // Section-change count (off: cards never restart on a drop).
