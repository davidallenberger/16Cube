/*
 * Audio processing: executive summary
 *
 * Capture 31,250 samples per second per channel. Every 256 new samples,
 * analyze a 512-sample window for RMS volume and sixteen frequency bands.
 * Source gain/noise floors calibrate the input; shared envelopes shape display
 * levels. HitDetector reports attacks (its low group is the published kick).
 * BeatTracker estimates BPM and a beat grid from the linear bands and the
 * kick band's power rises.
 *
 * UART sends snapshots at nominal 60 Hz: volume, spectrum, kicks, general
 * attack count/strength/band mask, and tempo/phase/confidence/status. Pending
 * attacks are retained between sends. The renderer chooses artistic thresholds,
 * cooldowns and visual peak holds. Tempo uses history-based phase alignment and
 * lock hysteresis, but half/double-time ambiguity and tempo ramps remain limits.
 * Both boards must run the same CubinaWire::VERSION (SharedProtocol.h).
 * No raw audio crosses UART. Slow AGC scales display levels only; musical-structure classification is absent.
 *
 * Animations use one render-side AudioFrame, not this wire payload: flat
 * volume/band values, bassKick/midAttack/highAttack and usable BPM, with
 * beatPulse(N)/beatAngle(N) helpers. The adapter owns event retention,
 * freshness and musical-clock smoothing; effects do not decode packet flags.
 */
 
