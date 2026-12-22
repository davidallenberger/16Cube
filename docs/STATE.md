# Current state and open work

[Documentation index](README.md) · [Audio routines](AUDIO.md) · [Backlog](ideas/BACKLOG.md)

What is on the cube now and what is unfinished, as of 2026-11-29. Dated
checkpoint notes up to this date are in the
[state log](history/STATE_LOG_2026-11.md).

## Configuration

- Desktop 16³, brightness 32, UART receiver on, expanded palettes on.
- Protocol v6 between the boards: flash both together.
- Sine Wave, Rocking Sine Wave and Split Sine Wave color clocks now run at the normal 1x (owner, 2026-11-30; the old 4x was judged wrong).
- Ambient: 90 concepts, 79 enabled (78 on the BurnCube: Julia 3D is off there), descending, starting with Box and the normal Shapes group, immediately followed by Shape Morph. Vapor Burst / Reform is complete, after PS Impact in the Explosions group. Kaleidoscope plays between Voronoi and XOR Lattice, choosing hexagon/star or hexagon/diamond 50/50 at entry.
- Shared audio state (2026-11-30): beat-driven trial cards read the command
  board's running beat clock (8-beat cycles carry across card switches), and
  one Cube Light helper (Music Sheet) is kept warm for the whole
  audio deck by TestDemo::audioRoutineRunning. It starts over after a 1 s gap
  (audio mode left), on a source change, or after 3 s of silence.
