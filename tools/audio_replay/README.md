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
filter as measured by `calibrate.py`) and the firmware's processing (AGC + input correction;
the previous processing and `--path old` were removed 2026-12-04). `--pcm-lowpass 0 --correct 0`
models an ideal flat module. `--lead-silence S` plays S seconds of silence
before the song, as live playback starts (CSV times stay song times; rows
before the song are negative and the scorer skips them). With the filter modeled, replay and board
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
python3 tools/audio_replay/rhythm_suite.py --replay "--bt-kick 2"   # try a setting
python3 tools/audio_replay/rhythm_suite.py --update              # record a passing change
```

**Songs start after 8 s of silence (2026-12-04).** The suite replays every
song with `--lead-silence 8`. Starting on the file's first sample flattered
two things: the bar (the beat count began on the song's beat 1 by luck: Still
D.R.E. 99% fresh vs 0% after silence) and beat F (Lay Low's intro locks at
163 BPM after silence, 0.88 -> 0.63; In My Place 0.98 -> 0.86). The live
pass on 2026-12-04 showed the same. Baseline re-recorded: mean F 0.80 ->
0.77, bar right on the 11 songs with reliable bars 66% -> 64% (53% before
the phrase override below). A concatenated playlist (songs with 8 s gaps)
scored like single songs after silence; resetting every tracker in the gaps
changed almost nothing, so the start after silence matters, not the
previous song.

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

Experiment knobs on TempoTracker (`--tempo-prior` etc., 2026-12-01) went
with it on 2026-12-04.

**NEW beat clock (2026-12-03, `command-board/src/BeatTracker.h`).** A
BTrack-style tracker supplies the tempo, phase and lock (TempoTracker,
which it replaced, was removed 2026-12-04 with the previous processing:
both ran every hop). It passed the vote on 16 songs (12 tuning, 4 held
out) and is the baseline:

| | Old beat | New beat |
|---|---|---|
| Mean beat F, all 16 | 0.54 | 0.80 |
| Mean beat F, 4 held out | 0.54 | 0.85 |
| Songs improved or held | | 15 of 16 |
| Largest loss | | Still D.R.E. 0.99 -> 0.95 |
| Locked time | 35% | 72% |

How it was found: an offline Python prototype fed by the replay CSV's tempo
bands (`tb0..tb15`), kick rise and dedicated kick count (`tempoKicks`, added
for this, removed with the dedicated kick detector), swept on all songs and then ported. Choices were made on the
tuning-song mean and the guardrail, but the held-out songs' numbers were
visible during the sweeps, so they are not a fully blind check. What mattered,
in order:
1. A cumulative beat score (beats reinforce beats about one period apart),
   instead of a phase fit to the novelty history.
2. Half-period support in the tempo comb: it separates the beat from 3:2
   and 4:3 rhythms (New Religion's dotted delay 0.32 -> 0.79, Tidal Wave).
3. Kick rise in the beat score, plus a kick-phase arbiter that aims the next
   beat at the kicks once they land consistently off the grid (Lay Low).
4. A running 8 s autocorrelation (cheap on the ESP32; steadier tempo).
5. A 2 s settling rule (no beats while the tempo is still jumping, e.g.
   Still D.R.E.'s piano intro) and a 1% tempo jump chance (a DJ mix with no
   silence between songs follows the new tempo in 2-22 s instead of 20-37 s).

**28 songs (2026-12-04).** Twelve songs were added from 40 the owner
offered, chosen by a survey: beat_this reference plus replay after silence,
per song. Rejected: references that flip octave inside the song (Woo
Boost 70/140, Feel the Love, Funky Drummer, Songbird, Tom's Diner, Bohemian
Rhapsody, We Are the Champions), songs in 3/4 or 6/8 (the bar logic assumes
4/4), rubato ballads, duplicate edits, and songs already tracked well. The
added ones each bring a failure the suite lacked; `rhythm_songs.txt` lists
why. Worst new tuning songs: In Da Club F 0.27 (locks to 124 vs 91), Samba
Pa Ti 0.36 (live band drifting 86 -> 94), Everlong 0.45, Adagio For Strings
0.50 and Fill Me In 0.54 (right tempo, off-beat half the time), Night and
Don't You Worry Child (beat fine, bar right 2% / 8%). Suite mean F 0.73; a
whole run takes about 20 s once the references are cached.

The reference environment lives at `~/.venvs/cube-ref` (`REF_PYTHON`
overrides it). It used to be `/tmp/ref_venv`, which macOS cleanup gutted.
With `--beat-this`, `reference.py` no longer runs librosa's beat tracker:
it was unused there and segfaulted (numba, Python 3.14) on 39 of 40 songs.

Known weak spots: half-time feels (Lose Yourself, When the Levee Breaks,
Stairway; tracked at double the reference tempo, F about 0.5-0.6), and
Strobe's long beatless build. Replay flags: `--bt-kick`, `--bt-alpha`,
`--bt-tight`, `--bt-prior`, `--bt-prior-octaves`, `--bt-half`, `--bt-acf`,
`--bt-width`, `--bt-arb-conc`, `--bt-arb-width`, `--bt-confidence`,
`--bt-settle`, `--bt-jump`. On the cube, the serial Health line's `Work`
(worst hop since the previous line) should stay under the 8,192 us hop.
Live 2026-12-04 it grew as tempo slowed (Tarantula 174 BPM 5.7 ms median,
Still D.R.E. 93 BPM 8.5 ms, over budget on 66% of lines): BeatTracker's
once-a-beat `predict()` costs (1.5 x period)^2 steps. It was restructured
(no per-step branch or weight check), bit-identical: 0 output differences
in 87,888 hops at 60-180 BPM, all 16 old suite songs unchanged; 2-3x faster
on the Mac. Recheck `Work` on the cube after flashing.

**Bar scoring (2026-12-03).** The suite also shows three bar columns. They
never vote: beat_this's downbeats are less reliable than its beats, so they
inform but do not decide.

| Column | Meaning |
|---|---|
| `bars4` | Share of reference beats in 4-beat bars. Below about 80% the reference bars are unreliable (Sandstorm, Scary Monsters, Strobe are near 50%); ignore the other two columns there. |
| `pair_right` | On 4-beat bars, how often our strong/weak beat (`beatInPair`) puts strong on beats 1 and 3. 50% is chance; it only counts beats sent while locked. |
| `slips` | Times per minute our beat count jumps against the reference's (one slip moves every 8-beat cycle off the bar). Tempo-level changes, such as a stretch at double tempo, count separately and not as slips. |

First run, 16 songs at the new beat clock:

| Song (bars4 >= 78%) | pair_right | slips/min |
|---|---|---|
| Levels | 87% | 0.6 |
| Lay Low | 98% | 1.2 |
| New Religion | 73% | 0.7 |
| Still D.R.E. | 84% | 1.5 |
| Tarantula | 82% | 0.0 |
| Firestarter | 93% | 3.7 |
| Tidal Wave | 77% | 1.1 |
| Stairway | 74% | 2.3 |
| Levee / Lose Yourself / Böhmer | 53% / 49% / 54% | 1.9 / 0.9 / 3.9 |
| Superstition | **24%** | 0.0 |
| In My Place | **17%** | 0.0 |

What it shows:
1. **The beat count holds.** On clean songs it slips about once a minute or
   less, so counting 8-beat cycles from a good anchor stays on the bar for
   many bars. The anchor is the missing part.
2. **Strong/weak is right on most four-on-the-floor songs** (73-98%), but
   **inverted** on Superstition and In My Place: zero slips, so the count is
   steady and the parity is consistently wrong. There the bass rise, the
   strong-beat tracker's main cue, lands on beats 2 and 4.
3. **Cues by bar position** (one-off check, songs with reliable bars): a
   treble rise (snare, clap) marks the backbeats 2 and 4 on most songs, which
   would fix the inversions; the bass rise marks beat 1 in EDM but not in funk
   or hip-hop (Still D.R.E. is the opposite of EDM).
4. **Section changes mark beat 1.** When low-band power over the next second
   is at least 6 dB above the previous 4 s (bass back after a breakdown, a
   drop), the onset landed on beat 1 in 22 of 27 cases, 16 of 18 at 9 dB or
   more (chance 25%). Tarantula's two misses land on beat 4 (fill pickups).

**Treble backbeat cues (2026-12-04, `StrongBeatTracker.h`).** Two cues
for a weak beat join the bass rise and midrange change: air rise (7-16 kHz
just after the beat over just before) and bright centre (2.6-16 kHz within
60 ms of the beat over the beat's average; catches claps a little early).
Evidence memory 4 -> 16 pairs. Found with a Python copy of the tracker run
on the replay CSVs (it matches the firmware hop for hop), on the 13 songs
with reliable bars; the held-out songs were looked at more than once, so
they are not a blind check.

| pair_right | Before | After |
|---|---|---|
| Mean, 13 songs with reliable bars | 66% | 83% |
| Superstition | 24% | 100% |
| In My Place | 17% | 91% |
| New Religion | 73% | 91% |
| Still D.R.E. | 84% | 100% |
| Tarantula / Böhmer | 82% / 53% | 98% / 73% |
| Levels / Lay Low / Firestarter | 87% / 98% / 93% | 88% / 100% / 100% |
| Tidal Wave | 77% | 71% |

- Why the bass rise failed: Superstition's snare body (180-300 Hz) sits in
  the bass bands, and In My Place's bass line moves on 2 and 4. Checked by
  averaging each band group over the reference's bars.
- Strobe 45% -> 72%: its clap is on 2 and 4 but a little early, which only
  the bright-centre cue sees.
- Songs with unreliable reference bars: Sandstorm 46% -> 26% (its drops have
  identical drums on all four beats, so there is nothing to go on), Scary
  Monsters 60% -> 16% (dubstep's snare on beat 3 reads as a weak beat).
- Levee and Lose Yourself stay at 50%: at double tempo, half of our beats
  sit between reference beats.
- Cost: after the beat count slips, the parity takes about 11 s to follow
  (about 4 s with the old 4-pair memory). The replay scores include real
  slips and still favour 16.
- Neighbouring settings all score 82-84%. Flags: `--pair old` (the previous
  cues, identical to before), `--pair-memory`, `--pair-air`,
  `--pair-bright`, `--pair-near`. On the cube, serial `pair old|new`.

**Phrase anchor (2026-12-04, `PhraseTracker.h`, protocol v7).** The beat's
place in an 8-beat phrase (two bars), so the cube's 8-beat cycles start on
beat 1. Beats are counted by the strong/weak tracker. Beat 1 is set by a
section change: low-band power (61-245 Hz) over the last 1 s at least 6 dB
above the 4 s before it (the bass back after a breakdown, a drop); once the
jump stops growing, its onset (the biggest 33 ms rise near it) is matched to
the nearest beat. Until the first section change, beat 1 follows the strong
beats; counting usually starts with the song, on beat 1. A new alignment
takes effect at the next bar line it implies. On the cube, the render board
moves its beat count forward 0-7 whole beats to match (never back, so beat
counters in routines stay monotonic): every `beatAngle(N)` cycle of 4, 8,
16 ... beats then starts on a bar line.

New suite column `bar_right`: our beat in phrase (mod 4) against the
reference's place in the bar, in 4-beat bars; chance is 25%.

| bar_right | Strong beats only | With section changes |
|---|---|---|
| Mean, 9 songs where the bar can be judged | 72% | 82% |
| Levels | 41% | 79% |
| New Religion | 18% | 54% |
| Böhmer | 53% | 66% |
| In My Place | 43% | 43% |
| Lay Low, Still D.R.E., Tarantula, Superstition, Firestarter | 97-100% | 96-100% |

- Not judgeable: Levee, Lose Yourself and Stairway run at double tempo (8
  of our beats are one bar); Tidal Wave's reference tempo disagrees with
  ours (there the section changes cost 58% -> 11%); Sandstorm, Scary
  Monsters and Strobe have unreliable reference bars.
- `beatInPair` is now the phrase's parity, so the cube never shows two
  answers; strong/weak right moves 75% -> 74% on average (New Religion
  91% -> 75%, Böhmer 73% -> 86%).
- Re-alignments: about 0.8 a minute on the judgeable songs (Levels 1.7).
  Each moves every 8-beat cycle forward at a bar line.
- How it was found: a Python prototype on the replay CSVs (it matches the
  firmware hop for hop), on all songs at once; settings sit on a plateau
  (jump 6-7 dB, window 0.75-1 s, before 4 s, refractory 4-16 s all score
  82-85%). Tried and dropped: re-fixing parity from strong/weak at once after a
  section change (worse; a 16-beat persistence rule, below, helps), beat 1 vs 3 from four-slot cue evidence (right on
  about 7 of 11 songs, worse overall), a change-point onset (lands on the
  pickup beat), 66 ms blocks (worse).
- Override (2026-12-04 evening): 16 strong/weak beats in a row against a
  section change's beat 1 move it after all (`--phrase-override BEATS`, 0 =
  never, as before). Live, Still D.R.E. ran a beat off for a whole song: its
  drums entering after silence set beat 1, and nothing could undo it. Suite
  after silence, bar right on the 11 songs with reliable bars: 53% -> 64%
  (Still D.R.E. 0 -> 94%, New Religion 30 -> 64%; Tidal Wave 66 -> 58%);
  without silence 66% -> 71%. 8 and 32 beats score the same; requiring a
  strong/weak confidence changed nothing. It fixes 1-vs-2 errors only: beat
  1 vs beat 3 is still set only by drops (the playlist's Still D.R.E. stays
  on beat 3).
- Bar start round 2 (2026-12-04 night). Judged on the 15 songs with
  reliable reference bars (bars4 >= 80%) at our tempo (BPM right >= 50%);
  9 tuning, 6 held out (the held-out numbers were visible while tuning).
  Diagnosis: of 64 drops on the 21 songs with reliable bars, 27 set beat
  1 right, 7 set it on beat 4 and 20 came while our beat was off the
  reference grid. Beat 4 means a pickup (a bass note on beat 4 before the full drop, Don't You
  Worry Child, C.R.E.A.M.) is the biggest rise. Before and between drops,
  the strong beats gave beat 3 instead of 1 on 19% of beats. Chord changes
  (fine chroma from the WAV) put the reference's beat 1 first on 21 of 28
  songs, so the reference is right there; Night and In My Place are the
  doubtful ones (their chords change most on the reference's beat 2).
  Two changes:
  1. Pickup: when the next beat's low bands (one beat each) are more than
     4 dB louder than the onset's beat, beat 1 is the next beat. 4-6 dB
     score the same; 3 dB moves a right Levels drop (a ramp-in).
  2. Bar cue: the change of the 16 log bands from one beat to the next,
     averaged per beat slot over 32 bars. When the slot with the most
     change is the other strong slot and leads by 10% (and 0.001), beat 1
     moves two beats, after 16 bars in every slot. The top slot must be a
     strong one: Still D.R.E.'s most changed beat is 4, and letting the
     cue choose freely costs it 93 points. 4- or 8-bar minimums decide
     too early (Children -11).
  Result, bar right: tuning songs +9 (Lay Low 31 -> 70, New Religion
  64 -> 83, Don't You Worry Child 8 -> 24, Levels 80 -> 85), held out +16
  (C.R.E.A.M. 17 -> 100, Veridis Quo 51 -> 61), worst -1 (Night). At 6 dB
  louder or quieter the new rules beat the old by 5-12 points (held out
  about 20). Songs not judged: Sandstorm +39, Böhmer +23, Fill Me In +18,
  Strobe -49 (its reference bars are unreliable). Beat F unchanged on
  every song. Tried and dropped: a tighter onset-to-beat limit (0.2 beat
  rejects 20 off-grid drops but costs Firestarter 82). Remaining: songs
  whose strong/weak beats are swapped (Children, Don't You Worry Child
  before its drops) and Night/In My Place (doubtful references). Flags:
  `--phrase-pickup DB` (0 off), `--phrase-cue on|off`, `--phrase-cue-bars`,
  `--phrase-cue-margin`, `--phrase-cue-min`, `--phrase-cue-lead` (`--phrase-pickup 0
  --phrase-cue off` gives the rules before). The owner's look on the cube
  passed (Lay Low); the serial switch for comparing was removed after it.
- Flags: `--phrase on|off` (off: unknown, the cube counts as before),
  `--phrase-events on|off` (strong beats only), `--phrase-db`,
  `--phrase-after`, `--phrase-before`, `--phrase-refractory`,
  `--phrase-override`. CSV columns
  `beatInPhrase`, `phraseConfidence` (255 set by a section change, 128 from
  strong beats). On the cube, serial `phrase on|off`.

**Voice and syllables (2026-12-04, `VoiceTracker.h`, protocol v8; try
set).** Is someone singing or speaking (`voice`, 0-255), and when does a
syllable start (`syllableCount`, wrapping)? Reference: Demucs (htdemucs)
vocal stems of the 16 songs; voice is on where the vocal is within 12 dB of
the accompaniment and within 24 dB of the song's loud vocal level. Frames
between on and clearly off are not scored.

The model: a logistic fit over 11 cues from the board's own FFT, every one a
one-pole average so the board matches the Python prototype hop for hop
(voice within 0.0001, syllables on the same hop 99% of the time). The big
weights are harmonic structure in 300-3000 Hz, those harmonics gliding, and
tonality; vowel and s/t levels moving together (drums) and a vowel envelope
that repeats one bar later (a loop) count against. Syllables: a sharp rise of
the 300-3000 Hz level above its recent mean + 1 spread, while voice > 0.5,
at most one per 0.15 s.

| Voice AUC (1.0 perfect, 0.5 chance) | Board, replay |
|---|---|
| Pooled, 15 songs (Sandstorm has no vocals) | 0.82 |
| Lose Yourself, New Religion, Strobe, Scary Monsters | 0.90-0.93 |
| In My Place, Levels, Still D.R.E. | 0.81-0.87 |
| Held out: Böhmer, Tidal Wave, Superstition | 0.76-0.80 |
| Held out: Firestarter | 0.61 |
| Levee, Lay Low | 0.62-0.69 |
| Fire Audio's old voice cue (mid-band swing), pooled | 0.52 |

- Syllables against the stems' onsets (within 70 ms): F 0.34. About 52 a
  minute still fire in passages without voice (159 without the voice gate).
- Weak spots: rock guitar is pitched and glides like a voice (Levee,
  Stairway: about half the guitar passages read as voice); Firestarter's
  shouted, distorted vocal reads as noise. Lay Low's reference marks 90% of
  the scored time as voice, so its score is doubtful. In My Place's vocal is mixed
  low and rarely counts as on.
- Tried and dropped: a melody/pitch line (correlation with the stems' pitch
  0.33, too weak to drive anything); librosa pyin as the reference pitch
  (crashes on Python 3.14; replaced by an autocorrelation pitch).
- Drops (`sectionCount`): the phrase tracker's section changes as a wrapping
  count, so a render card can restart its cycle on a drop.
- Flags: `--voice on|off`, `--drops on|off`, `--voice-gate P` (syllable
  voice gate), `--voice-spread K`; `--spectrum file.f32` dumps the 256 FFT
  magnitudes per hop (for the prototype). CSV columns `voice`,
  `syllableCount`, `sectionCount`, `voiceLevel`. On the cube, serial
  `voice on|off`, `drops on|off`.

## Rebuilding on a new Mac (2026-12-04)

What git holds and what it does not:

| Piece | Where | If the Mac dies |
|---|---|---|
| Firmware, tools, tests, docs | git | Clone. |
| Board toolchains | PlatformIO, pinned in each `platformio.ini` | Fetched on the first build. The command board's Bluepad32 core is a `main.zip` whose head has been commit `e010351` since 2025-03-21; the ini says how to pin it if `main` moves. |
| Suite references (beat_this beats and bars) | `references/*.ref.json`, git | Nothing to do: scoring needs no neural network. |
| Baseline | `rhythm_baseline.json`, git | Nothing to do. |
| **The 28 songs** | `reference_songs/`, git-ignored (213 MB) | **Restore from your own backup.** `reference_songs.sha256` proves they are the same files. |
| Converted WAVs, replay CSVs | `captures/rhythm/`, git-ignored (2 GB) | Rebuilt by the suite on its first run (a few minutes). |
| Reference environment (beat_this, librosa, Demucs) | `~/.venvs/cube-ref` | Only for new songs or vocal stems: `setup_ref_env.sh` (about 1 GB). |
| Calibration reports | `captures/calibration_*.json`, git-ignored | Optional. The profiles themselves live on the command board (NVS); `calibrate.py` re-measures them. |

Steps, from the repository root:

1. Install PlatformIO (it provides `~/.platformio/penv/bin/pio`) and Apple's
   command-line tools (`xcode-select --install`: `g++`, `afconvert`).
2. Build the command board once, so arduinoFFT is in its library cache:
   `~/.platformio/penv/bin/pio run -d command-board`. Also
   `~/.platformio/penv/bin/pio run -d render-board`.
3. Copy the songs back into `tools/audio_replay/reference_songs/` and check
   them: `(cd tools/audio_replay && shasum -a 256 -c reference_songs.sha256)`.
   A different encode of the same song fails the check; the suite refuses
   to score it (see `--allow-changed`).
4. Build the replays: `bash tools/audio_replay/build.sh` and
   `bash tools/render_replay/build.sh`.
5. Run the suite: `python3 tools/audio_replay/rhythm_suite.py`. It should
   print `VOTE: no change in beat F`.
6. Unit tests: `bash tests/check.sh`.

Only for new songs: `bash tools/audio_replay/setup_ref_env.sh` (Python 3.14
from python.org; `--demucs` adds the vocal-stem model). New candidates from a
music folder: `python3 tools/audio_replay/survey.py ~/Desktop/music` (see its
docstring for the selection rules). Live passes through the headphone cable:
`tools/live/live.py` and `tools/live/analyze_live.py`.