/*
 * Audio processing primer: from waveform to animation payload
 *
 * This is our Cubina audio contract. It describes the common RMS/float FFT
 * implementation and how its AudioPayload summary reaches the renderer.
 *
 * 1. Three clocks of work, not one
 *
 * The selected ADC/microphone produces 31,250 measurements per second per
 * channel. That is the waveform sample rate, not an LED update rate.
 * AudioProcessor::processHop() reads 256 new samples per channel: 8.192 ms of sound.
 * AudioAnalysis::OverlapWindow retains the previous 256 samples, creating a
 * 512-sample analysis window: 16.384 ms. Adjacent windows overlap by 50%.
 * First publication requires two complete reads; we do not invent half a
 * window by padding startup data with zeros.
 *
 * UARTSender independently sends the latest complete summary at nominal 60 Hz
 * (one update every 16.667 ms). The render board independently displays at
 * up to 60 FPS. These tasks do not share phase or synchronized clocks.
 * The waveform stays here; only its compact summary crosses UART. Not every
 * intermediate FFT result is transmitted. Smoothing carries prior results
 * forward, but is not an exact average bounded by an LED frame interval.
 *
 * 2. What a sample number means
 *
 * I2S provides signed 32-bit containers with the audio in the upper bits.
 * Each channel is converted separately to float by dividing by 2147483648.0f.
 * A full-scale positive/negative peak is then approximately +1/-1.
 * We do not sum channels before measuring them: opposite-polarity stereo
 * signals could cancel even though both channels contain substantial sound.
 * float arithmetic also avoids the cost of software double arithmetic in the
 * FFT on the original ESP32. Slot diagnostics may still use double at their
 * much slower debug cadence; that is not the FFT hot path.
 *
 * 3. Overall volume: A measurement of waveform level
 *
 * Over the full 512-sample window, remove each channel's mean/DC offset, square
 * its remaining values, and average those squares. This is channel power.
 * For stereo, average left power and right power, then take the square root:
 *
 *     RMS = sqrt((leftPower + rightPower) / 2)
 *
 * For mono, use the one channel's power. The implementation duplicates that
 * channel internally, yielding the same formula/result. One silent stereo
 * channel reads about 0.707 times two equally strong channels: this is the
 * chosen stereo-average convention, not phase cancellation.
 *
 * RMS is waveform level, not perceived loudness, sound-pressure level, or dB.
 * Crucially, spectrum EQ, band widths, and spectrum gamma do not change volume.
 *
 * 4. The common calibration/gate path
 *
 * Mic and ADC use the same processing. uiInputGainMic/uiInputGainADC calibrate
 * their different electrical levels. uiMasterSensitivity multiplies either.
 * uiNoiseFloorRMSMic/uiNoiseFloorRMSADC gate quiet input using its raw RMS,
 * before display gain. Below the selected threshold, display targets are zero.
 * This gate does not identify mains hum or selectively remove a frequency.
 *
 * Let scale = 255 * masterSensitivity * sourceGain / uiFullScaleRMS.
 * volumeInputFloat = measuredRMS * scale * AGC factor (4b) when the gate is open,
 * else zero.
 * That diagnostic VIn is allowed above 255 so overdriving the display is visible.
 * volumeRawFloat is limited to 0..255 before smoothing for both sources.
 * There is no hidden above-255 envelope and no fabricated minimum average.
 * Increasing these gains changes the visuals, never the speakers or ADC range.
 * The old FFT-sum gain numbers have different units and cannot be copied here.
 *
 * 4b. Automatic gain control (uiAutoGain, default on)
 *
 * AutoGain tracks the loud end of the recent music and multiplies scale by
 * the factor that brings it to referenceRms: fast when the source gets louder,
 * 0.3 dB/s when it gets quieter, frozen in silence, limited to +18/-30 dB.
 * Only volume and band display levels use it. Kicks, attacks and tempo do not.
 *
 * 5. Frequency analysis: what the FFT index means
 *
 * The FFT analyzes one 16.384-ms piece of sound. Its frequency positions are
 * spaced by sampleRate / windowLength = 31250 / 512 = 61.035 Hz.
 * Index 1 corresponds to one oscillation in that window (about 61 Hz), index
 * 2 to two oscillations (122 Hz), index 4 to four oscillations (244 Hz), etc.
 * Index 0 describes DC/average voltage and is excluded from musical bands.
 * Sounds between positions contribute too; they do not fall through gaps.
 * The finite window spreads energy between neighboring FFT positions, so
 * these are measurement centers rather than sharp acoustic filter boundaries.
 * A longer window distinguishes nearby frequencies more finely; this short
 * window cannot reliably separate neighboring bass tones such as 50/60 Hz.
 *
 * We select the higher-power channel over each complete window for one FFT.
 * That prevents stereo cancellation without doubling FFT work. It can omit
 * content exclusive to the quieter channel; it is not a full stereo spectrum.
 * The selected channel can change on subsequent windows. Both channels still
 * contribute to overall volume and to their independent kick detectors.
 *
 * Copy the selected DC-removed waveform into the FFT working array. Apply a
 * cached Hamming window to reduce boundary leakage, compute ArduinoFFT<float>,
 * then convert complex results to magnitudes. The original overlap histories
 * are separate, so modifying FFT storage cannot corrupt the next window.
 *
 * AudioAnalysis::BandEdges groups positive FFT positions into sixteen bands,
 * from the first useful slot near 61 Hz to the upper spectrum. For each band,
 * sum squared magnitudes, normalize for FFT length/window power, and take
 * the square root. This is an approximate band RMS, not calibrated loudness.
 * Multiply by the common scale and binEQ[band], limit to 0..255, then apply
 * uiSpectrumGamma (0.60 initially) to lift weaker display levels. Gamma is
 * display compression, not AGC; zero remains zero. Then smooth the band.
 * AutoGain (section 4b above) multiplies the common scale for volume and bands.
 *
 * 6. Smoothing: what the three volumes and sixteen bands represent
 *
 * The attack/release controls are milliseconds. Each update uses the audio
 * hop duration (8.192 ms), not the render interval or UART interval:
 *
 *     weight = 1 - exp(-hopSeconds / timeConstantSeconds)
 *     level = previous + weight * (target - previous)
 *
 * Choose the attack constant when rising, release when falling. With current
 * defaults the envelope closes about 63% of a sustained difference in 16 ms
 * while rising, or 50 ms while falling. It does not wait that long to respond.
 * sampleAvg uses an 800-ms constant in both directions. A continuity gap resets
 * history/envelopes rather than pretending missing audio was captured.
 *
 * Payload fields (all display levels below are encoded bytes, 0..255):
 *   mode          Which converter: 1 microphone, 2 PCM1808 line input.
 *   volumeRaw     Current full-window RMS, calibrated and limited.
 *   volumeSm      That bounded volume through attack/release smoothing.
 *   sampleAvg     Slower average of the same bounded volume.
 *   fftResult[16] Calibrated/compressed/smoothed band levels, low to high.
 *   beat          Whether an acquisition kick event awaits this publication.
 *   tempoBpm100   Estimated musical tempo * 100; zero before an estimate.
 *   tempoPhase    Position within the predicted beat, 0..65535.
 *   tempoConfidence Heuristic rhythm confidence, 0..255 (not probability).
 *   tempoFlags    Audio-active and rhythm-locked bits; separate from kicks.
 *
 * A field called Raw is unsmoothed display level, not a raw PCM sample.
 * A frequency band's number identifies its range; its value identifies its
 * strength. 128 means midway up this encoded scale, not half acoustic energy.
 *
 * 7. Kicks
 *
 * Each new normalized sample also feeds a 40-100 Hz kick-band power tracker
 * per channel (reused overlap samples never enter it twice); its power rises
 * guide the beat clock's phase. Published kicks are HitDetector's low-group
 * hits.
 *
 * recordKickEvent() increments beatCount and sets beatPending. Publication
 * carries the byte flag and cumulative count; beatPending is then cleared.
 * The count can preserve an event occurring between UART sends even when the
 * latest byte flag has returned to zero. The render board reports a pending
 * event once; several between two frames still merge into one.
 *
 * 8. Publication, packet labels, and failure behavior
 *
 * CommandState::publishAudio() copies the completed payload/count under its
 * mutex and records local publication time. UARTSender takes a latest-state
 * snapshot without holding that mutex during transmission. SharedProtocol
 * encodes the payload field by field (CubinaWire::AUDIO_BYTES): display levels,
 * kick count, tempo, attacks, musical structure, phrase and voice.
 * The outer header includes version/type, demanded mode, readiness, boot
 * session, mode revision, sequence, and capturedMs. COBS frames it and CRC-16
 * checks integrity. The inner source label mode is not the outer Mode enum.
 *
 * A failed/partial read is not FFT input: discard continuity, reset filters
 * and envelopes, and rebuild a full window. Source changes reset these too.
 *
 * Health samples/s reports samples processed per channel per elapsed time.
 * WorkMax measures post-read work (including display/publication/debug queue),
 * not the I2S wait or outside polling/yield. ReadErrors counts failed/partial
 * reads. These help validate headroom; they do not detect every DMA overflow
 * or reveal how old already-buffered audio is. Host tests cannot establish
 * actual ESP32 throughput. The design uses no additional processing board.
 *
 * BeatTracker (BeatTracker.h) uses linear band RMS before display
 * EQ/gamma/smoothing. A calibrated volume floor of 5 distinguishes activity
 * from tiny idle noise. Half/double-time ambiguity and long beatless builds
 * remain limitations. WorkMax includes it.
 * AGC (AudioAnalysis::AutoGain) scales display levels only; detectors and the
 * tempo activity floor keep the fixed scale. No spectrum peak holding exists.
 */
