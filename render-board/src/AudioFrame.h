#pragma once

#include <stdint.h>
#include <math.h>

namespace RemoteInputs {
    namespace Detail {
        class AudioFrameClock;
    }

    // This is the COMPLETE audio interface for an animation. Obtain one copy
    // with RemoteInputs::audio() and use it throughout the frame. It contains
    // no wire payload, packet timestamps, event counters, or detector flags.
    // The separate Audio class is the collection of animation routines.
    class AudioFrame {
      public:
        uint8_t volumeRaw = 0; // Immediate level, 0..255.
        uint8_t volumeSm = 0;  // Smoothed level: the usual artistic control.
        uint8_t volumeAvg = 0; // Longer-term average level, 0..255.
        uint8_t fftResult[16] = {}; // Low to high frequency, each 0..255.
        // True when the command board already restored the ADC module's lost
        // treble, so fftResult is flat. Audio::displaySpectrum then skips its
        // own high-band boost. Most effects never need to read this.
        bool spectrumCorrected = false;

        // Slower musical structure (protocol v6, NEW processing; 0 from OLD).
        // intensity: section loudness and fullness measured before AGC, so a
        // breakdown reads lower than a drop. presence: the steady (sustained)
        // share of the low (bands 0-3), mid (4-10) and high (11-15) energy;
        // mid is the vocal/pad stand-in. All 0 in silence.
        uint8_t intensity = 0;
        // Multiplier already applied to the volume and fftResult fields above
        // (NEW only): 1.0 in drops, smaller in breakdowns. Informational.
        float sectionScale = 1.0f;
        // This frame as sent, before sectionScale. Only for routines left
        // out of the section scale because it failed their replay checks
        // (Corner Burst, Puddle Peak, Funky Plank: each got darker in music).
        AudioFrame unscaled() const {
            AudioFrame frame = *this;
            frame.volumeRaw = beforeScale[0];
            frame.volumeSm = beforeScale[1];
            frame.volumeAvg = beforeScale[2];
            for (unsigned band = 0; band < 16; ++band) frame.fftResult[band] = beforeScale[3 + band];
            frame.sectionScale = 1.0f;
            return frame;
        }
        uint8_t presence[3] = {};
        // 0..255 trust in beatInPair(); 0 means strong beats are unknown.
        uint8_t pairConfidence = 0;
        // 0..255 trust in beatInPhrase(); 0 means unknown. 255: set by a
        // section change (a drop); lower: from strong/weak beats only.
        uint8_t phraseConfidence = 0;
        // Voice (protocol v8, try set 2026-12-04; NEW only, 0 from OLD or
        // with "voice off"): 0..255, someone singing or speaking, smoothed
        // over ~0.3 s (replay: right about 4 times in 5, weak on guitar).
        // syllableCount counts syllable starts while there is voice, and
        // sectionCount section changes (drops that set beat 1). Both wrap at
        // 256: compare with the value you last saw; each +1 is one event.
        uint8_t voice = 0;
        uint8_t syllableCount = 0;
        uint8_t sectionCount = 0;
        float voiceLevel() const { return float(voice) / 255.0f; }

        // Usable, smoothly changing motion speed. Silence/disconnection uses
        // a slow 12 BPM; audible music without an estimate starts at 60 BPM.
        // This is not a promise that a provisional musical estimate is right.
        float bpm = 12.0f;
        // True while the command board's beat tracker is locked (its
        // confidence hysteresis). Unlocked, `bpm` is still its best guess:
        // on music without a steady beat (Enya: locked 1-6% of the time)
        // the guess is often double the felt tempo; EDM is locked 61-98%.
        bool tempoLocked = false;

        // Notices of actual sound changes, NOT predicted tempo ticks. These
        // remain unchanged for the entire rendered frame; reading twice does
        // not consume them. A broad sound may set several at the same time.
        bool bassKick = false;
        bool dedicatedBassKick = false; // Kick detector alone, before general attacks are merged.
        bool midAttack = false;
        bool highAttack = false;

        bool hasAttack() const {
            return bassKick || midAttack || highAttack;
        }

        // One revolution every N beats. Example: beatAngle(10) at 120 BPM
        // takes five seconds to travel from 0 to TWO_PI and start again.
        // An invalid zero period returns zero. The internal beat count keeps
        // multi-beat cycles continuous across individual beat boundaries.
        // While the command board knows the phrase (beatInPhrase(), from
        // 2026-12-04) the count is aligned to it, so cycles of 4, 8, 16 ...
        // beats start on beat 1 of a bar, and 8-beat cycles on beat 1 of the
        // phrase. Re-aligning (after a drop, say) moves the count FORWARD by
        // 0-7 whole beats in one frame, never back. Otherwise, and for other
        // cycle lengths, the origin is arbitrary.
        float beatAngle(uint16_t beatsPerCycle = 1) const {
            if (beatsPerCycle == 0) {
                return 0.0f;
            }
            const float position =
                (float(wholeBeats % beatsPerCycle) + beatFraction) / float(beatsPerCycle);
            return position * 6.283185307f;
        }

        // Smooth 0 -> 1 -> 0, once every N beats. No drawing, volume scaling,
        // event detection, or clock advancement happens in this helper.
        // Call once outside voxel loops and reuse its result when possible.
        float beatPulse(uint16_t beatsPerCycle = 1) const {
            return 0.5f - 0.5f * cosf(beatAngle(beatsPerCycle));
        }

        // On THIS frame's beat clock: 0 during a strong beat (beat 1 or 3 of
        // the bar), 1 during a weak beat (2 or 4), or 255 while unknown
        // (pairConfidence 0). Beat 1 and beat 3 are not told apart.
        uint8_t beatInPair() const {
            return pairConfidence ? uint8_t((wholeBeats + pairOffset) % 2u) : uint8_t(255);
        }

        // On THIS frame's beat clock: the beat's place in an 8-beat phrase
        // (two 4/4 bars), 0..7: 0 is beat 1 of the phrase, 4 beat 1 of its
        // second bar. 255 while unknown (phraseConfidence 0). Equal to
        // beatAngle(8)'s whole beat while known.
        uint8_t beatInPhrase() const {
            return phraseConfidence ? uint8_t(wholeBeats % 8u) : uint8_t(255);
        }

        // One revolution per two beats, starting on a strong beat when known.
        // Unknown: the same as beatAngle(2).
        float pairAngle() const {
            const uint32_t shift = pairConfidence ? pairOffset : 0u;
            return (float((wholeBeats + shift) % 2u) + beatFraction) * (6.283185307f / 2.0f);
        }

      private:
        // Only the render-side adapter can set the timing of a snapshot.
        // Keeping integer beats separate avoids float precision loss during
        // days of unattended playback. Animations never manage this state.
        friend class Detail::AudioFrameClock;
        uint32_t wholeBeats = 0;
        float beatFraction = 0.0f;
        uint8_t pairOffset = 0; // Added to wholeBeats: even = strong beat.
        uint8_t beforeScale[19] = {}; // volumeRaw, volumeSm, volumeAvg, fftResult[16] as sent.
    };
}