- Audio: 42 cards, 34 enabled (Puddles, Puddle Peak, Attack Monitor, Cube
  Division Beat Full Value, Audio Data Monitor, Voice Fountain, Syllable
  Sparks and Julia Volume off; Julia
  Volume off by owner 2026-12-03: not enough going on), descending with a 30-second duration. Pinwheel Arms and Prime Symmetry (animation deck) now use full-value Rainbow colors (owner, 2026-12-03, after the Pinwheel Static side-by-side; the stills left the deck); full value is rule 19 for new cards in docs/AUDIO.md. The Rainbow shader comparison cards (Soap, Distortion Waves, Fluid; no audio) were removed 2026-12-03 (owner: they view alike; Soap and Distortion Waves stay in the ambient deck). Music Box simplification (owner, 2026-12-03): Tartan, Tartan Cycle and Hiphotic left the deck and code (in git); All three Music Box cards are complete (owner, 2026-12-03) and play together among the volume-obvious finished cards: Distance Field, then Linear Flow, then Soap, then Plasmoid Depth Mirror. Descending play now opens with Audio Shapes. Music Box: Soap is complete (owner, 2026-12-03: "a good balance of capturing the beat and volume to move a pattern") and plays among the volume-obvious finished cards, just before Plasmoid Depth Mirror. Palettes: Soap uses full-value Rainbow; Linear Flow keeps the full random pick (legible with nearly any palette, owner); Distance Field draws from its shader's pool (the per-shader block lists below; an 11-palette scored list was used for a few hours first). Current Automated Palette Review (owner, 2026-12-03; animation deck, off, watch only; render-board/src/PaletteReview.h): a full box showing every non-dark palette (WLED and FastLED) on each of Linear Flow, Noise Field, Distance Field, Distortion Waves and Soap that does not block it, 3 s each, palette by palette (164 steps, about 8 minutes), each step printed; holds until Next. When enabled it plays first: it is the last entry of the ordered deck, and descending play starts there. Palette Audition and Shape Color Audition (2026-12-03) were review cards, removed the same day once the owner finished (never committed): see [PALETTE_REVIEW.md](PALETTE_REVIEW.md) and [SHAPE_COLOR_REVIEW.md](SHAPE_COLOR_REVIEW.md). Shape color pairs (owner, 2026-12-03): the five hand-made splits plus Yellow / Fuchsia (the only generated candidate kept; the four-color Merkaba candidates were all rejected) are PaletteUtils::shapeColorPairs in TextureEngine, picked at random and logged by name for Merkaba (two-component), Cylinder, Hourglass (cone, top c1 / bottom c2), Hemispheres and Octahedron. Hemisphere caps are symmetric (owner: both caps c1, body c2); the old accent color is gone. Per-shader palette block lists (owner review, 2026-12-03; TextureEngine's PaletteUtils::paletteBlockedFor), applied to every random palette pick that knows its shader, in addition to the dark list: the busier the shader, the more palettes are blocked, each list containing the one before: Distance Field and Noise Field block 11 (pool 35 of 40 non-dark), Distortion Waves 15 (pool 32), Soap 26 (pool 22). Linear Flow and the other shaders block nothing. Noise Field shader (TextureEngine, owner 2026-12-03: looked jerky): now reads FastLED's inoise16 on fractional time instead of inoise8, which moves in steps of 2 and sometimes steps back; doubled for the palette index, each light stalled about half the frames, then jumped 4 steps. Values stretched 1.17x to keep inoise8's spread. Host: frame-to-frame speed change 0.19 -> 0.10 (Linear Flow 0.12), per-light jerk 0.81 -> 0.57. Then moved off the noise lattice (owner, 2026-12-03: a full box still looked blocky): one noise cell was exactly the cube, so the pattern was pinned to the box edges (edge columns varied 0.88x as much as the middle) and slid straight up; fractional offsets and a slight x/y lean in the drift bring it to 1.01x. Per-light steps p90 27 -> 31, p99 43 -> 53 (Distance Field 48, Distortion Waves 59). Box Music (2026-12-03): Renamed (owner, 2026-12-03): Music Box: Linear Flow, Music Box: Distance Field, Music Box: Hiphotic. Linear Flow's travel is a beat lurch (85% of each step in the first 30% of the beat, 1.3-3 lights by loudness; replay: travel-half p90 change 0.014 -> 0.033, matching the rock's 0.034). Hiphotic's rock and travel are 25% smaller again; Hiphotic Breathe was auditioned and removed the same day. Box Music Fluid and the four fluid versions left the deck (owner: Soap works better; in git). Music Box: Soap (Soap's carried dye on a musical clock, 0.5-1x by loudness, +3x beat shove) plays just before Tartan (owner, 2026-12-03) ; Soap Extreme (0.15-1.2x exponential, +8x beat shove) was auditioned and removed the same day (owner). The three Music Box cards run 24-beat cycles (owner, 2026-12-03): rock 8, travel 8, then freeze 8, where the picture holds still and each beat every light's color moves 1/8 along the card's own palette (~80 ms crossfade); the first freeze beat is the picture as drawn, and the 8th step lands back on the original colors as the rock resumes. Linear Flow flips instead (owner, 2026-12-03): its colors are a straight ramp, so a 1/8 shift looked exactly like another travel step (~1.7 lights); each freeze beat jumps half the palette, original and opposite colors in turn (as Cymatics flips), back to the original as the rock resumes. (The first freeze cut the picture into 8 flat bands and shifted on the first beat; it looked like a different palette and was dropped.) Each card picks its colors once per run and uses them in every phase: Linear Flow and Distance Field a random palette, Hiphotic the HSV wheel (now named so in its debug line). Music Box: Tartan's planes are counted (after Plasmoid) from eased song-range loudness with hysteresis, one even brightness; made extreme (owner, 2026-12-03: hard to tie to the music at 33-88%): 6 steps, across planes alone (~12%), + depth, + height (~33%), then 1-3 planes added to every main plane (58/76/88%); replay lit share p10 23-29%, p50 74-75%, p90 85-89%. Music Box: Tartan Cycle (audition, owner 2026-12-03; plays just before Tartan): Tartan on the others' 24-beat cycle: the planes rock 8 beats (at mid loudness the rock covers about one surge step's distance per beat), surge one step per beat for 8, then freeze 8 (planes and their count hold) while each beat moves every plane's color 1/8 along Rainbow. Air Dancer, complete (owner, 2026-12-03; promoted among the finished physical cards, plays just before Bouncing Balls Wave, after Fire Audio; the Bright audition won and took the name, full value was "very obvious" on the dancers): 6 car-lot tube men standing in a floor ring on Verlet physics, after Bouncing Balls Wave's appeal: air pressure straightens each tube, a sharp fold chokes the air above it, gravity is tempo-tuned; every 2 beats a puff of 1 + 2 x loudness^2 (varied across tubes by a turning wave) throws them up, loud ones to the top row (15-light tubes), and they fold back down by the next puff; silence leaves them flopped. Pinwheel Arms' colors at full value (one rainbow hue per dancer, drifting 21 steps/s) and AA core 0.24. Replay: 2-beat autocorrelation 0.67-0.79, top light p50 11 / p90 14, top row in 4% of frames. Air Dancer No Audio (constant blower and gusty wind) was tried and removed the same day: "the chaos isn't entertaining without the music" (owner). Replay (Levels, Sandstorm, In My Place): 2-beat autocorrelation 0.68-0.88 (Bouncing Balls Wave 0.82-0.85), jitter/swing ratio 0.10 (Wave 0.11). Fire Audio is complete (owner, 2026-12-03: the Voice version won and took the name; the plain and Strong-only versions are in git) and plays among the finished cards, just before Bouncing Balls Wave: volume is the fuel, setting flame size and height; each beat flares it and sends up a puff of sparks that settles back in ~0.4 s; silence lets it die out. The music's impact is 25% larger than the first version: swings from the song's recent level (~12 s memory) are 1.25x, so drops shrink the flame and builds grow it; beat flares and spark puffs are 1.25x; fuel may reach 1.25 (taller and hotter than PS Fire). Voice: the syllable-rate rise and fall of fft bands 4-10 (fast ~40 ms minus slow ~200 ms follower, scaled by the song's own typical swing over ~3 s) warms the flame colors toward yellow at unchanged brightness (capped at a 60% blend) and lifts the flame up to +0.15 fuel; sustained sound adds nothing; instrumental songs' mid-range stabs warm it too. Presence is not used: it measures steady sound, not syllables. PS Fire left the audio deck (2026-12-03); it stays in the ambient deck. Vector Arms Audio (complete, owner grade B- 2026-12-03: "as good as Vector Arms gets"; plays just before Rotating Planes; the comparison original left the audio deck and stays an animation; reworked 2026-12-03: the tip loops and loudness-driven crisp thickness jittered the rays (lesson 17 in AUDIO.md), and a gentle 1-1.6x clock lost the beat (at 16 lights a smooth speed change moves things less than a light). Now the original wander idles at 0.4x and lurches on each beat (+3x on the bass-onset envelope, gone in 0.25 s), stepping a couple of lights along its own path then nearly pausing; replay: motion repeats once per beat r 0.60 vs 0.18 for the original. Rays are GeometryEngine's anti-aliased line at a fixed 0.2-light core radius (owner, 2026-12-03 final regression: loudness no longer thickens them; it was 0.2-0.75 by song-range loudness, first 0.4-1.5, too blurry)). Pinwheel Arms and Pinwheel Arms Audio left the audio deck (owner, 2026-12-03: the original motion is already outstanding and audio added too little); Pinwheel Arms stays in the ambient deck (Singing Cube and all other Checker cards removed 2026-12-01), then Box Music's four looks as separate cards (2026-11-30; Noise removed 2026-12-01). Each look has a Fluid version right after it (trial, 2026-12-02; lessons from Synesthesia's Fluid Body, Churning and Milk & Honey): a music clock that always flows forward, 1x quiet to 8x loud (2^(3 x level)), plus a shove on each beat that coasts away in ~0.25 s, instead of rocking and stepping on the beat grid; Distance's ball size follows loudness above its own recent baseline; Hiphotic's squeeze relaxes like a spring and its colors drift on a slow clock. Box Music Fluid (new) is a marbled domain-warped noise field, Fluid Body's look, flowing on the same clock. The Spotlight cards (Flow, Distance, Hiphotic) were removed 2026-12-02: they did not work. The Grab cards (8 rocked, 8 let go) and Flow Grab's white flash were removed. Floating Rings (formerly Enso Non-Audio) is finished and moved to the ambient deck after Hula (2026-12-03); all ensemble audio auditions are removed. Complete (owner, 2026-12-01), moved among the finished routines: Bouncing Balls Wave (was "Bouncing Wave"; just before Bouncing Balls Audio; launch flash dimmed to white 64 of 255, owner 2026-12-03, replacing the full-flash card), Music Sheet Lurch Smooth Calm (owner, 2026-12-04: replaced Music Sheet, which left the deck; Music Sheet's waves, loudness and varied colors with a beat lurch and turn, anti-aliased as Rocking Sine Wave; Music Sheet Voice, syllables stepping its colors, was tried and removed the same day: too much going on to notice), Cube Division Beat (wireframe, static Spatial Gradient colors) (Tetra Division Beat, an audition right after it so it plays just before, owner 2026-12-03: Cube Division's per-beat pulse on the tetrahedron gap-fill idea, crisp one-light wireframes, static gradient; 8-beat stages 1 -> 4 -> 8 (owner, 2026-12-03: the corner shapes are the interest, so the center has a third of the time): center tetrahedron, its 4 corner pyramids, 8 corner pyramids, the tetrahedron flipping every 24-beat cycle; loudness sets each pulse's reach, so only loud beats close the gap; center seed only while nothing is lit, owner 2026-12-03, as in Cube Division) Cymatics (a big winner; was "Singing Cube 2"; Cymatics Ripple, a Pop-style bass ring added to it, was auditioned and removed 2026-12-03 as overworking a finished card; see lesson 18 in AUDIO.md), Static Cartoons, Audio Rain and Crystal (right after Cube Division Beat, in that order; Rotating Planes (Cube Light port, complete 2026-12-02) plays right after Crystal; Tile Planet (after Synesthesia's HEXOplanet: the 4x4 Hexoplanet renamed, always tumbling about a tilted axis; complete 2026-12-02; colors since 2026-12-04, owner: a random non-solid palette on Uniform Cycle, Spatial Gradient, Linear Flow or Hiphotic, each rising tile a solid cycling Rainbow color at full value) plays right after Rotating Planes; Crystal is complete and on (no further work planned for now): crystal made, then its 8 corner tetrahedra, then unmade in reverse over a mirrored 32-beat cycle with a white pulse on every beat). Puddle Beat (Puddle Peak's bursts on every beat instead of on peaks) replaces Puddle Peak, now off (owner, 2026-12-02: "what Puddle Peak was trying to capture"). Puddle Beat + Peak was removed (owner, 2026-12-03): its peak accents were mostly the same kick drawn twice; see lesson 8 in [AUDIO.md](AUDIO.md#design-principles-2026-12-02). Alternates (owner, 2026-12-02), each right after its routine so it plays just before it: Cube Division Beat Full Value (palette colors lifted to full value, the switch Static Cartoons once had; off until judged on the BurnCube). Frequency Cubes now flips a coin per visit: cubes grow from the center outward or from the 8 corners inward. The deck groups similar cards so the owner can judge them together; it is not a final play order. Freqwave's spheres now carry on past the faces, fading out toward the corners; Freqwave is complete, chosen over Cube Light's audio-ripple, which was removed (2026-12-01). The trials are Music
  Sheet (now the Cube Light Wavy base port, colors at 1x, sensitivity 1.25, 2026-11-30), Cube Division (1 -> 8 -> 27 cells, 8 beats each, pulsing per beat, changes land on beat 1); Beat Builder, Volume Box and Beat Shapes were removed after audition, Crystal, Rail Ride (removed 2026-11-30 with Rail Ride Texture and a Rez Tunnel port: tunnels only read from one side), Build and
  Drop, Singing Cube (replaced by Checker Blocks 2026-11-30), Box Music. Knockout and Beat Architecture were removed
  after audition (2026-11-30), then Grain Crest, Pond and Build and Drop; Beat Builder shows promise, revisit later.
  Audio routines that pick a palette or shader log it ("Colors |" lines), and
  Audio Shapes logs each color change.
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
- Beat clock (2026-12-03): NEW's tempo, phase and lock come from
  `BeatTracker.h` (BTrack-style cumulative beat score, kick-phase arbiter).
  Replay suite, 16 songs: beat F 0.54 -> 0.80, held-out songs 0.54 -> 0.85,
  locked time 35% -> 72%. TempoTracker and the OLD processing path were
  removed 2026-12-04 after the live pass (the command board was over its
  8.2 ms hop budget on 22% of debug lines; both ran every hop).
  Bar scoring (offline only): the beat count slips about once a minute or
  less on clean songs; big bass returns land on beat 1 in 22 of 27 cases.
  Strong/weak beats (2026-12-04): two treble backbeat cues (clap/snare on 2
  and 4) fixed the inverted songs; right 66% -> 83% on 13 songs with
  reliable bars (Superstition 24% -> 100%, In My Place 17% -> 91%). Dubstep's
  snare on 3 still reads as weak. Serial `pair old` returns to the previous
  cues.
  Phrase (2026-12-04, protocol v7): the beat's place in an 8-beat phrase,
  beat 1 set by section changes (drops) and otherwise by strong beats. The
  render board aligns its beat count to it (forward only), so 8-beat cycles
  start on beat 1: right on 82% of beats in replay (72% without section
  changes, 25% chance). Serial `phrase off` returns to an arbitrary origin. Details in [tools/audio_replay/README.md](../tools/audio_replay/README.md).
  Bar start round 2 (2026-12-04 night): a drop whose first bass is a
  pickup on beat 4 now sets beat 1 on the louder beat after it, and a bar
  cue (spectral change per beat slot over about 32 bars) picks beat 1 over
  beat 3. Bar right on the 15 songs judged: +9 points tuning, +16 held
  out, worst -1. Owner's look on the cube (Lay Low) passed 2026-12-04.
- Try set (2026-12-04, protocol v8; examine guide
  [TRY_SET_2026-12-04.md](TRY_SET_2026-12-04.md)): voice level and syllables
  from `VoiceTracker.h` (AUC 0.82 against Demucs vocal stems; Fire's old cue
  0.52), the drop count, elastic steps (`PhraseSteps.h`: an 8-beat card starts
  at once and locks to the phrase by one longer or shorter step). New cards:
  Voice Fountain and Syllable Sparks (both off since 2026-12-04). The owner retired
  the originals 2026-12-04: Crystal and Cube Division Beat are elastic, and
  Fire Audio uses the voice model, under their old names. Audio Data Monitor
  off again.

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
| Audio trials (2026-11-29): the seven in `AudioTrials.cpp` | Audition on the cube; keep or remove each. Replay on four songs: none pegged or dark; Singing Cube fill follows volume r 0.82-0.91, Build and Drop blew up 1-5 times per song on intensity jumps. |
| Box Music v2 (audio trial, 2026-11-29) | Audition the five looks (flow, distance field, tartan, Hiphotic; distortion dropped, noise removed 2026-12-01). Shaders unchanged; their math is repeated in `AudioTrials.cpp`. Replay: flow fill follows volume r 0.77-0.88, tartan r 0.49-0.71; none dark. |
| PS GEQ height | Grows with the square of the level (more exaggerated than GEQ); owner is fine with it. |
| Aurora | Judge on the full-size cube before keep/delete. |
| PS GEQ, PS Attractor | Further visual tuning (flicker, spew, overlapping colors). |
| Calibration drift | Rerun `calibrate.py` after moving the rig, flexing wires and changing power; recalibrate when the new ADC board arrives. |
| Live-pass fixes (2026-12-04 evening) | Checked live 2026-12-04 (5 songs, card change every 15 s): no tempo dip at 44 of 45 mid-song card changes (the one dip was the command board briefly unsettled in Superstition, not the card change); Still D.R.E. bar right 2% -> 90% after silence; Superstition starts on the wrong bar and corrects itself by 90 s. Work improved only on fast songs: median 6.2 ms, but 8.5 ms on Still D.R.E. (over budget on 66% of lines, no samples lost). |
| BeatTracker predict speed-up | Flash the COMMAND board. The once-a-beat forecast was the slow-song cost; restructured, bit-identical, 2-3x faster on the Mac. Check `Work=` on Still D.R.E. (was 8.5 ms median). |
| Retired originals and elastic cards (render) | Flash the RENDER board. Crystal and Cube Division Beat are elastic and Fire Audio uses the voice model, under their old names; Tetra Division Beat, Cymatics and both Music Box cards (Linear Flow, Distance Field) are elastic too (Music Box: only the rock stretches). Voice Fountain, the Audio Data Monitor and Syllable Sparks are off, so descending play starts at Audio Shapes. Linear Flow's freeze flips on its first beat (it used to flip from the second). Look for: each card starting at its first stage, stage changes on beat 1, no skipped stages after a drop or a bar correction. |
| Beat after silence | Live songs start after silence; replay then loses beat F on Lay Low (0.88 -> 0.63: the intro locks at 163 BPM) and In My Place (0.98 -> 0.86). Investigate. |
| New beat clock (2026-12-03) | Weak spots: half-time songs run at double tempo; long beatless builds. |
| Strong/weak beat cues (2026-12-04) | Same flash. Compare with serial `pair old`. |
| Phrase / bar start (2026-12-04) | Same flash. The Audio Data Monitor card (on, plays first): its floor shows the beat of the 8-beat phrase (beat 1 red, full brightness once a drop set it). Watch an 8-beat routine (Crystal, Cymatics) across a drop; compare with serial `phrase off`. Each re-alignment moves 8-beat cycles forward at a bar line (about 1 a minute). |
| Try set (2026-12-04) | Same flash. Follow [TRY_SET_2026-12-04.md](TRY_SET_2026-12-04.md): serial `voice on|off`, `drops on|off`; the alternate cards next to their originals. Decide keep / drop / tune for each. |
| Tempo in silence | Verify the beat clock no longer wakes briefly with no music. |
| Full-size installation | Verify topology, UART pins, brightness/power and looks on the physical BurnCube. |
| Full-value colors on the BurnCube | Consider how Cube Division Beat Full Value (palette colors lifted to full value) actually looks on the Burning Man cube before turning it on; the card is off (owner, 2026-12-02). |
| Dependencies | Pin the command board's Bluepad32 dependency. |
| Depth / SD / DJ | Hooks exist; adapters return no data. |
| Games | Touch game pad on the guest page (http://192.168.4.1), beside Animations ([WEB_REMOTE.md](ideas/WEB_REMOTE.md)), played on the desktop cube. Second round (fixes, Rubik's by flicking, Frogger, Pacman) and Shape Fun (tap a shape, it lands and fades) built; 15 Puzzle and 2048 built 2026-12-21; Draw 3D removed 2026-12-20 ([GAMES.md](ideas/GAMES.md)). |

## Disabled versus deleted

Disabled but kept: ambient Ovoid, Torus, Icons CCW, Text Israel, Noise
Clouds, Meteor 3D, Palette Audition, Fractal Sculpture; audio Puddles, Puddle Peak, Julia Volume,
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

2026-12-03: Tetrahedron Companions is now a separate ambient card immediately
after Tetrahedron and before Octahedron. Original Tetrahedron expansion is
restored; its former 50/50 companion selection is removed.

2026-12-03: retained Tetrahedron Companions and added Tetrahedron Gap Fill for
the exact four corner pyramids. Both auditions temporarily lead the ambient
deck, Companions first, Gap Fill second. Original Tetrahedron stays unchanged.

2026-12-03: owner declared Floating Rings finished. Renamed from Enso Non-Audio,
moved implementation into Streamers.h and ambient playback immediately after
Hula; removed its audio entry. Final wandering geometry/colors are preserved.

2026-12-03: removed white flashes from both tetrahedron auditions. Gap Fill now
expands and contracts the center first, then expands and contracts its four
corner pyramids, then inverts. Companions retains its held-center sequence.

2026-12-03: added adjacent Same Palette cards for each tetrahedron audition,
sharing the main texture state with its companions. Contrasting originals
remain; both pairs temporarily lead the ambient deck. No geometry/timing change.

2026-12-03: removed both contrasting-material tetrahedron cards and their color
selection code. The remaining two share the center texture throughout, named
Companions and Gap Fill. Their peak hold now uses the classic 3 × speedMs rule
(normally 150 ms), replacing the former 320 ms white-pulse interval.

2026-12-03: added two Gap Fill auditions that append an eight-pyramid stage
after the center/four-pyramid sequence: inward from corners and outward from
center. Existing two tetrahedron cards unchanged; shared texture and classic
hold timing apply throughout.

2026-12-03: removed Tetra Gap Fill 8 Center and its geometry mode. The remaining
8 Corners card alternates four/eight pyramids on successive center tetrahedron
cycles instead of drawing both within each cycle. Ordinary Gap Fill is unchanged.

2026-12-03: added two true-volume kaleidoscope auditions at the ambient head:
Kaleido Crystal 3D (open nested cube/octahedron frames) and Kaleido Tunnels 3D
(three mirrored tunnel axes with outward-travelling polygon rings). Original
face-based Kaleidoscope and all existing tetrahedron behavior are unchanged.
Both new trials require physical audition before keep/delete decisions.

2026-12-03: merged the Companions and alternating four/eight corner treatments
into classic Tetrahedron expansion, selected 1/3 each with original expansion.
Standalone auditions and four-only Gap Fill removed. All treatments honor
normal solid/wireframe selection and share their material; tumbling unchanged.

2026-12-03: both volumetric kaleidoscope trials now continuously color the
whole volume at a 16% source-brightness baseline, with the existing moving
patterns rising smoothly to full brightness. Existing face-based Kaleidoscope
and all other geometry retain their prior coverage behavior. Physical audition
is needed to judge foreground obscuring the cube interior.

2026-12-03: removed both volumetric kaleidoscope trials after audition, including
their exclusive geometry queries and background-fill rasterizer option. Original
face-based Kaleidoscope remains unchanged. No replacement snowflake is coded yet.

2026-12-03: added Growing Crystal at the ambient head: continuous eight-stage,
16-second geometric cycle with face-grown pyramids, regular/oblique hexahedra,
beveled cube and octahedron. Shared core geometry/rasterization, full source
Rainbow hue cycling, no background. Physical audition pending.

2026-12-03: Growing Crystal now holds each form for two seconds and prints its
name at the start of the hold; morphs remain two seconds, total cycle 32 seconds.

2026-12-03: replaced Growing Crystal with Shape Morph: full-size cube → beveled
cube → octahedron → hourglass → mirrored hemispheres and reverse, fixed cyan
throughout. Two-second named holds / two-second morphs retained, 32s cycle.

2026-12-03: Shape Morph now chooses uniformly among the other four forms at
each arrival, with no fixed sequence or return. Starts at cube, keeps the 2s
named holds and 2s transitions, and prints next target beside the held form.

2026-12-03: Shape Morph now selects a new stationary gradient/solid material
at each arrival via TextureEngine's new centralized static-only picker (33%
vibrant solid / 67% spatial gradient, full pool, dark palettes excluded). No
texture advancement. Standard per-material serial logs identify the choices.

2026-12-03: Shape Morph now crossfades current/next stationary materials during
the middle of the morph (25–75% progress); arrival has no palette jump. Initial
cube grows from nothing for two seconds before its first named hold.

2026-12-03: shortened Shape Morph inspection holds to one second; two-second
morphs and two-second startup growth remain unchanged.

2026-12-03: shortened Shape Morph holds again to 0.5 seconds; two-second
morphs and startup growth remain unchanged.

2026-12-03: Shape Morph accepted complete and moved immediately after the Shapes
group in actual playback. Removed hold/shape-name and introductory debug prints;
standard material-selection logs remain. No timing or visual changes.

2026-12-03: disabled the Fibonacci Spiral variant, retaining its code; the
existing card now always runs Fibonacci Scaffold, with its eight-plane trail
and deck position after DNA Spiral unchanged.

2026-12-03: Liquid Sculpture audition at the ambient head: single thick torus
under invertible shears, positive scales and shared tumble; rainbow follows the
undeformed material coordinates. Underlying solid stays connected; 80-second
six-neighbor connectivity checks for lit and bright-core voxels pass on both
canvases. No changes to completed Shape Morph. Physical audition pending.

2026-12-03: enlarged Liquid Sculpture into a broad single stirred solid with
eight original rainbow regions, 2.7x deformation time and strong pulls/folds.
Replaced fit-to-sphere shrinking with bounded coordinate compression. Shared
core raster cleanup preserves one connected bright body plus AA fringe, using
2KB of the existing 8KB arena on 16³. No changes to other animations.

2026-12-03: Spring Sculpture added at the ambient head, before Liquid Sculpture.
One floor-supported three-turn spring with a weighted top, gravity, damping,
compression/contact rebound, lateral movement and occasional randomized kicks.
Core helix/capsule rendering, fixed material rainbow, fixed-step integration;
no changes to existing routines. Physical audition pending.

2026-12-03: replaced fixed-base Spring Sculpture with continuous adjacent-face
walking. Starts on a vertical wall, first lands on floor center, then chooses
among the four neighboring face centers. Support ends alternate, each landing
compresses/rebounds with renewed energy; material rainbow and coil frame persist.
120-second route/render checks reach all six faces on both canvases.

2026-12-04: Spring Sculpture now drops from ceiling to floor first, then travels
between adjacent face centers. BOTH ends release during 0.65s flights; one
compression/rebound immediately launches the next leg (0.16–0.55s landing
phase). Stiffness 144, damping 10. Tests explicitly reject departure-face pinning.

2026-12-04: replaced rejected Liquid Sculpture with Vapor Sculpture on the same
card, behind Spring Sculpture. Hollow rolling membrane, broad openings and
faint/thin edges around a connected bright core. Rainbow stays material-attached;
actual density brightness and hollow-interior tests added. Shape Morph unchanged.

2026-12-04: Spring Sculpture now uses a random starting wall point and distant
random targets, alternating walls with floor/ceiling. Full end turns replace
pointed hubs; seven color regions use equal measured wire lengths. Delayed
trailing motion exposes much greater extension (1.6–10.8 voxels on 16³).
Vapor Sculpture now uses 450ms eased pose blends and frozen 200ms holds. Cached
overlapping poses remove live component-selection jumps; two compact poses fit
the existing 8KB arena, with geometry preparation confined to holds.

2026-12-05: added smaller two-/three-spring cards immediately after the original
(72% / 58% size), with independent seeds and phases using shared physics/rendering.
Replaced gas still-pose dissolves with live intermediate deformations over 450ms,
then exact 200ms holds. A coarse sampled field reduces expensive work; removed
repeat/fallback preparation that could freeze progress. Cleanup yields during
long work and follows the prior occupancy mask. One RGB565 hold cache reuses
the 8KB arena; no new heap allocation.


2026-12-05: tripled all gas holds to 600ms. Auditions now compare the existing
450ms live gas morph, a 900ms live morph, and a 900ms coordinated particle
scatter/reform card. The last uses 128 material-colored particles / eight roots
and 7,936 of 8,192 shared scratch bytes; no extra image cache or heap allocation.
Added Synchronized Slinky ahead of the independent one/two/three spring cards:
two matching coils share a clock, visit high wall -> floor -> opposite wall ->
ceiling, then smoothly turn the route 90 degrees clockwise during departure
from the ceiling. The prior independent spring cards remain available.


2026-12-05: owner ended spring exploration: retained the original single spring,
disabled its card, deleted the independent two/three and synchronized pair cards
and pair-specific code. Removed the two continuous-gas auditions. Particle-based
Vapor Scatter / Reform is now the base (unchanged 0.9s transition / 0.6s hold).
New head card Vapor Scatter Wild extends the transition to 2.4s with changing
root directions, stronger curl, individual particle variation and later gathering;
its 0.6s hold and 7,936-byte arena usage match the base. Both preserve material
colors and share the existing particle/geometry engines. Physical audition pending.


2026-12-05: replaced Vapor Scatter Wild after owner feedback that its colored
chunks reveal the eight-driver grouping. New head card Vapor Flow samples one
continuous spatial curl field per particle (two wave scales), adds brief outward
expansion, then gradually gathers into the next form. Groups/colors have no role
in its trajectory. Original Scatter / Reform remains unchanged beside it.
Flow duration 2.4s, hold 0.6s, 128 particles, 7,936 shared scratch bytes, no heap.
Field implementation belongs to ParticleEngine; target geometry/material mapping
remain in GeometryEngine. Physical audition pending.


2026-12-05: retired the original Scatter / Reform card, retaining Vapor Flow as
comparison. New ambient head Vapor Burst / Reform breaks the sculpture into
independent spherical fireworks-style launches, then gravity/drag and gradual
gathering reform the next shape. Compact storage fits 170 sparks and targets
in 8,160 shared bytes. Uses fractional Wu points (brightest-color overlaps) instead
of expanded bright sphere cores, addressing visible 2x2x2 blocks. Existing Wu
callers retain additive behavior. Carried rainbow, 2.4s action / 0.6s holds.


2026-12-05: Vapor Flow and Vapor Burst / Reform now normalize their source colors
through the existing PaletteUtils::fullValue helper (peak channel 255) and remove
density dimming. Coverage antialiasing remains. Particle counts, motion and
scratch allocations are unchanged. Targeted both-canvas checks cover full-value
source colors, density-independent drawing and preserved fractional Wu coverage.


2026-12-05: promoted Vapor Burst / Reform to complete, immediately after PS
Impact (near Fireworks and Atom Smasher), restoring the Shapes opening. Deleted
Vapor Flow and the retired scatter/flow trial implementation. Burst remains
170 particles, full-value material rainbow, antialiased points, 2.4s motion and
0.6s hold. Removing obsolete fade/root/cache state reduces its scratch use to
6,800 bytes with identical motion/rendering. The original single spring remains
disabled; rejected liquid sculpture and other spring/gas auditions are removed.
