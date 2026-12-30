# Data flow and the audio contract

[Documentation index](../README.md) · [Architecture](SYSTEM.md)

## From input to a display frame

1. `SignalAcquisition` polls the debounced buttons and starts the chosen
   `AudioSource`; `AudioProcessor` reads its samples and computes features. It
   publishes through `CommandState`, whose mutex protects short state copies.
2. `UARTSender` takes the latest snapshot, retains short-event information,
   explicitly encodes the packet, and sends it over Serial2.
3. Render `UARTReceiver` validates bytes and updates private caches, freshness
   times, and pending event latches under its own mutex.
4. `CubeSystem::frameCheckpoint()` calls `RemoteInputs::beginFrame()` on the
   render task. It freezes matching control/audio state and releases
   the mutex before any app escape or drawing.
5. The renderer reads `RemoteInputs::audio()`, `gamepad()` (the touch page) or `depth()`,
   updates its state, draws, and calls `showCube()` for output and the next
   checkpoint. Repeated audio reads within the drawing pass are stable.

The snapshot is the latest received state, not a lossless queue of every FFT
window. Multiple attacks between frames can coalesce into one visible event.

## Wire format and event semantics

[`SharedProtocol.h`](../../shared/SharedProtocol.h) is the only wire-format
source. Its `VERSION` comment lists what each version added.
Both boards must run the same version, so flash them together. Packet fields use explicit little-endian
serialization; sending `sizeof(AudioPayload)` would include layout-dependent
padding and is prohibited.

| Element | Current contract |
| --- | --- |
| Framing | COBS-encoded bytes followed by a zero delimiter |
| Integrity | CRC-16/CCITT-FALSE, polynomial 0x1021, initial 0xFFFF |
| Header | 22 bytes: version, type, mode, flags, payload length, session, mode revision, sequence, captured timestamp |
| Types | Status, Audio, Depth |
| Payload lengths | Status 0; Audio 49; Depth 512 bytes |
| Transport | 921,600 baud, UART 8N1 |
| Scheduling | At most one packet submission per 16,667 µs, including mode/status packets |
| Desired source cadence | Audio 16,667 µs; depth 33,334 µs; status heartbeat 200,000 µs |
| Parser recovery | Bounded buffers, overflow discard through delimiter, 50 ms inter-byte timeout |
| Fresh data | Receiver data expires after 250 ms; link expires after 1,000 ms |

Audio's 49 bytes comprise the original 21 feature bytes (mode, beat,
volumeRaw, volumeSm, average, 16 bands), a 32-bit kick counter, tempo BPM×100,
phase, confidence/flags, general attack count/strength/band mask, and (v6)
strong/weak beat with its confidence, section intensity, and presence for
low/mid/high, (v7) beat in phrase with its confidence, and (v8) voice,
syllable and section counts. General attacks come from the shared hit
detector (`HitDetector.h`: adaptive cutoff, no refractory pause) and its
bass-group hits are also sent as the kick count. The
session changes on command reboot. Revision changes for each mode demand,
including a repeated mode press. Sequence changes with transmitted packets.
These counters have different meanings and must not be substituted.

Receiver ordering checks reject duplicate/old sequences, old revisions, and
contradictory modes in a revision. A source/session transition clears caches
and pending source events. Capture timestamps belong to the command clock;
render freshness and phase extrapolation use local receipt times. Never
subtract the two boards' `millis()` values.

Pending dedicated kicks are retained through a cumulative counter. General
attacks retain count plus strongest pending strength and OR-ed band mask.
On render they map into bass (bands 0–3), mid (4–10), high (11–15). The same
frame can contain several groups. A dedicated kick and a general bass event
merge into one `bassKick` boolean; `dedicatedBassKick` remains available.
A count delta is not a request to render every missed historical event.

Game mode needs no data from the command board: its status heartbeat says the
mode is ready. The pad comes from the touch page, straight to the render board
(`TouchPad.h`, `GamepadState.h`), and includes taps shorter than a frame.

