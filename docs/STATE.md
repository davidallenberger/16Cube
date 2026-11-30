# Current state and open work

[Documentation index](README.md) · [Audio routines](AUDIO.md) · [Backlog](ideas/BACKLOG.md)

What is on the cube now and what is unfinished, as of 2026-11-29. Dated
checkpoint notes up to this date are in the
[state log](history/STATE_LOG_2026-11.md).

## Configuration

- Desktop 16³, brightness 32, UART receiver on, expanded palettes on.
- Protocol v6 between the boards: flash both together.
- Ambient: 83 concepts, 75 enabled, descending, starting with Box. Kaleidoscope plays between Voronoi and XOR Lattice, choosing hexagon/star or hexagon/diamond 50/50 at entry.
- Audio: 29 cards, 26 enabled (Puddles, Attack Monitor and Audio Data Monitor
  off), descending with a 30-second duration. The opening trials are Music
  Surface, Knockout, Beat Architecture, Beat Builder, Crystal, Rail Ride,
  Build and Drop, Singing Cube, Box Music.
  The [catalog](ANIMATIONS.md) lists both decks.
- In an audio mode the Game button steps back one card (temporary, for
  comparing neighbors); Depth toggles Hold.

## Audio system (settled 2026-11-29)

- NEW processing is the reference: input correction for the PCM1808
  module's ~203 Hz roll-off, calibration profiles (`bt-pcm1808`, measured
  2026-11-19, rechecked 2026-11-28 within 0.3 dB), AGC, silence gate.
- Hits: one shared detector, adaptive cutoff, no refractory pause.
- Section scale: volume and spectrum shrink in quiet sections, unchanged in
  drops; proven harmless in replay on four songs. Corner Burst, Puddle Peak
  and Funky Plank stay unscaled.
- Shelved: presence, strong/weak beats, bar start, drop event, more hit and
  tempo tuning. Details in [AUDIO.md](AUDIO.md).

## Accepted visual decisions

- Palette catalog: 49 entries, nine dark ones reserved for box/plane geometry.
- Waterfall: four-face presentation. Volcano: wider single central jet.
- Atomic Orbits, Eye of Sauron, Pinwheel Arms, Sine Wave (with rocking
  variant), Tartan/Passing Planes, PS Galaxy as currently tuned.
- Fractal Cavern, Recursive Cube, Fibonacci Scaffold/Spiral, Coprime Weave,
  Prime Symmetry, XOR Lattice, Voronoi and Hinge Dance folds kept after
  audition. Kaleidoscope combines the two expanding nested-shape looks; final
  visual acceptance remains a physical audition.
- Audio: Plasmoid, Drift Rose and Waverly are the strongest audio routines;
  Freqwave and Funky Plank keep a dim sign of life.

## Open work

| Area | Next step |
| --- | --- |
| Audio trials (2026-11-29): the seven in `AudioTrials.cpp` | Audition on the cube; keep or remove each. Replay on four songs: none pegged or dark; Singing Cube fill follows volume r 0.82-0.91, Knockout brightness r 0.83-0.90; Build and Drop blew up 1-5 times per song on intensity jumps. |
| Box Music v2 (audio trial, 2026-11-29) | Audition the five looks (flow, distance field, tartan, noise, Hiphotic; distortion dropped). Shaders unchanged; their math is repeated in `AudioTrials.cpp`. Replay: flow fill follows volume r 0.77-0.88, tartan r 0.49-0.71; none dark. |
| PS GEQ height | Grows with the square of the level (more exaggerated than GEQ); owner is fine with it. |
| Aurora | Judge on the full-size cube before keep/delete. |
| PS GEQ, PS Attractor | Further visual tuning (flicker, spew, overlapping colors). |
| Calibration drift | Rerun `calibrate.py` after moving the rig, flexing wires and changing power; recalibrate when the new ADC board arrives. |
| OLD audio path | Remove it once NEW has run long enough (serial `ab old` still switches for debugging). |
| Tempo in silence | Verify the beat clock no longer wakes briefly with no music. |
| Full-size installation | Verify topology, UART pins, brightness/power and looks on the physical BurnCube. |
| Dependencies | Pin the command board's Bluepad32 dependency. |
| Depth / SD / DJ | Hooks exist; adapters return no data. |
| Games | Not started ([GAMES.md](ideas/GAMES.md)). |

## Disabled versus deleted

Disabled but kept: ambient Ovoid, Torus, Icons CCW, Text Israel, Noise
Clouds, Meteor 3D, Palette Audition, Fractal Sculpture; audio Puddles,
Attack Monitor, Audio Data Monitor. Enabling a card is a deliberate deck
decision. Removed auditions are recoverable from git history.


## Isolated ensemble branch

`codex/audio-ideas` adds Enso Hoops, Ensemble Sheets and Beat Architecture beside
Freqwave, Waverly and Beat Builder. Existing cards retain order and behavior.
Symmetry Fold is disabled pending a stronger implementation. Audio pipeline,
protocol and command board are unchanged. Work is confined to the managed
worktree initially. The audio AI merged the ensembles in c2fd408; the owner
then authorized integrating the non-audio kaleidoscope follow-up into main.
No additional audio changes or flash are part of this reflection integration.
See [handoff](ideas/AUDIO_ENSEMBLES.md).


## Reflection resurrection, 2026-11-30

The owner's Synesthesia recording prompted a replacement for the quarantined
texture-mirroring idea. Five ambient cards now lead: Kaleido Hexagons, Kaleido
Prisms, Kaleido Diamonds, Stained Hexagons and Diamond Iris. All six faces show
synchronized geometric designs, with clear color groups and an empty interior.
Rendering/coverage lives in GeometryEngine; existing textures and audio routines
are unchanged. Both canvas geometries are host-tested, including reflection,
central symmetry, boundary coherence and motion. Physical audition is pending.

2026-11-30: the five reflection cards are integrated into main by owner request;
full combined validation is recorded with the integration commit.


Latest reflection decision, 2026-11-30: remove all five previous kaleidoscope
cards. Replace with Hexagon + Star and Hexagon + Diamond: filled nested shapes
continuously expand from center to beyond the edges, with fixed orientation,
distinct rainbow colors and colored intersections. All six faces, including
edges/corners, stay lit; the interior stays empty. This supersedes the earlier
rotating outlines and dark-border mapping. Audio work is unchanged.

2026-11-30: merged the two expanding-shape auditions into one Kaleidoscope card
(50/50 per launch), placed between Voronoi and XOR Lattice. Both retain the
six-layer cap, linear interleaving and 1.25-voxel full-brightness boundary blend.