#include "AudioProcessor.h"
#include <Arduino.h>
#include <arduinoFFT.h>
#include <math.h>
#include <new>
#include <stdlib.h>
#include "AudioAnalysis.h"
#include "AudioDebug.h"
#include "AudioFeatures.h"
#include "AudioTuning.h"
#include "BeatTracker.h"
#include "Calibration.h"
#include "CommandState.h"
#include "HitDetector.h"
#include "I2SInput.h"
#include "KickBand.h"
#include "LevelMeter.h"
#include "PhraseTracker.h"
#include "StrongBeatTracker.h"
#include "VoiceTracker.h"

namespace {
    using AudioAnalysis::HopSamples;
    using AudioAnalysis::HopSeconds;
    using AudioAnalysis::SampleRate;
    using AudioAnalysis::SpectrumBands;
    using AudioAnalysis::WindowSamples;

    // ---- The input and its history ----

    const AudioSource *active = nullptr;
    uint32_t settledAt = 0; // Samples before this are the converter waking up.
    AudioHealth audioHealth;

    float hopLeft[HopSamples];
    float hopRight[HopSamples];
    float correctedLeft[HopSamples];
    float correctedRight[HopSamples];
    float gateLeft[HopSamples];
    float gateRight[HopSamples];
    AudioAnalysis::InputCorrection correctionLeft;
    AudioAnalysis::InputCorrection correctionRight;
    AudioAnalysis::OverlapWindow audioWindow; // Input-corrected.
    AudioAnalysis::OverlapWindow rawWindow;   // Always uncorrected: logged InRMS and calibration fit.

