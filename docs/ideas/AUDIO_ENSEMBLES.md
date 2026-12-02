# Isolated audio ensemble auditions

Branch: `codex/audio-ideas`, based on `773e31b` (latest main when created).
Worktree: `/Users/dberger/.codex/worktrees/audio-ideas/16Cube`.

These are independent implementations inspired by the owner's Apotheneum
videos and the ensuing discussion. They are not ports of Apotheneum's code or
authored shows. They are prototypes for physical audition, not accepted effects.

## Scope and integration contract

- Work and commit only in this worktree/branch. Do not switch, edit or push the
  original `/Users/dberger/Projects/16Cube` checkout. Do not push this branch.
- The command board, SharedProtocol, AudioFrame/AudioFrameClock, UARTReceiver
  and tools/audio_replay sources are untouched. No new audio data is required.
- All routines read one shared AudioFrame per frame. The clock supplies beat
  phase; existing bass events supply impulses; volumeSm supplies level.
- Existing cards keep their order and behavior. The three new cards are added
  beside their closest relatives rather than replacing the seven earlier trials.
- GeometryEngine gains only two additive distance queries. Existing geometry
  functions and rendering policies are unchanged. The routines reuse its SDF
  rasterizer and Wu line renderer. There is no private antialiaser.
- Pending ambient cleanup is included: quiet Fractal Cavern/brush diagnostics,
  XOR-only Symmetry Fold and its quarantine (disabled, callable, no deletion).
  The original checkout's pre-existing uncommitted changes were left intact;
  review them before merging rather than discarding them wholesale.

## What to audition

In normal descending audio playback:

- **Enso Hoops → Freqwave → Corner Burst**.
- Beat Architecture was removed after audition (2026-11-30); its notes below
  are kept as history and the code is in git (merge c2fd408).
- **Drift Rose Volume → Ensemble Sheets → Waverly**.

### Enso Hoops

Three substantial circular tubes regroup through a separated horizontal stack,
three crossing planes, and an open triangular arrangement. Each transition
takes eight audible beats; this is a counted sequence, not a detected bar.
Smooth interpolation keeps the rings persistent. Orthonormalized bases preserve
circular geometry; canvas-aware radius bounds keep the tube inside each face.
Smoothed volume slightly expands the rings, and a qualifying bass event opens
the group and swells its radius before recovering. Slow, related Rainbow hues
identify the members. Nearest geometry selects the material at intersections,
so additive RGB accumulation cannot bleach a crossing white. Material brightness
is full before the shared boundary coverage. Starts with a visible stack even
in silence. This tests coordinated arrangement, not another emission of shells.

### Ensemble Sheets

Three finite, gently undulating sheets fan and gather as a group over the beat
sequence. Volume increases separation and the depth of the waves; a bass event
adds a travelling deformation with a short recovery. Each sheet uses the same
centralized moving-texture plan, with its normal palette policy and no dark
palette eligibility. The texture keeps moving while the geometry pauses in
silence. This differs from the earlier Music Surface's sheet/pond/grain options:
the visual object is an ensemble of separated curtains rather than one height
field. Finite edges and gradient-corrected normal distance use a core geometry
query; materials retain full value before boundary coverage. The ordinary
palette-selection line remains; no periodic debug stream is added.

### Beat Architecture

Eight upright portals are arranged around the volume. One appears per audible
beat, retaining a height derived from volume at its birth. After eight build
beats, the whole structure sways for eight beats, then dismantles one member
per beat for eight beats. Entry/release is a 120 ms change in geometric height,
not a brightness fade. Bass events lift the portals briefly. Rainbow colors
separate members; lines use GeometryEngine's existing Wu renderer. One portal
is visible at entry. Silence freezes sequence progression and preserves the
current architecture, so this is musical memory rather than a continuous
volume meter. This is distinct from Beat Builder's nested-box multiplication.

## Tuning

`render-board/src/AudioEnsembleMotion.h` exposes the artistic defaults:

| Setting | Default | Meaning |
| --- | --- | --- |
| volumeGain | 1 | volumeSm / 100, clamped to 0–1; scales visual response only |
| attackSeconds / releaseSeconds | 0.06 / 0.35 | Frame-rate-independent level smoothing |
| hitRecoverySeconds | 0.28 | Exponential recovery of an existing bass event |
| formationBeats | 8 | Duration of each hoop configuration transition |
| hoopRadiusFraction | 0.30 | Radius relative to the shortest canvas span |
| hoopTubeFraction | 0.035 | Tube radius relative to that span |
| sheetAmplitudeFraction | 0.09 | Wave depth relative to that span |
| sheetThicknessFraction | 0.025 | Sheet half-thickness relative to that span |

`volumeSm` and the bass events are already processed shared inputs. No local
detector, cooldown, gain calibration, frequency compensation or source policy
is added. Motion advances from beat-phase differences; it does not create a
second tempo source. Quiet fallback tempo cannot build the structure. Hit
recovery and level smoothing use elapsed time; all geometry scales with RNDR
dimensions. There are no dynamic allocations or new voxel-size state arrays.

The frame loop targets at most 40 Hz including show time. Hardware frame cost
and physical appearance still need measurement/audition; a host replay's
simulated 40 Hz is not an ESP32 timing measurement.

## Validation and handoff

Validation completed: `bash tests/check.sh` passes, and render-board PlatformIO
builds pass for both 16³ and 10×10×16. The full host
suite exercises both 16³ and 10×10×16 canvases, actual receiver/frame/deck paths,
the three new directors, and pure motion controls (silence, beat counting,
attack/release, event recovery and frame-rate independence). The existing
fractal and ambient regression suites remain registered. The replay build now
links AudioEnsembles.cpp alongside AudioTrials.cpp.

A 24-second synthetic stream (quiet → moderate → loud → moderate → quiet, 120
BPM, repeated bass events) was replayed through real FastLED and the geometry
engine: each routine drew 961 frames with zero entirely dark frames. Mean lit
shares were approximately 7–8% for Hoops and 24–25% for Sheets; their response
is mainly displacement/deformation, not a brightness meter. Architecture grew
from about 1% to 6% average occupancy during the loud interval and retained
members afterward. This verifies non-empty rendering and evolving geometry,
not that the animation looks good or follows a real song convincingly.

The owner must judge visibility from several sides, separation, apparent
smoothness and whether each audio mapping is recognizable. Nothing is flashed.
The audio AI should review the branch diff against `773e31b`, merge only when
ready, rerun all tests and both board builds, then perform one integrated flash.


## Reflection follow-up, 2026-11-30

The owner subsequently requested a stronger traditional kaleidoscope and
explicitly superseded Symmetry Fold's quarantine. Five geometric ambient cards
now lead: Kaleido Hexagons, Kaleido Prisms, Kaleido Diamonds, Stained Hexagons,
Diamond Iris. They use all six outer faces with an empty interior, replacing
the octant-texture card. This follow-up does not change the three audio ensemble
routines or the audio pipeline. The owner authorized integrating this non-audio
follow-up into main on 2026-11-30. The original worktree restrictions above
describe the sandbox development phase, not that integration authorization.
