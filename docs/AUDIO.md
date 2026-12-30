# Audio routines

[Documentation index](README.md) · [Animation catalog](ANIMATIONS.md) · [Audio data contract](architecture/DATA_AND_AUDIO.md)

Three parts: **inputs** (what a routine can read), **design principles**
(what the owner's judgments on the cube taught us), and **routines** (one
entry per audio routine in descending deck order: intent, what was tried
and removed, what succeeded). Intentions are the creator's, paraphrased
from design conversations and cube feedback. Source and the catalog stay
authoritative for controls; full audition journals are in
[history](history/README.md).

## Inputs: what routines can use

- **Volume and spectrum** (`volumeSm`, `fftResult`, ...), already scaled by
  the **section scale**: unchanged in drops, down to 0.45 in the quietest
  sections, so breakdowns look smaller than drops. `unscaled()` gives the
  values as sent (Corner Burst, Puddle Peak and Funky Plank use it; they
  failed the no-harm check).
- **Beat clock**: `beatAngle(N)`, `beatPulse(N)`, `bpm`.
  - New clock 2026-12-03: on the beat about 80% of the time on 16 songs.
  - Protocol v7 (2026-12-04): the count is aligned to the 8-beat phrase
    (`beatInPhrase()`), so 4/8/16-beat cycles start on beat 1 of a bar
    about 82% of the time in replay. Re-aligning only moves forward.
  - Live-pass fixes 2026-12-04: a card change no longer resets the clock
    (it used to dip to 12 BPM for ~1.5 s); strong/weak beats correct a
    drop's wrong beat 1 after 16 beats; the replay suite starts each song
    after 8 s of silence, as live (bar right 64% on the 11 reliable songs,
    beat F 0.77). Beat 1 vs beat 3 is still set only by drops.
- **Tempo lock** (`tempoLocked`, 2026-12-05): true while the beat tracker
  is locked. Only then is `bpm` trustworthy (rule 20).
- **Hits**: bass, mid and treble attacks from one shared detector
  (adaptive cutoff, no pause). Catches about two thirds of strong onsets.
- **Shelved but sent** (protocol v6), used by no routine: `intensity`,
  `presence[3]` (sustained pitched sound per range), `beatInPair()` (strong
  vs weak beat; treble backbeat cues added 2026-12-04, right on 83% of
  beats in replay).
- **Try set** (protocol v8, 2026-12-04): `voiceLevel()` (someone singing,
  0..1; AUC 0.82 against vocal stems), `syllableCount` and `sectionCount`
  (wrapping counters: compare with the last value seen), and
  `PhraseSteps.h` (elastic steps that lock a card's own 8-beat cycle to
  the phrase). See [TRY_SET_2026-12-04.md](TRY_SET_2026-12-04.md).

<a id="design-principles-2026-12-02"></a>

## Design principles

From the owner's judgments on the cube (2026-12-02, updated 2026-12-05).
Rule numbers are kept stable because code and docs cite them.
"Brighter = louder" is withdrawn.

### What wins (owner's grades, 2026-12-02)

- **A. Music as energy in a physical system.** The beat injects energy
  (launch, kick, spray, burst); gravity, damping or decay take it away.
  Bouncing Balls Wave and Audio, PS GEQ, Music Sheet Lurch Smooth Calm,
  Static Cartoons. Candidate: Fire, with volume as flame energy.
- **B. Volume sizes an organic form.** Plasmoid, Drift Rose, Waverly.
- **C. The beat brings fresh structure that evolves in 8-beat steps.**
  Cymatics, Cube Division Beat, Tile Planet.
- **D. Beauty first.** Audio amplifies an attractive motion; it cannot
  rescue a dull one. Rotating Planes is an A with or without audio; Funky
  Plank a C for being banal.
- **Audio-native beats retrofit.** One Rubik's move or Tetris row per beat
  did not appeal. If you retrofit, use A's physics (a kick that springs
  back), not a mechanical step.
- **Smooth motion on the beat clock alone is fragile.** It exposes every
  BPM error (Breathe, C).

### Cause and effect

- **1. Recognizable without decoding.** A sound you hear makes a change
  you recognize at once.
- **2. Loudness drives geometry, never brightness.** Size, reach, swing,
  speed, count.