    // The silence gate listens above ~150 Hz (uncorrected). Measured: in
    // silence the receiver chain emits short ~60 Hz rumble bursts up to about
    // -64 dBFS that would otherwise open the gate (and wake the tempo clock),
    // while music always has content above 150 Hz, even in breakdowns.
    constexpr float GATE_HIGHPASS_HZ = 150.0f;
    BassBiquad gateHighpassLeft;
    BassBiquad gateHighpassRight;
    AudioAnalysis::OverlapWindow gateWindow;

    // The kick fundamental's band (below most bass notes): its power rises tell
    // beat from off-beat. Stereo runs one per channel and averages the rises.
    constexpr float KICK_PHASE_LOW_HZ = 40.0f;
    constexpr float KICK_PHASE_HIGH_HZ = 100.0f;
    BassKickDetector kickPhaseLeft;
    BassKickDetector kickPhaseRight;

    AudioAnalysis::SpectrumWindow spectrumWindow;
    float vReal[WindowSamples]; // After the FFT: the magnitudes.
    float vImag[WindowSamples];
    ArduinoFFT<float> FFT(vReal, vImag, WindowSamples, SampleRate);

    // ---- Display levels ----

    AudioAnalysis::AutoGain autoGain;
    float volumeSmFloat = 0.0f;
    float sampleAvgFloat = 0.0f;
    float binSm[SpectrumBands] = {};

    // ---- Rhythm, structure and voice ----

    // The three large trackers live on the heap, allocated once. If that ever
    // fails, what they would have found is sent as unknown.
    BeatTracker *beatTracker = nullptr;     // Tempo, phase and lock; ~10 KB.
    PhraseTracker *phraseTracker = nullptr; // Beat in an 8-beat phrase; ~0.8 KB.
    VoiceTracker *voiceTracker = nullptr;   // Voice level and syllables; ~1.4 KB.
    HitDetector hitDetector;
    AudioFeatures audioFeatures;   // Song intensity and presence, before AGC.
    StrongBeatTracker strongBeats; // Strong (1/3) vs weak (2/4) beats.

    constexpr uint32_t KICK_LED_HOLD_MS = 80;
    uint32_t attackCount = 0; // General attacks this boot; independent of kicks.
    uint32_t beatCount = 0;   // Kicks this boot.
    uint32_t lastBeatEventMs = 0;
    bool beatPending = false; // Cleared once published.
    uint8_t syllableCount = 0;

    // What one hop measured. Kept after the hop for the host replay's logs.
    struct Hop {
        float inputRms;    // Uncorrected.
        float measuredRms; // With the input correction, if any.
        float gateRms;     // Above GATE_HIGHPASS_HZ.
        const float *correction; // Gain per band, or null.
        float bands[SpectrumBands]; // Linear and uncorrected: rhythm listens to these.
        bool audible;       // Above the source's noise floor.
        bool rhythmAudible; // Loud enough to look for a beat.
        float volumeInput;  // Display volume before its 0..255 limit.
        float volumeTarget; // ... and after it.
        float kickRise;
        HitDetector::Result hit;
        float voice; // Sent or not.

        float correctedBand(unsigned band) const {
            return correction ? bands[band] * correction[band] : bands[band];
        }
    };
    Hop lastHop = {};

    uint8_t toByte(float unit) { return uint8_t(lroundf(fminf(1.0f, fmaxf(0.0f, unit)) * 255.0f)); }

    // ---- Starting over ----

    template <class Tracker> void allocateOnce(Tracker *&tracker, const char *name) {
        if (tracker) {
            return;
        }
        void *memory = malloc(sizeof(Tracker));
        tracker = memory ? new (memory) Tracker() : nullptr;
        if (!tracker) {
            Serial.printf("%s: %u-byte allocation failed; it stays unknown\n", name,
                          unsigned(sizeof(Tracker)));
        }
    }

