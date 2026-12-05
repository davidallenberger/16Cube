# Audio routines

[Documentation index](README.md) · [Animation catalog](ANIMATIONS.md) · [Audio data contract](architecture/DATA_AND_AUDIO.md)

One section per audio routine, in descending deck order: what it is for, how
it got here, where it landed, and a dated **Now** line with its current state.
The intentions are the creator's, in the first person, paraphrased from the
design conversations and cube feedback (not verbatim). Source and the
catalog stay authoritative for controls. The full audition journals are in
[history](history/README.md).

## What routines can use (2026-11-29)

1. **Volume and spectrum** (`volumeSm`, `fftResult`, ...), already scaled by
   the **section scale**: unchanged in drops, down to 0.45 in the quietest
   sections, so breakdowns look smaller than drops. `unscaled()` gives the
   values as sent (used by Corner Burst, Puddle Peak and Funky Plank, which
   failed the no-harm check).
2. **Beat clock**: `beatAngle(N)`, `beatPulse(N)` and `bpm`. New beat clock
   2026-12-03: right on the beat about 80% of the time on 16 songs. From
   2026-12-04 (protocol v7) the count is aligned to the 8-beat phrase
   (`beatInPhrase()`), so cycles of 4, 8, 16 ... beats start on beat 1 of a
   bar about 82% of the time in replay; re-aligning moves the count forward
   only. Live-pass corrections, 2026-12-04 evening: a card change no longer
   resets the cube's beat clock (it used to dip to 12 BPM for about 1.5 s);
   strong/weak beats now correct a drop's wrong beat 1 after 16 beats; the
   replay suite starts each song after 8 s of silence, as live (bar right on
   the 11 reliable songs 64%, beat F 0.77). Beat 1 vs beat 3 is still set
   only by drops.
3. **Hits**: bass, mid and treble attacks from one shared detector
   (adaptive cutoff, no pause). Catches about two thirds of strong onsets.
4. **Shelved but sent** (protocol v6): `intensity` itself, `presence[3]`
   (sustained pitched sound per range) and `beatInPair()` (strong vs weak
   beat; treble backbeat cues added 2026-12-04, right on 83% of beats in
   replay). Available, used by no routine.