- **3. Size uses the song's own range.** Map from its recent quiet-to-loud
  span, so quiet passages are small and loud ones big at any overall
  level. A size or fill element is pegged at maximum under ~10% of the
  time (full-volume textures excepted).

### Choosing the driver

- **4. Smooth things follow volume; stepped things follow the beat.**
  Fields, lit share and wave height are smooth; colors, counts, positions
  and new content step.
- **5. Together: the beat says when, volume says how much.**
- **6. A beat step still eases.** Surge and settle, or a ~0.1-beat
  crossfade. Never a hard flip, unless the cut is the event (rule 7).
- **7. The beat never changes the whole cube at once.** Change part of it,
  or softly.
  - Exception (owner, 2026-12-04, from an Apotheneum video): a hard cut to
    a whole new picture with a moment of black between reads as the beat
    itself (Lattice). Fast music only: below ~100 BPM it felt frenetic, so
    gate it on a locked tempo (rule 20).
- **8. Hits are accents, not the base.** Detected hits alone look random
  when some are missed; build on the predicted beat or volume.
  - Don't stack hits on beats for the same element: in dance music the
    hits *are* mostly the kick. Puddle Beat + Peak (removed 2026-12-03):
    87% of its peak bursts landed 100-125 ms after the beat burst (the
    same kick twice), only ~0.1 per beat were true off-beat accents.
  - Hits earn a place on a different element or sound (treble sparkle).
  - For singing use `VoiceTracker` (voice level, syllables), not mid-band
    swing: against Demucs vocal stems the mid-band cue was chance (AUC
    0.52), the voice level 0.82. Fire Audio switched 2026-12-04.

### Beat cards

- **9. The recipe:** sharp onset, short life (well under a beat), dark
  around it, spread through the whole volume, new content each time.