    // Never combine samples from different sources or across a gap.
    void resetHistory() {
        audioWindow.reset();
        rawWindow.reset();
        gateWindow.reset();
        gateHighpassLeft.configure(SampleRate, GATE_HIGHPASS_HZ, true);
        gateHighpassRight.configure(SampleRate, GATE_HIGHPASS_HZ, true);
        AudioProcessor::inputCorrectionChanged();
        kickPhaseLeft.begin(SampleRate, KICK_PHASE_LOW_HZ, KICK_PHASE_HIGH_HZ);
        kickPhaseRight.begin(SampleRate, KICK_PHASE_LOW_HZ, KICK_PHASE_HIGH_HZ);
        if (beatTracker) beatTracker->reset();
        if (phraseTracker) phraseTracker->reset();
        if (voiceTracker) voiceTracker->reset();
        hitDetector.reset();
        audioFeatures.reset();
        strongBeats.reset();
        volumeSmFloat = 0.0f;
        sampleAvgFloat = 0.0f;
        for (float &level : binSm) {
            level = 0.0f;
        }
    }

    // For another source, also its settings, gain and health counters.
    void resetForSource() {
        allocateOnce(beatTracker, "Beat clock");
        allocateOnce(phraseTracker, "Phrase");
        allocateOnce(voiceTracker, "Voice");
        if (phraseTracker) phraseTracker->settings = uiPhraseSettings;
        if (voiceTracker) voiceTracker->settings = uiVoiceSettings;
        hitDetector.settings = uiHitSettings;
        audioFeatures.settings = uiFeatureSettings;
        resetHistory();
        autoGain.reset(uiAutoGainSettings);
        audioHealth = {};
        audioHealth.startedMs = millis();
        beatPending = false;
    }

    // ---- One hop, step by step ----

    // Spread the converter's words over the three windows. False until the
    // windows are full.
    bool addSamples(const int32_t *words) {
        const size_t channels = active->converter.channels;
        const bool stereo = channels == 2;
        for (size_t i = 0; i < HopSamples; ++i) {
            // Converting each channel on its own avoids integer overflow/mixing.
            hopLeft[i] = float(words[i * channels]) / 2147483648.0f;
            hopRight[i] = stereo ? float(words[i * channels + 1]) / 2147483648.0f : hopLeft[i];
            kickPhaseLeft.processSample(hopLeft[i]);
            if (stereo) {
                kickPhaseRight.processSample(hopRight[i]);
            }
            // Run the correction continuously so its one-sample history is valid
            // the moment a calibration command turns it on.
            correctedLeft[i] = correctionLeft.process(hopLeft[i]);
            correctedRight[i] = stereo ? correctionRight.process(hopRight[i]) : correctedLeft[i];
            gateLeft[i] = gateHighpassLeft.process(hopLeft[i]);
            gateRight[i] = stereo ? gateHighpassRight.process(hopRight[i]) : gateLeft[i];
        }
        const bool correcting = uiInputCorrectionHz > 0.0f;
        rawWindow.appendHop(hopLeft, hopRight, stereo);
        gateWindow.appendHop(gateLeft, gateRight, stereo);
        return audioWindow.appendHop(correcting ? correctedLeft : hopLeft,
                                     correcting ? correctedRight : hopRight, stereo);
    }

    // RMS gain of the input correction over each display band's FFT slots.
    // Recomputed only when the corner changes (profile load or serial command).
    const float *correctionBandGain(float cornerHz) {
        static float cachedHz = -1.0f;
        static float inverse[SpectrumBands];
        if (cornerHz != cachedHz) {
            const float pole = cornerHz > 0.0f ? expf(-6.283185307f * cornerHz / float(SampleRate)) : 0.0f;
            const float scale = 1.0f / (1.0f - pole);
            for (unsigned band = 0; band < SpectrumBands; ++band) {
                float power = 0.0f;
                unsigned slots = 0;
                const unsigned end = AudioAnalysis::BandEdges[band + 1];
                for (unsigned slot = AudioAnalysis::BandEdges[band]; slot < end; ++slot) {
                    const float w = 6.283185307f * slot / float(WindowSamples);
                    power += scale * scale * (1.0f - 2.0f * pole * cosf(w) + pole * pole);
                    ++slots;
                }
                inverse[band] = sqrtf(max(1.0e-12f, power / max(1u, slots)));
            }
            cachedHz = cornerHz;
        }
        return inverse;
    }

