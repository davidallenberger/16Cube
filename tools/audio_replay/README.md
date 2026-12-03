# Audio replay

Runs the **unmodified** command-board analysis (`SignalAcquisition.cpp`, the
real arduinoFFT) on a WAV file on the Mac and logs every published
`AudioPayload`. Use it to baseline and A/B audio-processing changes without
hardware.

```bash
tools/audio_replay/build.sh
afconvert -f WAVE -d LEF32@31250 --src-complexity bats -r 127 song.mp3 song.wav
tools/audio_replay/audio_replay song.wav --no-normalize --chain-db -34 --bpm 126 --csv song.csv
```

Defaults model the current hardware: `--pcm-lowpass 203` (the ADC module's
filter as measured by `calibrate.py`) and the firmware's NEW processing (AGC + input correction).
`--path old` replays the previous processing; `--pcm-lowpass 0 --correct 0`
models an ideal flat module. With the filter modeled, replay and board
spectra agree within about 1 dB in every band (Levels, Apple Music at Mac
volume 9: `--no-normalize --chain-db -34`).

## Hardware calibration profiles (`calibrate.py`)

One run per hardware configuration (source + digitizer), no button presses:

```bash
~/.platformio/penv/bin/python tools/audio_replay/calibrate.py --profile bt-pcm1808 --save
```

It plays test tones through the Mac's default output at the current volume,
drives the command board over USB, measures silence and the frequency
response, fits the module's low-pass corner, sets the noise gate (which
listens above 150 Hz) until silence is dark, verifies NEW is flat, and with
`--save` stores the profile on the board. Each input (ADC, Mic) remembers its
assigned profile; `mic-inmp441` defaults to no correction. A future source on
the same input, e.g. a DJ deck, gets its own profile (`--profile dj-pcm1808`).
Reports land in `captures/` (git-ignored).

2026-11-19, `bt-pcm1808` (T88 receiver, Mac volume 56/100): corner 203.2 Hz
(fit error 0.05 dB), corrected response within +/-0.3 dB from 122 Hz to
6.4 kHz (-1.3 dB at 10 kHz, -2.4 dB at 12.8 kHz), gate -84.3 dBFS, silence dark.

## Level calibration

The listening chain (player volume, Mac volume, Bluetooth receiver, PCM1808
input) behaves as one gain. The replay models it as loudness normalization
(`--target-lufs`, default Spotify's -14; `--no-normalize` to skip) plus
`--chain-db`.

To calibrate, record the command board while a song plays, then align:

```bash
~/.platformio/penv/bin/python tools/audio_replay/capture_serial.py NAME   # select ADC after it starts
python3 tools/audio_replay/calibrate_chain.py tools/audio_replay/captures/NAME.log song.wav
```

The result is the total file-to-ADC gain; subtract the replay's printed
normalization to get `--chain-db`.

### 2026-11-19 first calibration (Spotify, normalization assumed -14 LUFS; made BEFORE the module filter was modeled, so superseded by the -34 dB Apple Music figure above)

| Song (YouTube MP3) | Total gain | Normalization | Chain |
|---|---|---|---|
| Levels | -40.1 dB | -4.5 dB | -35.6 dB |
| Sandstorm (first 39 s) | -40.7 dB | -5.1 dB | -35.6 dB |

Against the board log at -35.6 dB, the replay matched kick counts (292 vs
299), tempo lock pattern and BPM (126.0 both), and quiet-section volume. The
board's drops ran ~5 dB hotter and produced ~40% more attacks, most likely
because Spotify's master differs from the YouTube MP3. Playing the same file
from the Mac would remove that difference.

Captures and decoded audio stay local (`.gitignore`).

## Rhythm regression suite (`rhythm_suite.py`)

A slow, Mac-only check of tempo and beat accuracy on real music (owner,
2026-12-01). Each song in `rhythm_songs.txt` is replayed through the real
command-board analysis with the hardware model and scored against beat_this
reference beats; results are compared with `rhythm_baseline.json`.

```bash
python3 tools/audio_replay/rhythm_suite.py                       # score and vote
python3 tools/audio_replay/rhythm_suite.py --replay "--tempo-prior 125"   # try a setting
python3 tools/audio_replay/rhythm_suite.py --update              # record a passing change
```

**Consensus rule.** Beat F decides: the share of our beats that land within
70 ms of a reference beat, combining precision (our beats that are real) and
recall (real beats we caught). BPM right, lock time and on-beat share are
shown but do not vote. A change passes only if all four hold:

1. **Majority:** at least two thirds of the tuning songs improve or hold
   (F no more than 0.01 below baseline).
2. **Net gain:** mean F over the tuning songs rises by at least 0.01.
3. **Guardrail:** no song, tuning or held out, loses more than 0.05 F.
4. **Held out:** songs marked `holdout` in the list are never looked at while
   tuning; their mean F must not fall. They catch settings fitted to the test
   songs rather than to music in general.

`--update` moves the baseline only when the vote passes (or when the only
difference is newly added songs); `--force` overrides. Settings that fail stay
in the code as replay flags, off by default.

**Songs.** The owner's own files live in `reference_songs/` (git-ignored); the
list holds their paths. To add one: drop it in, list it (prefix `holdout ` to
hold it out) and run `--update`; its reference is made on first use. Variety
matters more than count: genres, tempos (90, 120-130, 140 half-time, 170),
kick patterns (four on the floor, syncopated) and long breakdowns. With about
10-15 songs a two-thirds majority is meaningful; returns diminish when new
songs stop changing which setting wins.

Experiment knobs (replay flags, off by default): `--tempo-prior BPM`,
`--tempo-prior-octaves N`, `--kick-fold BPM`, `--family-switch N`.
First sweep (2026-12-01, 5 songs): none passed; a 125 BPM prior helped BPM
right on New Religion and In My Place but cost New Religion 0.08 F.