## Capture and spectrum

[`AudioAnalysis.h`](../../command-board/src/AudioAnalysis.h) defines 31,250 Hz,
a 512-sample FFT window, and 256-sample hops (50% overlap, 8.192 ms per hop).
A bin is about 61.035 Hz wide. Each channel has its DC offset removed. Stereo
volume combines channel powers so opposite-phase inputs do not cancel. One
intact channel—the higher-power channel—is selected for the single FFT; the
spectrum can omit content unique to the quieter channel. This is a deliberate
CPU tradeoff, not a full stereo-spectrum analysis.

The cached Hamming window and Parseval-style normalization produce approximate
band RMS from squared FFT magnitudes. DC slot 0 is excluded. The 16 half-open
slot ranges use edges:

```text
1, 2, 3, 4, 5, 7, 9, 12, 16, 22, 30, 42, 58, 82, 116, 164, 256
```

For example, band 0 is slot 1 near 61 Hz, band 1 slot 2 near 122 Hz. These are
FFT measurement ranges, not sharp acoustic filters or musical note detectors.
Bands run low-to-high in `fftResult[16]`.

Command defaults in `AudioTuning.cpp`:

| Control | Default | Meaning |
| --- | --- | --- |
| `uiMasterSensitivity` | 1.0 | Shared visual input scale |
| `uiInputGainADC` / `uiInputGainMic` | 1.0 / 4.0 | Source calibration |
| `uiFullScaleRMS` | 0.02 | RMS corresponding to full level at unity scale |
| ADC / mic raw RMS floor | 0.0002 / 0.00010 | Noise gate before artistic response (ADC raised 2026-11-19 above receiver idle hiss) |
| `uiSpectrumGamma` | 0.60 | Lifts weaker spectral display levels |
| Volume and band attack / release | 16 / 50 ms | Exponential level smoothing |
| Average time | 800 ms | Longer-term volume reference |
| `uiAutoGain` | true | Automatic gain control for display levels (below) |

### Hardware calibration profiles

A profile describes one hardware configuration: source plus digitizer
(`bt-pcm1808`, `mic-inmp441`, later e.g. `dj-pcm1808`). It holds the silence
gate, the input-correction corner, the AGC reference and the kick floor.
Each physical input remembers its assigned profile in NVS and loads it when
selected; unsaved profiles fall back to compiled per-input values (the mic
uses no correction). `tools/audio_replay/calibrate.py` measures and saves a
profile over USB serial (commands listed in `SerialCommands.h`).
Correct per-profile data is what lets one visual tuning serve every source.

The board cannot detect what is plugged in. The owner chooses it on `/admin`
("What is plugged in?"), or over USB with `profile use`. A choice is a source
and its profile together (`SoundInput.cpp`). It is remembered in NVS, and the
Music app listens to it. To add one, such as the mixer: measure its profile,
then follow the steps in `SoundInput.h`.
Expedient phase: profiles live in NVS; when a configuration is final, copy
its values into the defaults in `AudioSource.cpp`.

The silence gate listens to the uncorrected input above about 150 Hz. In
silence the receiver chain emits short ~60 Hz rumble bursts up to about
-64 dBFS; ignoring them let the measured gate drop from -64 to about
-84 dBFS while silence stays dark.

### Input correction (ADC module low-pass)

The 2026-11-19 PCM1808 module has a first-order low-pass at 203 Hz (measured by `calibrate.py`; 235 Hz was the first estimate)
(-6 dB/octave, about -28 dB at 13 kHz relative to 400 Hz), measured with
`tools/audio_replay/tone_steps.py` and isolated to the module.
`AudioAnalysis::InputCorrection` applies the exact inverse,
`x[n] = (y[n] - p*y[n-1]) / (1-p)` with `p = exp(-2*pi*fc/fs)`, to every
sample before the overlap window, so RMS volume, bands, attacks and tempo all
see a flat spectrum. The active profile's `corr_hz` sets the corner (0 for a
flat module). Kicks keep the uncorrected input, and the silence gate and
tempo activity floor measure the uncorrected input too (the gate above 150 Hz), because the
correction lifts high-frequency hiss by up to ~30 dB. While correcting, the
audio payload sets `SPECTRUM_CORRECTED`; the renderer's `displaySpectrum`
then skips its hand-tuned high-band boost so treble is not lifted twice.