    // Levels and spectrum of the full window.
    //
    // RMS uses both channel powers. The spectrum uses one intact dominant
    // channel per complete window, so we still perform only one float FFT.
    // The FFT always runs on the uncorrected window; the treble correction
    // is applied to the display bands as a per-band gain. Rhythm, attacks and
    // calibration then see the same spectrum with the correction on or off.
    // (Running the FFT on the corrected window changed which channel was
    // dominant and jittered bands +/-20-30% per frame, which cut BPM accuracy
    // on the replay: Lay Low 99% -> 82%, Levels 88% -> 76%.)
    // Gate and activity floor use the uncorrected input: the correction lifts
    // high-frequency hiss by up to ~30 dB, which must not open the gate.
    void measureWindow() {
        const bool correcting = uiInputCorrectionHz > 0.0f;
        lastHop.inputRms = rawWindow.copyForFFT(vReal, vImag);
        lastHop.measuredRms = correcting ? audioWindow.rms() : lastHop.inputRms;
        lastHop.gateRms = gateWindow.rms();
        lastHop.correction = correcting ? correctionBandGain(uiInputCorrectionHz) : nullptr;
        spectrumWindow.apply(vReal);
        FFT.compute(FFTDirection::Forward);
        FFT.complexToMagnitude();
        for (unsigned band = 0; band < SpectrumBands; ++band) {
            lastHop.bands[band] = spectrumWindow.bandRMS(vReal, band);
        }
        lastHop.audible = (!isnan(lastHop.measuredRms) && !isinf(lastHop.measuredRms)) &&
                      lastHop.gateRms > max(0.0f, active->noiseFloor);
    }

    // Volume and bands as the cube shows them, 0..255.
    void fillDisplayLevels(AudioPayload &payload) {
        const float sensitivity = max(0.0f, uiMasterSensitivity) * max(0.0f, active->inputGain);
        const float scale = 255.0f * sensitivity / max(0.000001f, uiFullScaleRMS);
        // AGC scales display levels only; detectors keep the fixed scale.
        // Always track, so turning AGC on needs no settling delay.
        const float trackedGain =
            autoGain.update(lastHop.measuredRms, lastHop.audible, HopSeconds, uiAutoGainSettings);
        const float displayScale = scale * (uiAutoGain ? trackedGain : 1.0f);

        lastHop.volumeInput = lastHop.audible ? lastHop.measuredRms * displayScale : 0.0f;
        lastHop.volumeTarget = AudioAnalysis::boundedLevel(lastHop.volumeInput);
        volumeSmFloat = AudioAnalysis::smoothLevel(volumeSmFloat, lastHop.volumeTarget, HopSeconds,
                                                   uiVolumeAttackMs, uiVolumeReleaseMs);
        sampleAvgFloat = AudioAnalysis::smoothLevel(sampleAvgFloat, lastHop.volumeTarget, HopSeconds,
                                                    uiAverageMs, uiAverageMs);
        payload.volumeRaw = uint8_t(lroundf(lastHop.volumeTarget));
        payload.volumeSm = uint8_t(lroundf(volumeSmFloat));
        payload.sampleAvg = uint8_t(lroundf(sampleAvgFloat));

        for (unsigned band = 0; band < SpectrumBands; ++band) {
            float level =
                lastHop.audible ? lastHop.correctedBand(band) * displayScale * max(0.0f, binEQ[band]) : 0.0f;
            // Bound before smoothing: no invisible state above 255.
            level = AudioAnalysis::boundedLevel(level);
            if (level > 0.0f) {
                level = 255.0f * powf(level / 255.0f, max(0.1f, uiSpectrumGamma));
            }
            binSm[band] = AudioAnalysis::smoothLevel(binSm[band], level, HopSeconds, uiBandAttackMs,
                                                     uiBandReleaseMs);
            payload.fftResult[band] = uint8_t(binSm[band] < 1.0f ? 0 : lroundf(binSm[band]));
        }

        // Rhythm needs a little more than an open gate, so that a tiny
        // electrical baseline never counts as music.
        lastHop.rhythmAudible = lastHop.audible && lastHop.inputRms * scale >= 5.0f;
    }

    void recordKickEvent(uint32_t nowMs) {
        ++beatCount;
        lastBeatEventMs = nowMs;
        beatPending = true;
    }