5. **Try set, 2026-12-04 (protocol v8)**: `voiceLevel()` (someone singing,
   0..1; AUC 0.82 against vocal stems), `syllableCount` and `sectionCount`
   (wrapping counters: compare with the last value seen), and `PhraseSteps.h`
   (elastic steps that lock a card's own 8-beat cycle to the phrase). Used by
   the try-set cards; see [TRY_SET_2026-12-04.md](TRY_SET_2026-12-04.md).

Lessons that apply to every new routine: see
[Design principles](#design-principles-2026-12-02) below.

## Design principles (2026-12-02, updated 2026-12-05)

Consolidated from the owner's judgments on the cube. They replace the
earlier one-line lessons; "brighter = louder" is withdrawn (loudness as
brightness did not read on the cube).

**What actually wins (owner's grades, 2026-12-02)** — these come first:
- A. Music as energy in a physical system: the beat injects energy
  (launch, kick, spray, burst) and gravity, damping or decay take it away.
  Bouncing Balls Wave and Audio, PS GEQ, Music Sheet (replaced in the deck
  2026-12-04 by Music Sheet Lurch Smooth Calm), Static Cartoons.
  Candidate: Fire, with volume as flame energy.
- B. Volume sizes an organic form: Plasmoid, Drift Rose, Waverly.
- C. The beat brings fresh structure that evolves in 8-beat steps:
  Cymatics, Cube Division Beat, Tile Planet.
- D. Beauty first. Audio amplifies an already attractive motion and cannot
  rescue a dull one (Rotating Planes: an A with or without audio; Funky
  Plank: a C for being banal).
- Retrofitting ambient animations with mechanical beat steps (one Rubik's
  move or Tetris row per beat, cells recoloring) did not appeal. Prefer
  audio-native designs; give a retrofit A's physics (a kick that springs
  back) rather than a mechanical step.
- Smooth motion on the beat clock alone is fragile: it exposes every BPM
  error (Breathe, C).

**Cause and effect**
1. A sound you hear makes a change you recognize without decoding it.
2. Loudness drives geometry (size, reach, swing, speed, count), never brightness.
3. Size uses the song's own range (its recent quiet-to-loud span), so quiet
   passages are small and loud ones big at any overall level. A size or
   fill element sits at its maximum under ~10% of the time (full-volume
   textures excepted).

**Choosing the driver**
4. Smooth things (fields, lit share, wave height) follow volume. Things
   with natural steps (colors, counts, positions, new content) follow the beat.
5. Together: the beat says when, volume says how much.
6. A beat step still eases: surge and settle, or a ~0.1-beat crossfade.
   Never a hard flip, with one exception: when the cut IS the event (see 7).
7. The beat never changes the whole cube at once: part of it, or softly.
   Exception (owner, 2026-12-04, after an Apotheneum video): a hard cut to
   a whole new picture, with a moment of black between, reads as the beat
   itself (Lattice). It suits fast music only: below ~100 BPM it felt
   frenetic, so gate it on a locked tempo (rule 20).
8. Detected hits alone look random when some are missed. Use the
   predicted beat or volume as the base; hits are accents.
   But don't stack hits on top of beats for the same element: in dance
   music the hits *are* mostly the kick. Puddle Beat + Peak (removed
   2026-12-03) added peak bursts between beats; replay on five songs found
   87% of them landed 100-125 ms after the beat burst (the same kick drawn
   twice), only ~0.1 per beat were true off-beat accents, and a peak
   arriving just before the clock took 20-30% of beats, shrinking those
   kicks. Beat alone already captured it. Hits earn their place only on a
   different element or sound (e.g. treble sparkle), not as extra kicks.
   For singing, use the command board's voice level and syllables
   (`VoiceTracker`), not the mid bands' swing: against Demucs vocal stems
   the mid-band cue was chance (AUC 0.52; Fire's tint 18% with or without
   singing), the voice level 0.82 (25% vs 9%). Fire Audio switched
   2026-12-04.

**Beat cards**
9. The recipe: sharp onset, short life (well under a beat), dark around it,
   spread through the whole volume, new content each time.
10. No dead beats: every beat shows something, rests included.
11. Multi-step cycles total a multiple of 8 beats, changing on 8-beat lines,
    and run on elastic steps (`PhraseSteps.h`; owner, 2026-12-04): the card
    starts its first stage at once, never skips, and reaches the phrase
    line by making one step a little longer or shorter. Stretch where it
    does not show (rests, the rock, repeat pulses); keep counted steps
    exact (growth layers, a freeze's 8 color steps). A drop restarts the
    cycle. Reading stages off the shared beat count instead makes them
    jump ahead whenever the phrase moves.
12. Let the picture evolve: step the mode, count or colors every 8-16 beats.
    A new stage shows itself on its first beat: Linear Flow's freeze only
    stopped moving on its first beat and flipped from the second, which
    read as a skipped flip (owner, 2026-12-04).

**Space and look**
13. Leave empty space so you can see into the cube; clear shapes beat dense fills.
14. Never look dead: keep a dim sign of life in silence.
15. Lines crisp at full brightness; restraint about extra simultaneous motion.
    Surfaces are different: a crisp height-field sheet "looks dumb" next to
    our anti-aliasing (owner, 2026-12-04). Anti-alias surfaces by reusing
    Sine Wave's technique (GeometryEngine::drawWuVoxel, or drawStrandVoxel
    for a height field), as Music Sheet Lurch Smooth Calm does.
    Particles are exempt: a soft, attractive spew is fine (PS GEQ, owner A).
    Fun and beauty count on their own: a card can earn an A with no obvious
    audio tie (Rotating Planes, Freqwave's B).

**Motion (to pursue)**
16. Beat motion should be visibly discrete: a small move on the beat with
    near-stillness between (Rotating Planes' kick, Tile Planet's columns).
    Very slow tempo-driven movement reads better than continuous drift.
    Candidates: tumbling, sine waves and the arms (Vector, Plasma, Prime,
    Pinwheel, Caprice, Coprime Weave).
17. Crisp lines: audio changes speed *along* the path, never position *off*
    it, and thickness changes slowly or not at all. A surge along an existing
    path reads as music (Rotating Planes); jiggling a straight line or
    popping its crisp edges reads as "spazzy" (owner, 2026-12-03, on Vector
    Arms Audio's tip loops). Flowing forms (fire, fluids) absorb jitter;
    straight lines show every light of it.
18. Don't overwork a finished piece (the owner's mother, a fine artist,
    called it "overworking" a painting). Adding to something already
    outstanding makes it worse, not richer: Pinwheel Arms with speed and
    kicks added no more than the original, so it stays ambient only;
    Cymatics plus Pop's bass ring (Cymatics Ripple) was "too much" (owner,
    2026-12-03). Put a new idea on a new card, not on a winner.
    A new card is no escape from crowding: Music Sheet Voice put syllables
    on the one free channel (color) of a busy sheet and it was "too much
    going on to notice" (owner, 2026-12-04, removed). A new input needs a
    card with room for it.
18b. Rods stay straight: moving a whole rod sideways (slide, scissor,
    sway) reads well; bending it (a Snake motion) did not (owner, 2026-12-04).

**Space in a volume**
13b. A plane in a 16^3 cube is a wall: 256 lights that hide everything
    behind it. Crossing planes (Tartan, lit 23-89%) became solid mush. A
    pattern made of lines on a surface (an LED wall's cross hatch) becomes
    rods in a volume: a sparse lattice of one-light rods, see-through from
    every side (Lattice, 2026-12-04).

**Tempo**
20. The BPM is trustworthy only while the beat tracker is locked
    (`AudioFrame::tempoLocked`, 2026-12-05). Unlocked it is a guess, often
    double the felt tempo on beatless music: the four Enya tracks were
    locked 1-6% of the time and read 133-166 BPM for 66-85. The rhythm
    suite's EDM is locked 61-98%. Anything that changes character with
    tempo checks the lock first. Lock does not catch a firm octave error
    (Lose Yourself and Get Ur Freak On lock at double tempo).

**Auditioning**
21. Change one thing at a time. Lattice's first version rolled spacing,
    axes and motion on every picture, every second, and the owner could not
    tell which motion failed. An audition holds everything but one variable
    for 8 beats, steps it in a fixed order, and logs each step on serial
    (owner, 2026-12-04).

**Color**
19. New cards (audio and ambient) use full-value colors: lift each palette
    color so its brightest channel is 255 (`PaletteUtils::fullValue` in
    TextureEngine.h, the one shared helper since 2026-12-05; `paletteColor`
    in AudioTrials.cpp adds a rainbow fallback for near-black entries). FastLED's Rainbow palette deliberately dims orange,
    yellow, teal and purple to about 67% so a scrolling strip looks even;
    on the cube that is just lost brightness. Full value was "very obvious"
    on Air Dancer and subtle but kept on Pinwheel Arms and Prime Symmetry
    (owner, 2026-12-03). Fades, AA edges and dim-for-life lights still scale
    from the full-value color.

## The creator's aim

Across these experiments, I wanted a visible cause and effect: something I
could hear should produce a change I could recognize without decoding the
animation. A cube adds depth, but it also makes the interior hard to see,
lets unrelated activity overlap, and exposes large jumps at only sixteen
voxels per axis. Organization, readable color, useful activity near the faces,
and restraint about extra motion repeatedly mattered more than theoretical
complexity. Volume, a real attack, and a predicted beat serve different artistic
purposes; they should not be substituted just because all can make light move.

## Audio Shapes

I wanted familiar tumbling objects to retain their appeal while music changed
something obvious about them. The first cylinder experiment separated the body
and end caps, with bass and midrange activity potentially choosing their colors
and BPM controlling a comfortable range of tumble speed. We then explored the
shared Puddle Peak idea of an interesting event. Too many changes were tiring,
but arbitrary cooldowns or every-fourth-event rules also made the visual stop
looking connected to what I heard. I supplied counted passages to improve the
detector itself; delaying its output was not what I meant. We paused that first
attempt and later returned with the simpler rule that a dedicated bass kick
changes the visible component colors together. The cylinder uses different
ROYGBIV body/cap colors; the spinning octahedron uses contrasting halves. They
now share one card, chosen equally. Mirrored cone and hemisphere auditions were
tried and removed from the audio deck.

I also wanted the movement itself to distinguish quiet music from energetic
music, so the shared speed range grew from a narrow modulation to very slow
idle movement and up to three times the base rate. Eight corner cubes add a
separate, legible volume response, growing outward from their inner corners;
the cylinder uses smaller cubes than the octahedron. Those cubes soften size
changes and change their shared ROYGBIV color on a slow timer with a fade.
The added color-change throttle was removed from kick-driven body changes.
**Where we landed:** this is a retained, more focused version of a difficult
idea, rather than a declared detector victory. The distinction between hearing
an event and merely changing colors on schedule is still central to evaluating
it; the slow corner-color cycle is decoration, while the kick response carries
the musical event.

**Now (2026-11-29):** The bar-color trial (one change per four beats on the beat clock) was dropped: the beat clock lands on the beat only about half the time. The body still changes color on a kick, at most once per four beats. Section scale: corner cubes slightly smaller in quiet sections (0.88-0.95 of before).

## Frequency Cubes 8 Bands Corner

I wanted an equalizer made of objects whose sizes I could read, with frequency
anchored to a stable location and recognizable color. We started by considering
eight large shapes or a larger arrangement representing sixteen bands, and
tried spheres as well as cubes. Low bands belonged lower in the cube and higher
bands above, in an understandable clockwise arrangement. Brightness was to
stay strong while size did the explaining. I dropped the sphere versions and
then the sixteen-band and ordinary centered-growth cube versions. The most
promising version grew each of eight cubes from the corner nearest the center
of its allotted region outward toward the external faces. That uses the
available space while keeping the small shape and its growth direction clear.
Sixteen input bins are merged into eight band responses for this card.

The problem became how much size changes in a very small number of voxel steps.
Some cubes looked pegged, others jittered, and nearly full shapes could appear
rounder or more flickery than the intended cubes. We distinguished smoothing
the size response from blurring the geometry, kept a minimum one-point presence
per band, and added controlled release smoothing while retaining a responsive
rise. I also raised the broader issue that every effect should not need painful
retuning for a different source; better diagnostic logs and source calibration
are part of making this family sustainable. **Where we landed:** one retained
corner-growth card with smoothing, still subject to judgment on jitter and
saturation. I did not declare the latest tuning a finished success; its value
is the clearer spatial reading of the bands, not simply having another GEQ.

**Now (2026-11-29):** Section scale has its strongest effect here: in the quietest sections the cubes are 0.32-0.48 of their former size; drops unchanged.

## PS GEQ

I wanted the behavior I saw in WLED's particle equalizer: colored streams that
could stay restrained, then spew sideways, launch high, fall under gravity, and
look almost liquid. The early cube versions looked like weak conventional
bars, with dim particles and too little height. That was not the adaptation I
had asked for. We investigated source levels and frequency compensation, then
spent substantial time arranging the nozzles so the whole floor participated
and bass/mids were not confined to the outside. Brightness, sideways spread,
gravity, overlapping colors turning white, lifetime, and launch timing all
needed separate attention. I wanted to preserve the satisfying fountain motion
while giving each frequency enough space to be seen. The comparison to WLED
also exposed a real viewing difference: my sparse, ten-inch, sixteen-high cube
viewed nearby makes motion steps much more conspicuous than a small 25×25 GIF.

The surviving card randomly chooses three layouts equally. **PS GEQ 4** repeats
2×2 same-band clusters across four larger floor blocks, each containing all
sixteen bands. **PS GEQ 16** groups each of sixteen bands into its own 4×4 tile.
**PS GEQ 32** merges adjacent bins into eight bands and gives each a 4×8 patch.
We dropped the older comparison cards, kept simultaneous launch batches with
variation in speed and lifetime, settled on speed 165, retained a full-brightness
floor point/row, and tried a brief afterimage to reduce harsh on/off changes.
Experiments with preventing a new particle from overwriting an existing color
addressed one source of visual instability, but did not explain all the flicker.
**Where we landed:** this is the clearest unfinished family in the audio deck.
There are enjoyable particle behaviors, especially once spread and gravity
became visible, but I explicitly kept it as an experiment rather than claiming
we had matched the flowing WLED appearance.

**Now (2026-11-29):** Section scale: quiet sections 0.46-0.63 of before. Its height grows with the square of the level (launch speed follows the level), so it exaggerates more than GEQ; idea: launch speed from the square root of the level (one trial card).

## Freqwave

I wanted frequency-colored shapes to emerge from the center and expand through
the cube, giving sound a journey instead of making it only a standing bar.
We auditioned wireframe boxes and sphere shells, plus a more see-through sphere
suggestion made of intersecting circles. The circle version did not earn its
place and was deleted. I wanted the rate of new emissions connected to BPM,
but each shell already in flight should continue independently and smoothly.
We also had to make the sphere's maximum radius sensible for a cube: an
oversized sphere can leave a confusing pattern of intersections with the faces.
Brightness that varied with frequency strength was less useful for these sparse
fronts than it was for a densely filled effect such as Plasmoid.

We compared coarse two-voxel expansion with smooth movement and compared
variable light with a maximum-brightness version. The eventual choice was one
card, equally likely to produce a wireframe box or sphere shell, with smooth
travel and maximum brightness before spatial blending. On 16³ the sphere
fades away around radius eight. An outer wireframe drawing problem prompted a
broader audit: these shapes had to be drawn through the shared GeometryEngine,
not by effect-local voxel-box code or duplicated outlines. **Where we landed:**
the sparse-shell concept survived and the unnecessary auditions were removed.
There was agreement on its motion, brightness, and shared geometry, but less
explicit final praise than for Drift Rose or Waverly; it remains worth judging
as a simple, legible traveling response rather than a complicated frequency map.

**Now (2026-11-29):** Plays next to Corner Burst. A dim minimal shape stays lit at the center in the last wave's color, so it never looks dead. Not volume-sized, so the section scale barely changes it.

## Frequency Planes and Discs

I wanted to recover an earlier, understandable equalizer: horizontal planes
mirrored around the middle, with eight bands in rainbow order and the area of
each plane reflecting the strength of its frequency. The purpose was to make
frequency visible as occupied space. We added filled discs as another way to
show the same information, without asking the viewer to interpret unrelated
motion. This is the tower-of-horizontal-surfaces idea, where a particular
altitude and color consistently stand for a particular band and the mirrored
presentation gives it presence through the cube.

An early smoothing pass made the new frequency routines appear almost frozen,
so I challenged whether the fade was preserving actual response. During a wider
audio-mode hang investigation, we temporarily reduced the active work and
restored these routines separately. When planes and discs were working again,
I said they looked fine and asked to merge them into a coin-flip card. We kept
full-color geometry with softened size changes, rather than relying on reduced
brightness to convey a weaker band. **Where we landed:** accepted as a useful,
readable pair of variations. The explicit request to combine them after the
restoration is stronger evidence of acceptance than mere continued deck
membership, even though this did not receive the exuberant feedback of some
of the volume-driven routines.

**Now (2026-11-29):** Section scale: quiet sections 0.59-0.70 of before; drops unchanged.

## GEQ

I wanted a dependable, spatially organized frequency reference: visible bars
around the cube's faces, stable low-to-high placement, and a center sphere for
bass. That provides an obvious baseline against which more elaborate particle
versions can be judged. Silence should still leave something alive, so we kept
a full-brightness minimum row and a small center sphere rather than repeatedly
changing the command-board noise gate. I later asked that the sphere use a
static rainbow spread; a moving texture added motion without making the bass
information clearer. The surround presentation also makes practical use of the
faces, where the LEDs are easier to see than dense activity buried inside.

The other retained layout arranges conventional bars inward across the floor,
using the organization explored in the PS GEQ work. When its heights did not
look comparable to Surround GEQ, we investigated the lowest bands dominating
or pegging the arrangement instead of assuming the visual difference was just
artistic. I eventually asked for a single non-particle card with a two-thirds
chance of **Surround GEQ** and a one-third chance of **Inward GEQ**. The extra
bar-like PS audition was redundant and was removed separately. **Where we
landed:** a retained, useful reference family with the surround version
preferred. Its virtue is that I can locate the sound response; the inward look
adds variety, but is still recognizably an equalizer and needs sensible gain
and bass handling to avoid looking permanently full.

**Now (2026-11-29):** Owner: only okay. Section scale: quiet sections 0.43-0.59 of before; bars linear in level.

## Funky Plank

I wanted something more distinct than another smoothly moving, spectrum-colored
surface. Looking closely at WLED's example, I was drawn to columns containing
discrete stretches of color moving through history. Our first version was
almost invisible because of thresholding, and the visible colors were mostly
red, orange, yellow, and a little green. I asked what actually defined the
columns and their colors before deciding on the treatment. The goal became
eight merged frequency bands, each two columns wide across sixteen reference
columns and wrapped around the side faces, with a stable organization I could
follow as the display scrolled.

The crucial color decision was to use ranges that select one canonical ROYGBIV
color, with a hard transition between buckets. I explicitly did not want a
continuous sequence of shades within those ranges. That makes the retained
history look like blocks of information and gives this effect an identity
separate from smooth GEQs or moving-palette art. We added debugging to make
threshold behavior visible, made the response usable, and kept the wrapped
presentation. **Where we landed:** I explicitly called Funky Plank good and
asked to place it behind the GEQ routines. This is an accepted result whose
success depends on preserving its discrete buckets and readable history;
smoothing it into a conventional flowing gradient would undermine the point.

**Now (2026-11-29):** Left out of the section scale (its level buckets went dark in quiet sections). Dark rows keep a dim rim outline (top and bottom rings, corner columns).

## Bouncing Balls Audio

I wanted the balls' motion to make a musical event obvious despite the chaos
of independently bouncing objects. My first framing was eight floor sections,
visited clockwise, where a group receives a volume-scaled upward hit and a
brief visual emphasis. The balls should keep the richness of the existing
animation rather than become a handful of isolated equalizer markers. The
initial result tracked the beat very well: I observed roughly one section
activating per beat. What was missing was residual energy after a hit and some
variation within the energized group, so the whole patch would not rise and
fall in perfect lockstep. We retained more bounce energy, eventually trying
65%, and introduced controlled variation in the response.

We also auditioned a traveling wave through the active group and random
palettes/moving textures, but I preferred the rainbow treatment and removed
those additions. The next idea used a sixteen-square checkerboard with paired
activations: recognizable order plus a little surprise. Several patterns were
exposed as separate cards, the weaker ones were deleted, and the two survivors
were combined equally: **Clockwise** and **OrbitInward**, the latter pairing
opposed locations and moving inward. **Where we landed:** one of the stronger
successes. I explicitly described the beat tracking as very good and wanted
to enrich the pattern rather than rescue the audio connection. Preserve the
jump mechanism, retained energy, stable rainbow organization, and the two
curated patterns; decorative complexity had already proved less helpful.

**2026-11-29 update:** the owner removed the single-set Clockwise selection.
The live card now always runs paired OrbitInward; the jump mechanism, retained
energy and rainbow treatment are preserved.

**Now (2026-11-29):** Plays next to GEQ and PS GEQ. Not volume-sized; unchanged by the section scale.

## Plasmoid Depth Mirror

I wanted the interesting regularity of WLED Plasmoid on a matrix: oscillating
waves and a filled display that still shows a broad, pleasing spectrum. An
early idea about a regular 3D lattice did not give me what I liked in the
reference. I then proposed treating the cube as a strip, or two mirrored strips
along depth or width, to recover the original effect's organization. The
resulting waves could look like diagonal planes moving through the cube, and
I was comfortable with that. The main concern became color: it looked like an
odd narrow palette rather than the full spectrum I saw on the reference
matrix, especially when volume caused most of the display to be filled.

The top hat sitting above my desktop cube made the discrepancy unmistakable:
it continued to show many colors while the cube could become overwhelmingly
red or otherwise lose the spectrum. I wanted the adaptation's palette indexing
and wave mapping fixed, not another explanation that the hardware was different.
After the correction I said we had done well enough to check it in. I later
deleted the single-strip variation and kept **Depth Mirror** as the surviving
card. **Where we landed:** an accepted volume/fill effect with useful internal
organization. Its success is the combination of coherent wave motion, density
that follows volume, and broad color across a filled region; it should not
collapse into a single hue just because the music becomes loud.

**Now (2026-11-29):** Owner: among the best (bigger and fuller = louder). Section scale: quiet sections 0.48-0.73 of before.

## Drift Rose Volume

I liked the irregular petal eruptions in my ambient Drift Rose and wanted the
music to influence that motion without erasing its character. I was skeptical
that assigning frequencies to many small spokes would be readable: the eye
would struggle to locate a frequency response inside so much independent
movement. The first audio attempt was too noisy to judge. We clarified that
louder should mean more visible activity and reach, and quieter should pull
the rose inward, while its characteristic motion continued. I also pushed on
response time: if a complete eruption/contraction takes too long, it cannot
make the changes I hear within a beat or a fraction of a second convincing.

We reduced the initial density to establish the connection, then auditioned
24, 40, 60, and finally 80 spokes. More spokes were about coverage and visual
richness, not inherently greater travel. Midrange augmentation mattered because
a quiet rose near the center was physically hard to see, especially when
interesting instruments were present without a strong bass/volume response.
The accepted version retained the shared ambient rose geometry and added audio
control rather than becoming an unrelated renderer. **Where we landed:** a
clear success. I said the 40-spoke and earlier iterations worked, called the
routine very cool, and increased the population to test how much richness it
could support. The surviving 80-spoke card is a strong example of audio changing
one understandable spatial property of an already compelling animation.

**Now (2026-11-29):** Owner: among the best. Plays before Waverly. Section scale: quiet sections 0.74-0.84 of before.

## Corner Burst

I wanted a wavefront to grow from a corner with continuous fill behind it,
then detach around the end of a volume crest and keep traveling as the sound
receded. The release point was the essential part: an instantaneous small drop
would be noisy, while a meaningful sustained drop could feel like the sound
had let go of the wave. We tried three distance constructions, **Plane**,
**Sphere**, and **Box**. I also discovered that the chosen corner mattered
physically; a mathematically valid origin could be poorly visible from my
usual viewing side. We moved it to the corner that fit the desktop orientation,
increased the distinction between front and fill, and set the fill to 15%.

I wanted all three shapes to share the same maximum attached reach, even though
their released fronts could continue through and out of the cube. We tried an
attached cap of eleven and adjusted the volume mapping from the earlier
50-level target to 75 so the plane was less likely to sit pegged at its maximum.
We consolidated the shapes into an equal random-choice card, abandoned the
idea that a dominant-frequency color would convey something intuitive, and
kept a rainbow-cycling origin pixel alive during silence. **Where we landed:**
convincing enough to keep and check in, with a distinct identity from an attack
burst. The post-crest detector is a useful candidate for later extraction, but
it should preserve sustained-drop confirmation and rearming rather than being
replaced by Puddle Peak's beginning-of-hit detector. A textured centered-box
variant remained an idea, not an accepted fourth look inside this card.

**Now (2026-11-29):** The original was kept; the peak-sized trial was dropped (2026-11-28). Left out of the section scale: its fronts launch above a level, so scaled quiet sections went dark.

## Breathe

The apparent purpose of this family is a more regular, organized audio response:
let the music's estimated tempo give a large structure a recognizable breathing
cycle, with level contributing its visual force. The single card chooses among
**Sphere**, **Checkerboard**, **Diagonal**, and **Helix**. These are different
spatial organizations of the same timing idea, not separate attack detectors.
This suits the part of the design language where I want a coherent whole-cube
motion rather than a burst of independent particles. It also reflects an
important distinction we made elsewhere: predicted rhythm can make smooth
motion, while an actual attack should mark an actual heard event.

The four patterns are retained together with equal selection. Their shared
clock avoids each effect inventing a separate BPM interpretation, and the
card changes the arrangement without needing four permanent deck entries.
**Where we landed:** retained, but the recorded discussion contains much less
specific first-hand aesthetic evaluation of Breathe than of Waverly, Drift
Rose, or Bouncing Balls. Its intention here is partly reconstructed from the
family's behavior and the broader discussion; there is not enough explicit
feedback to call all four looks equally successful. It should be judged on
whether the breathing feels connected and comfortable, with an understandable
spatial pattern, rather than on the mere existence of a tempo-driven pulse.

**Now (2026-11-29):** The three-band sound-color trial was dropped (unattractive colors). Not volume-sized; unchanged by the section scale.

## Puddle Peak

I wanted interesting audible events to create visible bursts, with the size
or extent of a burst reflecting the music's strength. This became the reference
for what we meant by an interesting-event response: a genuine rise in activity
should make something happen, not just let a periodically scheduled animation
continue. The puddle renderer has horizontal, vertical, and cube shape
variations, with one chosen randomly on each visit to the single card.
Puddle Peak uses qualifying attacks to start its bursts,
while smoothed volume influences the size. That separation mattered when we
considered whether it needed more gain or midrange correction: admitting a
weaker event and enlarging a burst that already fired are different changes.

I asked to increase both sensitivity and size by 25% during the auditions and
later wanted more gain again. The bigger unresolved question came during the
cylinder work, when I supplied logs and counted roughly thirty to thirty-four
interesting events in a passage. I wanted the common detector adjusted toward
what I heard, not an artificial delay added so its event count looked closer.
**Where we landed:** Puddle Peak remains a useful and important retained effect,
and its detector is a reference for other event-driven ideas, but those requests
were not a declaration that detection was solved. Its success depends on firing
on musically meaningful rises with enough visible footprint; further detector
work should improve that correspondence rather than merely rationing how often
an animation is allowed to change.

**Now (2026-11-29):** Hit cutoff now adaptive (2026-11-28) and no refractory pause (2026-11-29). Still misses a fair bit on the cube; adjourned 2026-11-29 with no further tuning. Left out of the section scale.

## Puddles

The basic idea is to make volume tangible through small transient shapes:
stronger sound gives a larger visible footprint, while changing positions and
orientations keep the display lively. The shared renderer supports horizontal
lines, vertical lines, and cubes, with one chosen randomly on each visit to
the single card. Ordinary Puddles continuously generates its
shapes; Puddle Peak restricts their appearance to detected events. From the
perspective of the later discussions, ordinary Puddles supplies a useful
contrast: I can see level translated into space without requiring every
individual appearance to stand for a special onset or a bass kick.

This routine stayed in the deck while the event-driven sibling received more
attention. We worked on the common distinctions among source gain, effect
sensitivity, shape size, density, and attack admission, so those controls could
be tuned deliberately. **Where we landed:** retained as a straightforward
volume-driven option, with no explicit final victory statement or prolonged
rejection in the available discussion. Its intended role is clear, but the
record gives less basis for a detailed personal rating than it does for the
routines we repeatedly auditioned. A future comparison should ask whether its
changes are readable as changing volume and whether its footprint is large
enough to see, rather than assume that random placement itself adds musical
meaning.

**Now (2026-11-29):** Disabled 2026-11-28: it spawns on a timer, not on the music.

## Waverly

I wanted a volume-driven surface response with strong, immediate geometry:
quieter music leaves an opening and louder music visibly closes or fills it.
The shape should already be attractive through its moving color, and the audio
should control a clear spatial change. We worked on recession and fading to
make the boundary less abrupt. Later I noticed an instrumental passage that
was interesting to hear but barely moved the visual before the main bass
arrived. Comparing that with a passage where volume already did the work led
to the either-or midrange augmentation: lift the response when non-bass content
is active and volume/bass is insufficient, rather than pile on extra force
when the existing drive is strong. I liked the boost enough to request a little
more and to have the implementation shared with other effects.

The one card contains **Gradient Cycle, Linear Flow, Noise Field, Distance
Field, and Distortion Waves**, each in Rainbow or Party, plus **Hiphotic** with
its native colors. Those are six equally selected mechanisms, with a palette
choice inside the five palette-driven ones. Lava, Ocean, and Forest were
removed from this routine's look pool as too dull. Silence keeps the outer top
and bottom planes visible, avoiding line-noise flicker without making the cube
look dead. **Where we landed:** one of the explicit successes. I said Waverly
had worked out well and distinguished it from Julia, which still needed tuning.
The remaining broad midrange/source-calibration work does not erase that
acceptance; it should preserve the quick, readable opening/closing response
and the curated looks that made it successful.

**Now (2026-11-29):** Owner: among the best. Section scale: quiet sections 0.64-0.75 of before.

## Julia Volume

I wanted the fractal cavern we had already refined as an ambient animation to
respond to music through its opening and closure. Volume should move along a
useful, bounded parameter path: quieter sound exposes the cavern and louder
sound closes it, while color changes remain independently attractive. I did
not want a new private Julia implementation or arbitrary scaling that happened
to fill more LEDs. The existing shared renderer, tested opening, and reserved
dark space were important ingredients. Like Waverly, Julia also needed help
when interesting midrange activity produced too little apparent motion, so
it received the shared fallback treatment rather than relying solely on bass.

The hard part was the boundary. A small change in a fractal parameter can
change many voxels abruptly, making the response look jittery even when the
input change is reasonable. We tried smoothing the closure coordinate,
auditioned a stronger setting, and returned to the more responsive 100 ms
attack / 220 ms release choice. More smoothing was not automatically better;
it could hide the music without fixing the binary boundary. The audio card
keeps the same evolving-color/fractal language as the ambient renderer, with
volume directing the geometric closure. **Where we landed:** workable and kept,
but explicitly a candidate for more tuning. My later assessment was that
Waverly was doing well and Julia might benefit from additional work. It should
be evaluated for a perceptible, timely cavern response rather than treated as
finished simply because the shared geometry is correct.

**Now (2026-11-29):** Owner: works, less obvious than Plasmoid, Drift Rose and Waverly. Section scale: quiet sections 0.88-0.94 of before.

## Diagnostic card

### Attack Monitor

This is the disabled inspection card for the underlying audio-event machinery,
not another intended piece of finished art. Its value is making bass, mid,
and high attacks observable so I can compare detection with what I hear and
with the behavior of Puddle Peak or Audio Shapes. It should support tuning
without adding yet another interpretation of an interesting event. There is
no recorded aesthetic acceptance to assign; its success criterion is whether
it makes detector behavior easier to understand and diagnose.

**Now (2026-11-29):** Attack Monitor and the Audio Data Monitor (v6 data: beat, strong/weak beat, intensity, presence) are both disabled.

## Audio ideas we stopped pursuing

### PS GEQ Nova

I questioned whether random particles emitted from a center could communicate
frequency meaningfully at all. We already had much more organized rotating
and winding visuals, especially Cyclone, where I could follow structure and
understand the motion. A busy central spray needed a compelling additional
idea to justify itself. **Outcome:** deleted. The failure was not that colorful
particles could never look attractive; the frequency-to-visible-change link
was too difficult to locate, and it did not establish a useful role beside
what the cube already did well.

### Rocktaves

I wanted to understand whether WLED's frequency-dependent movement and colors
could become something worthwhile in 3D. We considered a more spatial approach
and my larger 2×2-block arrangement, then even auditioned a faithful flat 2D
version to establish what the reference actually offered. Technical failures
where the display showed nothing required investigation, but once the concept
was visible I still found it unconvincing. **Outcome:** all Rocktaves versions
were removed. A moving point or sweep whose color and speed follow frequency
was too difficult to connect to the music; stable locations and distinct
colors had proved much more intuitive. I did not want us inventing an elaborate
melody follower to rescue an idea I did not find compelling.

### Audio Sine Wave

I proposed using an already complex 3D sine-wave surface as the organized motion,
assigning its points to frequency lanes and letting each bin control the
brightness of its assigned points, with silence fully dark. A moving texture
would keep the familiar material richness while the wave's motion continued.
The aim was to let an attractive, regular surface carry frequency variation
without reducing it to static bars. **Outcome:** the result did not read as I
had imagined and was deleted. That decision concerns the audio brightness-mask
experiment; it does not reject the retained ambient Sine Wave and its rocking
variation. Attractive motion alone did not make scattered frequency-controlled
visibility musically readable.

### Audio Merkaba

I hoped the Merkaba's identifiable pyramid sections would provide better
frequency localization than an unstructured cloud. We removed tumbling,
collapsed sixteen bins into eight, and tried band brightness first. I could
make the association, but brighter pyramids were not exciting enough, so we
added each section's expansion/contraction, progressively widening the range
from roughly 70–100% to 50–100% and then 25–100%. **Outcome:** deleted. Even a
recognizable, stationary geometric subdivision did not automatically create
an interesting musical response. The normal Merkaba remains valuable; this
particular frequency treatment did not add enough.

### Audio PS Attractor and PS Spray

These were plausible ways to give existing particle effects musical force,
but I became concerned that their continuous chaos obscured the result of any
particular sound. I asked whether there was a serious reason to pursue them
when other routines offered more obvious connections. Attractor's swirling
cloud and Spray's gravity-affected emission were already interesting ambient
behaviors; a small music-driven change could be mathematically present and
still be impossible to perceive. **Outcome:** both audio adaptations were
removed. Their ambient versions remain, and this was a judgment about the
readability and tuning cost of their audio mappings rather than a rejection
of their underlying particle behavior.
