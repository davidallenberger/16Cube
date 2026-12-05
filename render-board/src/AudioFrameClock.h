#pragma once

// INTERNAL render adapter. Animation files include AudioFrame.h through
// UARTReceiver.h instead of this file. All interpretation of wire timing and
// retained events belongs here; no animation should repeat these decisions.
#include "AudioFrame.h"
#include "SharedProtocol.h"
#include <math.h>

namespace RemoteInputs {
    namespace Detail {
        // Section scale settings (2026-11-29). Replay on four songs: drops
        // read intensity ~200-240, breakdowns ~30-65 (see docs/history/AUDIO_ROUTINE_REVIEW.md,
        // "Section scale"). Tests and render_replay may switch it off.
        struct SectionScale {
            bool enabled = true;
            float knee = 180.0f;    // Intensity (0..255) at and above which nothing changes.
            float minimum = 0.45f;  // Scale at intensity 0; never dark from this alone.
            float floorLevel = 16.0f; // Levels at or below this are never reduced.
        };
        inline SectionScale &sectionScale() {
            static SectionScale settings;
            return settings;
        }

        class AudioFrameClock {
          public:
            void reset() {
                *this = AudioFrameClock();
            }

            AudioFrame update(const AudioPayload &payload, bool fresh, uint32_t receivedMs,
                              uint32_t now) {
                AudioFrame frame;
                const float seconds = started
                    ? fminf(0.25f, float(uint32_t(now - lastFrameMs)) / 1000.0f)
                    : 0.0f;
                lastFrameMs = now;
                started = true;

                const bool active = fresh && (payload.tempoFlags & CubinaWire::AUDIO_ACTIVE);
                const bool locked = active && (payload.tempoFlags & CubinaWire::TEMPO_LOCKED);
                const float estimate = float(payload.tempoBpm100) / 100.0f;
                const float targetRate = !active ? 12.0f : estimate >= 60.0f ? estimate : 60.0f;

                // Integrate speed, rather than multiplying millis() by a new
                // BPM each frame. A changed estimate must not teleport motion.
                rate += (1.0f - expf(-seconds / 0.5f)) * (targetRate - rate);
                advance(seconds * rate / 60.0f);

                if (locked) {
                    // Transmitted phase describes the latest audio packet.
                    // Extrapolate using its LOCAL receipt age. Never subtract
                    // the command clock from the render clock.
                    const float age = float(uint32_t(now - receivedMs)) / 1000.0f;
                    const float ahead = float(payload.tempoPhase) / 65536.0f + age * estimate / 60.0f;
                    float target = ahead - floorf(ahead);
                    float error = target - fraction;
                    error -= floorf(error + 0.5f);
                    if (previouslyLocked) {
                        advance(error * (1.0f - expf(-seconds / 0.15f)));
                    } else {
                        // Establish the first beat position without inventing
                        // a negative beat number near the zero boundary.
                        fraction = target;
                    }
                    if (payload.beatInPhrase < 8 && payload.phraseConfidence > 0) {
                        // Align OUR beat count to the command board's phrase
                        // (v7): move it forward by whole beats (0..7), never
                        // back, so beat counters in routines stay monotonic.
                        // Only once this clock's phase agrees with the packet's,
                        // so a phase still converging cannot round to a shift.
                        const float command = float(payload.beatInPhrase) + ahead;
                        const float local = float(beats % 8u) + fraction;
                        const float difference = command - local;
                        const float whole = roundf(difference);
                        if (fabsf(difference - whole) < 0.25f) {
                            beats += uint32_t(((int32_t(whole) % 8) + 8) % 8);
                        }
                        phraseConfidence = payload.phraseConfidence;
                    } else {
                        phraseConfidence = 0;
                    }
                    if (payload.beatInPair < 2 && payload.pairConfidence > 0) {
                        // Align strong beats to OUR beat count: the command board's
                        // strong/weak beat, advanced by the packet's age, minus
                        // this clock's position, rounded to whole beats.
                        const float command = float(payload.beatInPair) + ahead;
                        const float local = float(beats % 2u) + fraction;
                        const int32_t shift = int32_t(lroundf(command - local));
                        pairOffset = uint8_t(((shift % 2) + 2) % 2);
                        pairConfidence = payload.pairConfidence;
                    } else {
                        pairConfidence = 0;
                    }
                } else {
                    pairConfidence = 0;
                    phraseConfidence = 0;
                }
                previouslyLocked = locked;

                // Stale input is neutral, with only the idle motion clock
                // left running. No animation needs to inspect a valid flag.
                if (fresh) {
                    frame.volumeRaw = payload.volumeRaw;
                    frame.volumeSm = payload.volumeSm;
                    frame.volumeAvg = payload.sampleAvg;
                    for (unsigned band = 0; band < 16; ++band) {
                        frame.fftResult[band] = payload.fftResult[band];
                    }
                    frame.spectrumCorrected = (payload.tempoFlags & CubinaWire::SPECTRUM_CORRECTED) != 0;
                    frame.intensity = payload.intensity;
                    frame.voice = payload.voice;
                    frame.beforeScale[0] = frame.volumeRaw;
                    frame.beforeScale[1] = frame.volumeSm;
                    frame.beforeScale[2] = frame.volumeAvg;
                    for (unsigned band = 0; band < 16; ++band) frame.beforeScale[3 + band] = frame.fftResult[band];
                    for (unsigned group = 0; group < 3; ++group) {
                        frame.presence[group] = payload.presence[group];
                    }
                    if (frame.spectrumCorrected && sectionScale().enabled) {
                        // NEW only (OLD sends intensity 0). The AGC holds
                        // smoothed volume near 60-70 in every section; this
                        // gives the section size back to every routine at
                        // once: 1.0 from drop-level intensity up, down to
                        // `minimum` in the quietest breakdowns.
                        const SectionScale &settings = sectionScale();
                        const float x = fminf(1.0f, float(payload.intensity) / fmaxf(1.0f, settings.knee));
                        const float scale = settings.minimum + (1.0f - settings.minimum) * x;
                        frame.sectionScale = scale;
                        // Faint levels keep a small floor: scaling never pushes
                        // barely-lit content to dark (replay: Funky Plank).
                        const float floorLevel = settings.floorLevel;
                        const auto scaled = [scale, floorLevel](uint8_t v) {
                            const float level = float(v);
                            return uint8_t(lroundf(level <= floorLevel ? level : fmaxf(floorLevel, level * scale)));
                        };
                        frame.volumeRaw = scaled(frame.volumeRaw);
                        frame.volumeSm = scaled(frame.volumeSm);
                        frame.volumeAvg = scaled(frame.volumeAvg);
                        for (unsigned band = 0; band < 16; ++band) frame.fftResult[band] = scaled(frame.fftResult[band]);
                    }
                }
                // Event counts pass even when stale: no new events arrive then.
                frame.syllableCount = payload.syllableCount;
                frame.sectionCount = payload.sectionCount;
                frame.pairConfidence = pairConfidence;
                frame.phraseConfidence = phraseConfidence;
                frame.pairOffset = pairOffset;
                frame.bpm = rate;
                frame.tempoLocked = locked;
                frame.wholeBeats = beats;
                frame.beatFraction = fraction;
                return frame;
            }