    // Hits per frequency group; the low group is the published kick.
    void fillHits(AudioPayload &payload) {
        lastHop.hit = hitDetector.process(lastHop.bands, lastHop.rhythmAudible, HopSeconds);
        if (lastHop.hit.event) {
            ++attackCount;
            payload.attackStrength = uint8_t(lroundf(lastHop.hit.strength * 255.0f));
            payload.attackBands = lastHop.hit.bands();
            if (lastHop.hit.groups & 1u) {
                recordKickEvent(millis());
            }
        }
        payload.attackCount = attackCount;
        payload.beat = beatPending ? 1 : 0;
    }

    // Section intensity and presence: loudness before AGC and the bands with
    // the display's correction, so the shares describe the real spectrum.
    void fillIntensity(AudioPayload &payload) {
        float bands[SpectrumBands];
        for (unsigned band = 0; band < SpectrumBands; ++band) {
            bands[band] = lastHop.correctedBand(band);
        }
        float tonality[AudioFeatures::Groups];
        AudioFeatures::groupTonality(vReal, lastHop.correction, tonality);
        audioFeatures.process(bands, tonality, lastHop.measuredRms, lastHop.audible, lastHop.hit.groups,
                              HopSeconds);
        const auto &features = audioFeatures.latest();
        payload.intensity = toByte(features.intensity);
        for (unsigned group = 0; group < 3; ++group) {
            payload.presence[group] = toByte(features.presence[group]);
        }
    }

    // Tempo and beat grid, then which beat of the pair and of the phrase it is.
    void fillBeats(AudioPayload &payload) {
        lastHop.kickRise = kickPhaseLeft.takeRise(uiKickMinRMS);
        if (active->converter.channels == 2) {
            lastHop.kickRise = 0.5f * (lastHop.kickRise + kickPhaseRight.takeRise(uiKickMinRMS));
        }
        const BeatTracker::Output rhythm =
            beatTracker ? beatTracker->process(lastHop.bands, lastHop.rhythmAudible, lastHop.kickRise)
                        : BeatTracker::Output();
        payload.tempoBpm100 = uint16_t(lroundf(rhythm.bpm * 100.0f));
        payload.tempoPhase = uint16_t(rhythm.phase * 65536.0f);
        payload.tempoConfidence = uint8_t(lroundf(rhythm.confidence * 255.0f));
        payload.tempoFlags = (lastHop.correction ? CubinaWire::SPECTRUM_CORRECTED : 0) |
                             (rhythm.active ? CubinaWire::AUDIO_ACTIVE : 0) |
                             (rhythm.locked ? CubinaWire::TEMPO_LOCKED : 0);

        payload.beatInPair = CubinaWire::BEAT_IN_PAIR_UNKNOWN;
        payload.beatInPhrase = CubinaWire::BEAT_IN_PHRASE_UNKNOWN;
        const auto pair = strongBeats.process(lastHop.bands, rhythm.phase, rhythm.bpm, rhythm.active,
                                              HopSeconds);
        if (pair.known && rhythm.locked) {
            payload.beatInPair = pair.beatInPair;
            payload.pairConfidence = uint8_t(lroundf(fmaxf(1.0f, pair.confidence * 255.0f)));
        }
        if (!phraseTracker) {
            return;
        }
        const auto phrase = phraseTracker->process(
            lastHop.bands, HopSeconds, strongBeats.counting(), strongBeats.beatIndex(),
            strongBeats.beatStarted(), pair.known, pair.beatInPair, rhythm.bpm);
        if (uiPhrase && phrase.known && rhythm.locked) {
            payload.beatInPhrase = phrase.beatInPhrase;
            payload.phraseConfidence = phrase.anchored ? 255 : 128;
            // One answer for strong beats: the phrase's (it agrees with the
            // strong/weak tracker until a section change overrides it).
            payload.beatInPair = phrase.beatInPhrase % 2;
            if (payload.pairConfidence == 0) payload.pairConfidence = 1;
        }
        if (uiSections) {
            payload.sectionCount = uint8_t(phraseTracker->sections());
        }
    }