### Automatic gain control (display levels only)

`AudioAnalysis::AutoGain` multiplies the fixed calibration scale for
`volumeRaw/Sm/Avg` and `fftResult` so that the loud end of the recent music
lands at `referenceRms` (0.0055, calibrated from a board capture at the usual
listening volume, where AGC reads about 0 dB). It follows a 0.4 s loudness:
the ceiling rises with a 300 ms time constant and falls 0.3 dB/s, limited to
+18/-30 dB. Turning the source up is undone in a few seconds; turning it down,
in 20-35 s. The slow fall is deliberate: it cannot tell a lowered volume knob
from a breakdown, and it keeps about two-thirds of a song's section contrast.
Silence, levels more than 40 dB below the ceiling, and anything below
`minAdaptRms` (about -68 dBFS) freeze it, so idle hiss cannot raise the gain. Kicks,
attacks, tempo and the tempo activity floor use the fixed scale and are
unchanged. The board's debug line prints the current gain as `AGC=`.
`tools/audio_replay` measures all of this offline (see its README).

One processing path since 2026-12-04: the previous fixed, uncorrected
processing (serial `ab old`), its dedicated 35–180 Hz kick detector,
`AttackDetector.h` and `TempoTracker.h` were removed to cut the work per
hop. Hits (published kicks are the low group) come from `HitDetector.h`.
The beat clock is `BeatTracker.h`, guided by a 40–100 Hz kick-band power
rise per channel; its estimate is not itself an attack. Strong/weak beats,
the phrase, voice and intensity/presence come from `StrongBeatTracker.h`,
`PhraseTracker.h`, `VoiceTracker.h` and `AudioFeatures.h`.

## The renderer-facing API

[`AudioFrame.h`](../../render-board/src/AudioFrame.h) is the complete public
input for an audio effect:

- `volumeRaw`, `volumeSm`, `volumeAvg`: 0…255; smoothed volume is the usual
  motion/size control.
- `fftResult[16]`: the transmitted bands, before optional display compensation.
- `bpm`: a usable smoothed rate; quiet/disconnected input tends to 12 BPM,
  active sound without an estimate starts toward 60 BPM.
- `bassKick`, `dedicatedBassKick`, `midAttack`, `highAttack`, `hasAttack()`.
- `beatAngle(N)` and `beatPulse(N)`: continuous musical motion over N beats,
  with an arbitrary origin rather than a detected bar start.
- **Section scale (NEW only):** the adapter multiplies the volume fields and
  `fftResult` by `0.45 + 0.55 x min(1, intensity/180)` (levels at or below
  16 are never reduced), so quiet sections draw smaller and drops are
  unchanged. `sectionScale` reports the factor and `unscaled()` returns the
  frame as sent (Corner Burst, Puddle Peak and Funky Plank use it).
- Shelved but available (v6): `intensity`, `presence[3]`, `beatInPair()`,
  `pairAngle()`, `pairConfidence`. No routine uses them.

`RemoteInputs::audio(sensitivity)` changes general-event admission
(`32 / sensitivity`), not FFT, volume, or time. Positive sensitivity admits
an already detected dedicated kick. Nonpositive sensitivity suppresses events.
The adapter's private clock integrates rate and gently corrects locked phase;
using `millis()*currentBPM` independently would teleport motion on tempo changes.
No effect should consume counters or reconstruct packet freshness itself.

## Render-side adjustments

[`Audio::controls()`](../../render-board/src/Audio.h) contains effect gains and
switches. Source calibration remains on command; artistic size/height response
belongs on render. For example, several effects reach full size near volumeSm
75, whereas Julia and Waverly have their own sensitivity curves.