- **10. No dead beats.** Every beat shows something, rests included.
- **11. Cycles total a multiple of 8 beats and run on elastic steps**
  (`PhraseSteps.h`, owner 2026-12-04).
  - Start the first stage at once, never skip, reach the phrase line by
    making one step slightly longer or shorter.
  - Stretch where it doesn't show (rests, the rock, repeat pulses); keep
    counted steps exact (growth layers, a freeze's 8 color steps).
  - A drop restarts the cycle. Reading stages off the shared beat count
    makes them jump ahead whenever the phrase moves.
- **12. Let the picture evolve.** Step the mode, count or colors every
  8-16 beats. A new stage shows itself on its first beat (Linear Flow's
  freeze that only stopped moving on beat 1 read as a skipped flip).

### Space and look

- **13. Leave empty space.** Clear shapes in a see-through cube beat dense
  fills.
- **13b. A plane in a 16³ cube is a wall.** 256 lights hide everything
  behind them; crossing planes (Tartan, lit 23-89%) became mush. Lines on
  a surface (an LED wall's cross hatch) become rods in a volume: a sparse
  lattice of one-light rods, see-through from every side (Lattice).
- **14. Never look dead.** Keep a dim sign of life in silence.
- **15. Crisp or anti-aliased: speed first, then shape** (owner, 2026-12-18;
  all cards, ambient and audio; was "Crisp lines, soft surfaces"). Speeds
  are in lights per second, desktop. The BurnCube runs most cards at half
  speed and is the judge.
  - **15a. Fast: crisp.** The eye blends the steps; anti-aliasing only dims
    and softens. Sine Wave (up to 59), Hinge Dance (outer edge about 38),
    Splat.
  - **15b. Large tilted or curved surface: crisp.** Its lights change at
    different moments, which hides the steps. Saddle, Sine Wave.
    Exception: a slow sheet. Music Sheet drifts between beats, and crisp it
    "looks dumb" (owner, 2026-12-04), so it stays anti-aliased
    (`drawStrandVoxel`).
  - **15c. Thin, slow, and turning or at odd angles: anti-aliased.** Nothing
    hides a jagged line. Pinwheel Arms (tips about 14), Prime Symmetry,
    Coprime Weave, Vector Arms, Fibonacci Scaffold while it turns.
  - **15d. Lined up with the lights: crisp, full brightness.** Rows and exact
    45-degree diagonals have no steps to hide. Tetrahedron wireframes,
    Fibonacci Scaffold when square. Anti-aliased code must not light the
    neighbors of a line that sits exactly on a row.
  - **15e. Large, flat and slow: judge by eye.** The whole sheet steps at
    once, but anti-aliasing splits it into two dim layers. Hinge Dance:
    crisp won on the BurnCube (owner, 2026-12-20), as did Sine Wave. Small
    faces are different: Moving Boxes (5 lights wide, about 9) is anti-aliased
    (owner, 2026-12-23).
  - Particles may be soft (PS GEQ, an A). Use restraint about extra
    simultaneous motion.
- **Fun and beauty count on their own.** A card can earn an A with no
  obvious audio tie (Rotating Planes; Freqwave a B).
- **19. Full-value colors.** New cards lift each palette color so its
  brightest channel is 255 (`PaletteUtils::fullValue` in TextureEngine.h;
  `paletteColor` in AudioCards.h adds a rainbow fallback for
  near-black entries). FastLED's Rainbow dims orange, yellow, teal and
  purple to ~67%; on the cube that is lost brightness. "Very obvious" on
  Air Dancer, subtle but kept on Pinwheel Arms and Prime Symmetry. Fades,
  AA edges and dim-for-life lights still scale from the full-value color.

### Motion

- **16. Beat motion is visibly discrete.** A small move on the beat with
  near-stillness between (Rotating Planes' kick, Tile Planet's columns).
  Very slow tempo-driven movement reads better than continuous drift.
  Candidates: tumbling, sine waves, the arms (Vector, Plasma, Prime,
  Pinwheel, Caprice, Coprime Weave).
- **17. Audio moves things along their path, never off it.** Thickness
  changes slowly or not at all. A surge along a path reads as music
  (Rotating Planes); jiggling a straight line reads "spazzy" (Vector Arms
  Audio's tip loops). Flowing forms absorb jitter; straight lines show it.
- **18. Don't overwork a finished piece.** Adding to something outstanding
  makes it worse (Pinwheel Arms with kicks; Cymatics Ripple "too much").
  Put a new idea on a new card, and give that card room: Music Sheet
  Voice put syllables on the busy sheet's only free channel and it was
  "too much going on to notice".
- **18b. Rods stay straight.** Moving a whole rod sideways (slide,
  scissor, sway) reads well; bending it did not.

### Tempo

- **20. Trust the BPM only while locked** (`AudioFrame::tempoLocked`).
  Unlocked it is a guess, often double the felt tempo on beatless music:
  four Enya tracks were locked 1-6% of the time and read 133-166 BPM for
  66-85. Rhythm-suite EDM is locked 61-98%. Anything that changes
  character with tempo checks the lock first. Lock does not catch a firm
  octave error (Lose Yourself, Get Ur Freak On lock at double tempo).

### Auditioning

- **21. Change one thing at a time.** Hold everything but one variable for
  8 beats, step it in a fixed order, log each step on serial. Lattice's
  first version rolled spacing, axes and motion every second and the owner
  could not tell which motion failed.

### The creator's aim

I want a visible cause and effect: something I hear should produce a change
I recognize without decoding the animation. A cube adds depth but hides
its interior, lets unrelated activity overlap, and exposes big jumps at
sixteen voxels per axis. Organization, readable color, activity near the
faces and restraint about extra motion matter more than theoretical
complexity. Volume, a real attack and a predicted beat serve different
purposes; don't swap one for another just because all can make light move.

## Routines

A new or renamed card also needs its line in `AudioCardText.h` and its drawing
in `MusicArt.h` (the page's Music app); `card_index_test.py` checks both.

In descending play order (the order the deck plays them). Grades are the
owner's (2026-12-02 unless dated). Off cards are listed where they sit.

### Audio Shapes

**Intent.** Familiar tumbling objects keep their appeal while the music
changes something obvious about them: the colors change on the music, and
movement separates quiet music from energetic music.

**Tried and removed**
- Body and cap colors chosen by bass and midrange activity.
- Cooldowns and every-fourth-event rules on kicks: the change stopped
  looking connected to what I heard. Delaying the detector's output to
  match my counted events was not what I meant.
- Kick-driven color changes (the first bass kick after 4 beats), replaced
  2026-12-01.
- A beat-stepped tumble card (2026-12-01): I dislike beat-to-spin.
- Mirrored cone and hemisphere auditions.

**Success**
- Cylinder (different ROYGBIV body and cap colors) or octahedron
  (contrasting halves), 50/50; the body changes color every 8 beats on the
  beat clock.
- Speed from very slow idle up to three times the base rate, by BPM.
- Eight corner cubes give a separate volume response, growing from their
  inner corners (smaller on the cylinder), with softened size and a slow
  faded color cycle. Section scale: 0.88-0.95 in quiet sections.
- Grade B.

### Frequency Cubes 8 Bands Corner

**Intent.** An equalizer of objects whose size I can read, each band
anchored to a stable place and color: low bands low, high bands above,
clockwise. Brightness stays strong and size does the explaining.

**Tried and removed**
- Sphere versions.
- Sixteen-band and ordinary centered-growth cube versions.

**Success**
- Eight cubes (sixteen bins merged into eight bands); a coin flip per
  visit grows them from the center outward or from the 8 corners inward.
- Smoothed size response (not blurred geometry), a minimum one-point
  presence per band, controlled release with a responsive rise.
- Grade C (GEQ issues: jitter, saturation). Section scale strongest here:
  0.32-0.48 in the quietest sections.

### Frequency Planes / Discs

**Intent.** Frequency as occupied space: horizontal planes mirrored about
the middle, eight bands in rainbow order, each plane's area the strength
of its band, so an altitude and color always mean one band.

**Tried and removed**
- An early smoothing pass that made the routines look almost frozen.

**Success**
- Planes and filled discs merged into one coin-flip card at my request.
- Full-color geometry with softened size changes, not dimming.
- Grade B. Section scale: 0.59-0.70 in quiet sections.

### GEQ

**Intent.** A dependable frequency reference: bars around the faces in a
stable low-to-high order and a center sphere for bass, the baseline for
judging fancier versions. Silence still leaves something alive.

**Tried and removed**
- A moving texture on the bass sphere (motion without clearer bass).
- Repeatedly changing the command board's noise gate for silence.
- A redundant bar-like PS audition.

**Success**
- **Surround GEQ** two thirds of the time (uses the faces, where LEDs are
  easiest to see), **Inward GEQ** one third.
- Full-brightness minimum row and a small static-rainbow center sphere.
- Grade B ("only okay"). Section scale: 0.43-0.59 in quiet sections.

### PS GEQ

**Intent.** WLED's particle equalizer on the cube: colored streams that
stay restrained, then spew sideways, launch high, fall under gravity and
look almost liquid, with every frequency given room to be seen.

**Tried and removed**
- Early versions that looked like weak conventional bars.
- Older comparison cards.

**Success**
- Three equally chosen layouts: **PS GEQ 4** (2×2 same-band clusters in
  four floor blocks), **PS GEQ 16** (each band a 4×4 tile), **PS GEQ 32**
  (eight bands, each a 4×8 patch).
- Launch batches varied in speed and lifetime, speed 165, a
  full-brightness floor row, a brief afterimage; new particles don't
  overwrite existing colors.
- Grade A: fun counts, and particles needn't be crisp. Some flicker is
  unexplained. Section scale: 0.46-0.63 in quiet sections.

### Fire Audio

**Intent.** Music as fuel: volume sets the flame's size and height, each
beat flares it, singing warms it, and silence lets it die out.

**Tried and removed**
- The plain and Strong-only versions (the Voice version won and took the
  name, 2026-12-03).
- The mid-band voice cue (chance against vocal stems), replaced by the
  command board's voice level and syllables (2026-12-04).
- Presence as a voice cue: it measures steady sound, not syllables.
- PS Fire in the audio deck (stays ambient).

**Success**
- Swings from the song's recent level (~12 s memory) at 1.25x, so drops
  shrink the flame and builds grow it; each beat flares it and puffs
  sparks that settle in ~0.4 s; fuel up to 1.25.
- Voice warms the colors toward yellow at unchanged brightness (≤60%
  blend) and lifts the flame up to +0.15 fuel.
- Complete (2026-12-03); the physical-energy family (grade A pattern).

### Air Dancer

**Intent.** Car-lot tube men, after Bouncing Balls Wave's appeal: puffs of
air on the music throw them up and they fold back down.

**Tried and removed**
- Air Dancer No Audio (constant blower, gusty wind): "the chaos isn't
  entertaining without the music".
- The non-full-value colors (the Bright audition won and took the name).

**Success**
- 6 tubes in a floor ring on Verlet physics: pressure straightens a tube,
  a sharp fold chokes the air above, gravity tuned to the tempo.
- Every 2 beats a puff of 1 + 2 × loudness² throws them up (loud ones to
  the top row); silence leaves them flopped.
- Full-value Pinwheel Arms colors were "very obvious". Complete
  (2026-12-03).

### Bouncing Balls Wave

**Intent.** One ball per floor column, kicked by crossing waves every 2
beats, then only gravity: the airborne balls draw the wave as it rises,
peaks and falls apart.

**Tried and removed**
- A full-brightness launch flash (dimmed to white 64 of 255, 2026-12-03).
- Balls changing color in flight.

**Success**
- Gravity follows the tempo so an average ball lands on the next kick;
  loudness sets the height; kick height ×1.5 (the tallest may leave the
  top and fall back).
- A random palette laid on the floor by the static Spatial Gradient; each
  ball keeps its floor spot's color; resting balls dim.
- Grade A.

### Bouncing Balls Audio

**Intent.** The balls' motion makes the musical event obvious despite
the chaos: a floor section gets a volume-scaled upward kick on the beat,
with leftover energy and variety so the group doesn't move in lockstep.

**Tried and removed**
- A traveling wave through the active group.
- Random palettes and moving textures.
- Weaker checkerboard patterns, then the single-set **Clockwise** pattern
  (2026-11-29).

**Success**
- Beat tracking was very good from the start (one section per beat).
- 65% retained bounce energy and controlled variation within a group.
- Always paired **OrbitInward** (opposed locations moving inward) in
  rainbow colors; nothing launches in silence.
- Grade A.

### Music Sheet Lurch Smooth Calm

**Intent.** Cube Light's "Wavy base" sheet, which never looked quite like
the browser, made musical in our own way: the waves lurch on each beat.

**Tried and removed**
- The original Music Sheet port (left the deck 2026-12-04; code kept for
  `tools/cube_light_compare`).
- Crisp versions (Lurch, Lurch Calm): a crisp sine sheet looks wrong next
  to our anti-aliasing.
- Lurch Smooth (song-range loudness ×1.2, full value).
- Music Sheet Voice (syllables stepping the palette): "too much going on
  to notice".

**Success**
- The waves' clock idles at 0.4x and lurches +3x on each beat (gone in
  0.25 s, ~3 lights of flow per kick); the field turns ~13° per kick.
- Anti-aliased as the former Sine Wave Smooth's rocking wave (`drawStrandVoxel`), at
  Music Sheet's own loudness and colors.
- Music Sheet was a grade A; this replaced it.

### Funky Plank

**Intent.** Something unlike a smooth spectrum surface: columns of
discrete color blocks moving through history, eight bands each two
columns wide, wrapped around the side faces.

**Tried and removed**
- The first, nearly invisible version (thresholding; mostly red to yellow).
- Continuous shades within a range.

**Success**
- Each level range picks one canonical ROYGBIV color with hard edges.
- Out of the section scale (its buckets went dark); dark rows keep a dim
  rim outline.
- First called good, then grade C: banal, I can't tell anything from it.

### Lattice

**Intent.** The Apotheneum video's cross hatch, where each hit cuts to a
new picture, made to work in a volume: rods instead of planes, calm on
slow music and cutting on fast music.

**Tried and removed**
- Tartan's crossing planes (walls that hide the cube).
- Three rod axes (chaos); rolling spacing, axes and motion every picture
  (couldn't judge which motion failed).
- Orbit and Snake (bent rods) motions.
- Lattice Flip alone (0.2 s on, then black: too much black) and Lattice
  Mix (frenetic only), merged into this card 2026-12-05.
- Blending Lattice into Cube Division's progression.

**Success**
- Crisp one-light rods along 2 axes, spacing 3-5, each its own full-value
  Rainbow hue, moving straight: slide, scissor or sway.
- Calm: one lattice moving continuously, new rods every 8 beats, slide or
  scissor alternating with sway.
- Frenetic (locked tempo > 104 BPM for 4 beats): each phrase, 4 beats of
  lattice flips then 4 of a guest (Cube Division 8/27, Tetra Division
  4/8 pyramids, Rotating Planes). Back to calm after 8 beats < 96 BPM or
  unlocked; switches land on a bar line.
- Trial. Owner: "this is fun".

### Tetra Division Beat

**Intent.** Cube Division's per-beat pulse on the tetrahedron gap-fill
idea, where the corner shapes are the interest.

**Tried and removed**
- Equal stage lengths (the center got a third of the time instead).

**Success**
- Crisp one-light wireframes on a static gradient; stages center
  tetrahedron, 4 corner pyramids, 8 corner pyramids, flipping every
  24-beat cycle; elastic stages (4-12 beats).
- Loudness sets each pulse's reach, so only loud beats close the gap.
- Audition (2026-12-03).

### Cube Division Beat

**Intent.** After Apotheneum's 1 → 9 → many circles: the cube divides
into cells, each pulsing a shape per beat, the count evolving.

**Tried and removed**
- 2×2×4 "16" and 4×4×4 "64" counts.
- The single-color card with a white flash; filled-box, sphere and Beat
  Builder versions.
- The shared-beat-count stages (elastic since 2026-12-04).
- Cube Division Beat Full Value (off until judged on the BurnCube).

**Success**
- Crisp wireframe boxes: 1 → 8 → 27 cells, 8 beats each; each pulse grows
  in 0.2 beat to a loudness-set size and is gone by 0.75 beat; in beat 8
  the shapes split (or gather) so the new count lands on beat 1.
- Static Spatial Gradient colors (1 in 8 a single vibrant color), chosen
  again only when the count changes.
- Grade A.

### Cymatics

**Intent.** Standing-wave pools that swap color on the beat and keep
evolving, sized by loudness. Grew out of Singing Cube.

**Tried and removed**
- Singing Cube and the other Checker cards.
- Cymatics Ripple (Pop's bass ring added): "too much" (rule 18).

**Success**
- Two alternating colors swap on the beat with a quick crossfade; every
  8 beats (elastic) the wave steps mode (1×1×1, 2×2×1, 2×2×2, 3×3×2).
- Size follows song-range loudness (~5% to ~60% of the cube).
- Grade A, a big winner.

### Static Cartoons

**Intent.** Cube Light's tv-static "static cartoons": on a black cube,
each beat flashes a burst of glitches with stretching RGB arms.

**Tried and removed**
- Cube Light's dim colors (now full value).

**Success**
- A burst per beat, count by volume; the beat stretches the arms, the
  stretch sweeping 0 → 4 → 0 over 8 s; arms crisp at full brightness.
- Every 16 beats a new choice among our palettes or the classic white/RGB
  look, logged by name.
- Grade A.

### Audio Rain

**Intent.** My Rain look driven by Cube Light's rain ("Space elevator"
settings): a burst of drops on every beat, speed from the tempo.

**Tried and removed**
- Rain Sheet (the ambient Rain on the same triggers).
- Cube Light's palettes.

**Success**
- 1 drop/s plus 20 on each beat, sped up by tempo; a new random palette
  every 16 beats.
- Grade B ("only okay").

### Crystal

**Intent.** A crystal made and unmade over a mirrored 32-beat cycle, one
layer per beat, with a white pulse on every beat (idea from hex-wall's
snowflake).

**Tried and removed**
- The original volume-sized Crystal.
- Crystal Gap.
- The shared-beat-count phases (elastic since 2026-12-04).

**Success**
- Crystal grows to the faces, the 8 corner tetrahedra grow in to it, rest,
  melt back, and the crystal is unmade. Each layer keeps its color.
- The every-beat white pulse on the tetrahedra's inner surface makes the
  crystal pulse deep inside the cube: loved, keep it.
- Grade B. Complete, no further work planned.

### Vector Arms Audio

**Intent.** Vector Arms' wandering rays, moved by the music without
losing their crisp lines.

**Tried and removed**
- Sped-up whole wander (swept too far).
- Tip loops and loudness-driven thickness (jittered: "spazzy").
- A gentle 1-1.6x clock (lost the beat).
- Loudness thickening the rays.

**Success**
- The wander idles at 0.4x and lurches on each beat (+3x, gone in
  0.25 s), stepping a couple of lights along its path, then nearly pauses.
- Anti-aliased rays at a fixed 0.2-light core.
- Grade B-: "as good as Vector Arms gets".

### Rotating Planes

**Intent.** Cube Light's rotating planes with my settings: beautiful on
its own, with the beat surging the motion along its path.

**Tried and removed**
- None recorded.

**Success**
- 4 rainbow planes; loudness speeds the turn and slide and fattens the
  planes; each beat kicks the turn (×5.9) and slide (×6).
- Grade A, pretty with or without audio. Its look is a Lattice guest.

### Tile Planet

**Intent.** After Synesthesia's HEXOplanet: a tumbling planet whose tiles
rise as columns on the beat.

**Tried and removed**
- 3×3 versions (thrown tiles flattened into slabs) and the inset variant.
- Four Rainbow or Party group colors handing off every 8 beats (until
  2026-12-04).
- Palette Raise and the still-ball Flow and Cycle trials.

**Success**
- A radius-6 ball always tumbling about a tilted axis; 4×4 tiles per face
  in four groups taking turns, one per beat; loudness sets reach
  (1-3.5 lights).
- A texture (Uniform Cycle, Spatial Gradient, Linear Flow or Hiphotic)
  tumbles with the ball; a rising tile turns one held Rainbow color.
- Grade A, a clear winner.

### Freqwave

**Intent.** Frequency-colored shapes emerge from the center and travel
through the cube, giving sound a journey rather than a standing bar.

**Tried and removed**
- A see-through sphere of intersecting circles.
- Coarse two-voxel expansion; brightness by band strength.
- Effect-local box code (moved to GeometryEngine).
- Cube Light's audio ripple (2026-12-01).

**Success**
- A wireframe box or sphere shell, equally likely, emitted on the beat
  clock, traveling smoothly at full brightness; spheres fade toward the
  corners. A dim center shape stays lit in silence.
- Grade B: pretty, tie-in not obvious.

### Corner Burst

**Intent.** A wavefront grows from a corner with fill behind it, then
detaches at the end of a volume crest and keeps traveling as the sound
recedes. The release (a sustained drop, not a blip) is the point.

**Tried and removed**
- A dominant-frequency color (not intuitive).
- A 50-level volume target (the plane sat pegged).
- A peak-sized trial (2026-11-28); the section scale (went dark).

**Success**
- **Plane**, **Sphere** and **Box** fronts, equally, attached reach
  eleven, volume mapped to 75; corner faces the usual viewing side; 15%
  fill; a rainbow origin pixel in silence.
- Grade B: intuitive, not amazing.

### Breathe

**Intent.** The tempo gives a large structure a breathing cycle and level
gives it force, in four spatial patterns on one shared clock.

**Tried and removed**
- A three-band sound-color trial (unattractive colors).

**Success**
- **Sphere**, **Checkerboard**, **Diagonal**, **Helix**, equally.
- Grade C: smooth motion on the beat clock exposes every BPM error.

### Puddle Beat (Puddle Peak, Puddles: off)

**Intent.** Bursts of puddle shapes sized by the music's strength, so a
musical event visibly makes something happen.

**Tried and removed**
- Puddles (off 2026-11-28): spawns on a timer, not on the music.
- Puddle Peak (off 2026-12-02, grade C): bursts on detected attacks still
  missed a fair bit, even with an adaptive cutoff and no refractory pause.
- Puddle Beat + Peak (2026-12-03): the peaks were the same kick twice
  (rule 8).

**Success**
- Puddle Beat: Puddle Peak's burst on every beat, size from volume;
  horizontal, vertical or cube shapes. "What Puddle Peak was trying to
  capture".

### Music Box: Distance Field

**Intent.** Three metaballs that rock, travel and freeze through a
24-beat cycle, loudness making them bigger until they merge.

**Tried and removed**
- The Fluid version and the Spotlight and Grab variants.
- Palettes too busy for the shader (blocked list).

**Success**
- Rock 8 (elastic), travel 8, freeze 8 with 1/8 color steps per beat back
  to the original. Complete (2026-12-03).

### Music Box: Linear Flow

**Intent.** Linear-flow slabs on the same 24-beat cycle, legible with
nearly any palette.

**Tried and removed**
- A 1/8 color shift in the freeze (looked like another travel step).
- A freeze cut into 8 flat bands.
- The Fluid version and Flow Grab's white flash.

**Success**
- Rock 8 (elastic), lurching travel 8, freeze 8 flipping to the opposite
  colors each beat, starting on its first beat. Complete (2026-12-03).

### Music Box: Soap

**Intent.** Soap's carried dye on a musical clock: "a good balance of
capturing the beat and volume to move a pattern".

**Tried and removed**
- Soap Extreme (0.15-1.2x exponential, +8x shove).
- The Fluid looks (Soap works better), Tartan, Tartan Cycle, Hiphotic.

**Success**
- Clock 0.5-1x by loudness plus a 3x shove on the beat, full-value
  Rainbow. Complete (2026-12-03).

### Plasmoid Depth Mirror

**Intent.** WLED Plasmoid's oscillating waves on a filled display that
still shows a broad spectrum, with density following volume.

**Tried and removed**
- A regular 3D lattice; the single-strip variation.
- A narrow, red-heavy palette mapping (fixed, not explained away).
- Plasmoid Beat and Beat Share: the volume response already follows the
  beat and is less jerky.

**Success**
- The cube as two strips mirrored along depth; waves read as diagonal
  planes.
- Grade A: bigger and fuller = louder. Section scale: 0.48-0.73.

### Drift Rose Volume

**Intent.** The ambient Drift Rose's petal eruptions, with louder music
giving more reach and quieter pulling the rose in, within a beat.

**Tried and removed**
- Frequencies assigned to spokes (unreadable).
- The first, too-noisy attempt; 24, 40 and 60 spokes.

**Success**
- 80 spokes on the shared rose geometry; midrange augmentation keeps
  quiet-but-busy passages visible.
- Grade A ("very cool"). Section scale: 0.74-0.84.

### Waverly

**Intent.** Strong, immediate volume geometry on an already attractive
moving color: quiet leaves an opening, loud closes it.

**Tried and removed**
- Abrupt boundaries (eased with recession and fading).
- Lava, Ocean and Forest looks (too dull).

**Success**
- Either-or midrange augmentation, shared with other effects.
- **Gradient Cycle, Linear Flow, Noise Field, Distance Field, Distortion
  Waves** (Rainbow or Party) and **Hiphotic**, chosen equally.
- Outer top and bottom planes stay lit in silence.
- Grade A. Section scale: 0.64-0.75.

### Julia Volume (off)

**Intent.** The ambient fractal cavern opens and closes with volume on
the shared renderer.

**Tried and removed**
- Heavier smoothing (hid the music without fixing the binary boundary).
- The card itself, off 2026-12-03: not enough going on.

**Success**
- 100 ms attack / 220 ms release; shared midrange fallback. Grade B.

### Try set and diagnostics (off)

**Intent.** Voice cards to try the v8 voice data, and monitors that make
the detectors visible.

**Tried and removed**
- Syllable Sparks and Voice Fountain (off after the try set, 2026-12-04).

**Success**
- Attack Monitor (attacks) and Audio Data Monitor (beat, phrase,
  intensity, presence, voice), kept off for diagnosis.

## Ideas we stopped pursuing

### PS GEQ Nova

**Intent.** Particles sprayed from the center to show frequency.

**Tried and removed**
- Deleted: the frequency-to-change link was impossible to locate, and it
  had no role beside Cyclone's readable structure.

### Rocktaves

**Intent.** WLED's frequency-driven movement and color in 3D.

**Tried and removed**
- Spatial, 2×2-block and faithful flat 2D versions, all removed: a moving
  point whose color and speed follow frequency did not connect to the
  music. Stable places and distinct colors work better; not worth a melody
  follower to rescue.

### Audio Sine Wave

**Intent.** The 3D sine surface as organized motion, its points in
frequency lanes whose brightness follows each bin, dark in silence.

**Tried and removed**
- Deleted: scattered frequency-controlled visibility didn't read. The
  ambient Sine Wave and its rocking variation stay.

### Audio Merkaba

**Intent.** The Merkaba's distinct pyramids as frequency locations.

**Tried and removed**
- No tumble, eight bands, band brightness, then expansion widened from
  70-100% to 25-100%. Deleted: recognizable geometry did not make an
  interesting response. The normal Merkaba stays.

### Audio PS Attractor and PS Spray

**Intent.** Musical force for existing particle effects.

**Tried and removed**
- Both audio versions removed: their continuous chaos hid any one sound.
  The ambient PS Attractor stays;
  PS Spray was deleted later.