    // After fillBeats(): it uses the tempo. Runs every hop, so switching it on
    // needs no settling.
    void fillVoice(AudioPayload &payload) {
        if (voiceTracker) {
            const VoiceTracker::Result voice =
                voiceTracker->process(vReal, lastHop.correction, float(payload.tempoBpm100) / 100.0f);
            lastHop.voice = voice.voice;
            if (uiVoice && lastHop.rhythmAudible) {
                payload.voice = toByte(voice.voice);
                if (voice.syllable) ++syllableCount;
            }
        }
        payload.syllableCount = syllableCount;
    }

    void showOnMeter(const AudioPayload &payload) {
        const bool kick = beatCount > 0 && uint32_t(millis() - lastBeatEventMs) < KICK_LED_HOLD_MS;
        LevelMeter::show(payload.volumeSm, kick && uiMasterSensitivity > 0.0f);
    }

    // Bands as the display uses them, so calibrate.py's flatness check sees the
    // correction ("set corr_hz 0" measures the raw response). The RMS stays the
    // uncorrected input: the corner fit and tone-presence check rely on that.
    void measureForCalibration(const AudioPayload &payload) {
        float bands[SpectrumBands];
        for (unsigned band = 0; band < SpectrumBands; ++band) {
            bands[band] = lastHop.correctedBand(band);
        }
        if (Calibration::meter.add(lastHop.inputRms, lastHop.gateRms, bands, payload.volumeRaw,
                                   payload.fftResult, HopSeconds)) {
            Calibration::reportMeasurement();
        }
    }

    void queueDebugLine(const int32_t *words, const AudioPayload &payload) {
        if (!AudioDebug::due()) {
            return;
        }
        AudioDebug::queue({words, HopSamples, active->converter.channels, payload, active->inputGain,
                           uiAutoGain ? autoGain.gainDb() : 0.0f, lastHop.volumeInput, lastHop.inputRms,
                           kickPhaseLeft.rms(), beatCount, audioHealth});
        audioHealth.windowWorkUs = 0;
    }
} // namespace

bool AudioProcessor::start(const AudioSource &source) {
    active = &source;
    resetForSource();
    if (!I2SInput::open(source.converter)) {
        return false;
    }
    // Keep reading while the converter resets and fades in; processHop() throws
    // those samples away.
    settledAt = millis() + 500;
    Serial.printf("FFT: %u samples (16.384 ms), hop=%u samples (8.192 ms), 50%% overlap\n",
                  unsigned(WindowSamples), unsigned(HopSamples));
    return true;
}

void AudioProcessor::stop() {
    I2SInput::close();
    active = nullptr;
}

void AudioProcessor::inputCorrectionChanged() {
    correctionLeft.configure(uiInputCorrectionHz);
    correctionRight.configure(uiInputCorrectionHz);
}

void AudioProcessor::pairCuesChanged() {
    strongBeats.settings = uiPairNew ? StrongBeatTracker::Settings() : StrongBeatTracker::bassAndMidOnly();
}

void AudioProcessor::processHop() {
    if (!active || !I2SInput::ready()) {
        delay(1); // The failure was logged; buttons still work.
        return;
    }
    int32_t words[HopSamples * 2] = {};
    if (!I2SInput::read(words, HopSamples)) {
        // A gap: start the history over. A kick waiting to be sent is kept.
        resetHistory();
        ++audioHealth.readErrors;
        return;
    }
    if (int32_t(millis() - settledAt) < 0) {
        return;
    }

    const uint32_t workStart = micros();
    if (audioHealth.hops == 0) {
        // Begin throughput accounting after startup settling, not before it.
        audioHealth.startedMs = millis() - 8;
    }
    ++audioHealth.hops;
    if (!addSamples(words)) {
        return;
    }

    AudioPayload payload = {};
    payload.mode = uint8_t(active->mode);
    measureWindow();
    fillDisplayLevels(payload);
    fillHits(payload);
    fillIntensity(payload);
    fillBeats(payload);
    fillVoice(payload);

    showOnMeter(payload);
    // UARTSender picks up the latest result on its own schedule.
    CommandState::publishAudio(payload, beatCount);
    beatPending = false;
    measureForCalibration(payload);
    queueDebugLine(words, payload);

    // Everything but the wait for samples and the task's other polling.
    const uint32_t workUs = uint32_t(micros() - workStart);
    audioHealth.maxWorkUs = max(audioHealth.maxWorkUs, workUs);
    audioHealth.windowWorkUs = max(audioHealth.windowWorkUs, workUs);
}