### Display compensation is not input calibration

`Audio::displaySpectrum()` copies bands and, when
`spectrumCompensationEnabled=true`, leaves bands 0–3 unchanged while subtracting
small calibrated floors and multiplying bands 4–15 (gains 1.25…5.5, clamped
to 255). This is a render-board display curve tuned to the reference source,
not a WLED-identical FFT implementation or an adjustment to transmitted RMS.
Spectrum effects opt into it. Drift Rose's midrange detector deliberately uses
its own raw-feature path. Debug output can show both `Bins` and `DisplayBins`.
Noise admission may still check raw bins so compensation cannot promote quiet
line noise into activity.

[`MidrangeBoost.h`](../../render-board/src/MidrangeBoost.h) is a separate mechanism: a rising midrange fallback
when bass/volume are not already doing the work. Waverly, Julia Volume, and
Drift Rose share the detector implementation with per-effect history; its
switch/gain live in Audio::Controls. It augments geometric drive, not speaker
volume or every effect's FFT spectrum. Gain is currently `3.75/14.4` (~0.2604).

Examples of artistic controls at this snapshot:

| Control | Value / use |
| --- | --- |
| `cornerBurstGain` | 255/75; smoothed volume 75 reaches attached-front cap |
| `peakAttackSensitivity` | 2.5; weaker general attacks can qualify for Puddle Peak |
| `surroundGeqGain` / `surroundGeqBassGain` | 3.0 / 2.5 |
| `particleGeqGain` / `particleGeqBrightness` | 3.0 / 2.5; launch response versus light before spatial blend |
| `frequencyShapesLevelForFullSize` / `frequencyPlanesLevelForFullArea` | 85 / 85 |
| `shapeVolumeForFullCube` / `bouncingBallsVolumeForFullHeight` | 75 / 75 |
| `juliaSensitivity`, attack/release | 1.5; 100/220 ms closure smoothing |
| `waverlySensitivity` | 1.5 |

Minimum visible rows/points are render-side idle presentations. They do not
prove the source is above its noise gate. Puddle Peak, kick-colored shapes,
post-crest Corner Burst, and clock-driven breathing respond to different
features; a single common event throttle would change their meaning.

Motion smoothing, spatial antialiasing, and framebuffer fades solve different
problems. A level envelope reduces geometry jitter; fractional voxel coverage
reduces spatial stepping; a short afterimage reduces abrupt visible replacement.
They may coexist, but excessive smoothing can hide the audio response.

## Implemented sources and placeholders

The wired buttons choose Animation, DFPlayer, PCM1808 ADC, and Game.
The DFPlayer uses the button once wired for the INMP441 mic (2026-12-23; the
mic is still available with the serial command `mode mic`). The first press
starts the songs in the card's folder `01` at full volume, and later presses
skip to the next song. Folder `02` holds only the Tetris theme, so it never
turns up among the songs; the test sounds are in `mp3`. Tetris always takes over
the player, even mid-song; afterward the songs start again if they were on. Its sound arrives at the PCM1808, so the render board sees the ADC
mode. While it runs, the ADC button advances the visual; Animation or Game
stops it. There is no relay yet, so the player and the line input share one
jack. The player has its own profile, `dfp-pcm1808`.
Repeating a working active audio source calls `repeatModeDemand()` without
tearing down I2S. The Depth-labelled button currently toggles playback Hold.

Each source is one entry in `AudioSource.cpp`: its converter (`Pcm1808.h` or
`Inmp441.h`), gain, noise floor, calibration profile, and how to start and stop
it. Everything after the converter is the same code for all of them. Another
source on the line input, such as a DJ deck, is one more entry.

`DepthCamera` is a weak hook that returns no data until a camera is connected.
Depth's renderer and 512-byte transport exist and wait for it.

For effect inventory see [the catalog](../ANIMATIONS.md) and
[audio routines](../AUDIO.md); for tuning history see the journals in
[history](../history/README.md), whose older settings may be superseded.