            // Called on a COPY of the frozen frame. Event sensitivity changes
            // event admission only, never volume, FFT levels, or the clock.
            // The dedicated bass detector has already made its own decision;
            // it remains a bass hit whenever sensitivity is positive. General
            // bass/mid/treble events use the same relative-strength threshold.
            static AudioFrame withEvents(AudioFrame frame, bool kick, const uint8_t *strength,
                                         float sensitivity) {
                if (!isfinite(sensitivity)) {
                    sensitivity = 1.0f;
                }
                if (sensitivity <= 0.0f) {
                    return frame;
                }
                frame.dedicatedBassKick = kick;
                if (frame.spectrumCorrected) {
                    // NEW: the command board's unified hit detector already
                    // decided (song-relative strength, refractory). Every
                    // routine sees the same hits; sensitivity only enables
                    // them. Its low-group hits arrive as the kick.
                    frame.bassKick = kick || strength[0] > 0;
                    frame.midAttack = strength[1] > 0;
                    frame.highAttack = strength[2] > 0;
                    return frame;
                }
                const float threshold = 32.0f / sensitivity;
                frame.bassKick = kick || (strength[0] > 0 && strength[0] >= threshold);
                frame.midAttack = strength[1] > 0 && strength[1] >= threshold;
                frame.highAttack = strength[2] > 0 && strength[2] >= threshold;
                return frame;
            }

          private:
            void advance(float amount) {
                fraction += amount;
                const int32_t completed = int32_t(floorf(fraction));
                beats += uint32_t(completed);
                fraction -= float(completed);
            }

            bool started = false;
            bool previouslyLocked = false;
            uint32_t lastFrameMs = 0;
            uint32_t beats = 0;
            float fraction = 0.0f;
            float rate = 12.0f;
            uint8_t pairOffset = 0;
            uint8_t pairConfidence = 0;
            uint8_t phraseConfidence = 0;
        };
    }
}
