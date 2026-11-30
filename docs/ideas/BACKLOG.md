# Backlog

[Documentation index](../README.md) · [Sources](SOURCES.md) · [Games](GAMES.md) · [Audio routines](../AUDIO.md)

What is worth building next, in order, as of 2026-11-29. Condensed from the
research rounds (originals in [history/ideas](../history/ideas/)) and updated
with what the cube work since then has settled. Each new routine starts as one
trial card next to the closest existing card and is judged on the cube.

## Settled first (2026-11-29)

1. **Base audio data is done.** Use volume and spectrum (section-scaled),
   the beat clock (`beatAngle(N)`, `beatPulse(N)`) and hits as they are.
   Presence, strong/weak beats, bar start, the drop event and further hit or
   tempo tuning are shelved (see [AUDIO.md](../AUDIO.md)).
2. **What reads on the cube:** continuous, obvious mappings (bigger, brighter,
   fuller = louder), changes on the beat grid, and a dim sign of life. Not:
   routines that rely on catching individual hits.
3. **Apotheneum check (three clips vs their soundtracks):** the light follows
   the tempo grid (changes every beat and every 4 beats) and section loudness,
   not individual hits. Cubina already has both inputs.

## Next: music-driven textures (the Apotheneum direction)

**Box textures on the music** (first trial built 2026-11-29: the Box Music
audio card, five shaders; Tartan not yet). Box patterns with any palette and the linear
flow, noise field, distance field, Hiphotic and distortion shaders (Tartan as
a bonus), driven by three controls:
1. **Percent visible:** show only the part of the texture above a threshold
   set by volume (section-scaled), so quiet music shows a sparse pattern and
   loud music fills in.
2. **Beat-stepped motion:** the flow advances in eased steps per beat; zoom,
   symmetry or count changes every 4 beats (including 1 -> 2 -> 4 -> 8).
3. **Slow sway:** rotation or offset swings once per 8 or 16 beats.

If that reads as musical, carry the same three controls to the arms of Prime
Symmetry and Pinwheel, then to Fractal Cavern (travel by the beat, fold
parameter stepping each beat).

## Already tried (other AI, through 2026-11-29)

Kept: XOR Lattice, Voronoi, Symmetry Fold, Hinge Dance folds, Fibonacci
Scaffold/Spiral, Recursive Cube, Coprime Weave, Prime Symmetry, Fractal
Cavern. Tried and removed: Morph, Field Lines, Hilbert Tracer, flock
(Murmuration), 4D Slice, Truchet maze, 3D SmoothLife, ridged veins,
Isoslices, wide spiral sheet, standalone Origami, release-time Waterfall,
anamorphic text, wrapped emblems; overlap blending skipped. See
[STATE.md](../STATE.md) and the [state log](../history/STATE_LOG_2026-11.md).

## Audio routine ideas, by family

All seven below were built as trial cards on 2026-11-29 (`AudioTrials.cpp`;
Music Sheet, Pond and Grain Crest share the Music Surface card). Status
after audition goes in STATE.md.

1. **Surfaces that move with sound:** Music Sheet and Pond (Cube Light, MIT
   code), Grain Crest (Apotheneum ParticleWave, concept). Trial next to Waverly.
2. **Tension and release:** Build and Drop / Fuses (hex-wall, Apotheneum
   Liftoff, concept). Needs the shelved drop event; wait.
3. **Knockout:** a lit field knocked dark by kicks, then refilling. Next to
   Bouncing Balls Audio.
4. **Beat Builder:** a ring or shell multiplies each beat (1, 2, 4, 8) and
   collapses every 4 beats (Apotheneum film). Next to Freqwave. Overlaps the
   Box texture work; do that first.
5. **Crystal:** grows a layer per beat, then melts.
6. **Paths:** Rail Ride (Cube Light Rail Grind), Beat Mouse.
7. **Shape from pitch:** Singing Cube (standing waves from pitch). Needs a pitch
   feature that was never built; lowest priority.

Dropped by the owner (2026-11-29): Storm (no interest); PS GEQ height change
(its exaggerated height response is not a complaint). Saturation-limit blend
(Voxelite, MIT) stays optional, only if overlapping colors are seen washing
to white.

## Ambient ideas not yet tried

Volumetric spectrogram (audio), scene transitions (crossfade, dissolve, wipe).
The rest of the ambient list has been tried (above).

## Systems

1. Preset and playlist format with stable routine keys and per-routine
   parameter tables (Cube Light, MIT).
2. Watchable replay (host first, later WebAssembly in the browser).
3. Power limiter and crash/health report.
4. Console over WiFi on the render board (next/previous/hold/brightness, then
   presets and playlists; "switch on the beat" timed in beats).
5. Message page, phone game pad, proximity sensor; Ableton Link optional.

## Games

Not started. See [GAMES.md](GAMES.md): Slide (3D color sliding puzzle),
Crossing, a maze chase, then autopilot with takeover for Snake.


## Isolated ensemble auditions (codex/audio-ideas)

Enso Hoops, Ensemble Sheets and Beat Architecture are now implemented as three
separate cards beside Freqwave, Waverly and Beat Builder, respectively. These
are independent Apotheneum-inspired composition experiments, not accepted
animations. Symmetry Fold is quarantined (disabled, callable, XOR-only) pending
a stronger implementation. See [handoff and controls](AUDIO_ENSEMBLES.md).


## Reflection follow-up, 2026-11-30

Replace the quarantined octant-texture audition with five traditional geometric
face kaleidoscopes, based on the owner's Synesthesia screen recording: Hexagons,
Prisms, Diamonds, Stained Hexagons, Diamond Iris. They lead the ambient deck for
comparison. These are not additions to the random texture pool or audio cards.
