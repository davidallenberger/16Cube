# Animation catalog and playback

[Documentation index](README.md) · [Palette policies](architecture/PALETTES.md)

This catalog reflects `TestDemo.cpp` and `TestDemoAudio.cpp` at the documented
checkpoint. A concept ID is an internal stable table index; it is not the same
as its current position in the ordered deck. Serial `[position/total]` counts enabled cards only; disabled table slots
do not consume a displayed position. Combined cards choose a variation at entry.

## Ambient play order

Ten cards were renamed on 2026-12-23 (owner): the table gives the new name and the
old one. The sections below, dated notes and other documents may still use the old
names; note that **Pinwheel Arms** was Prime Symmetry, and the old Pinwheel Arms is
now **Growing Pinwheel**.

The table lists **actual descending order**, temporarily starting with two volumetric kaleidoscope auditions, followed by Box and the normal Shapes group and the grouped visual sequence. Fractal Cavern plays immediately after Julia 3D. Disabled entries are shown in their positions
with no play number. Enabling a disabled card changes the first visible card
if it precedes the enabled auditions. The nine Box brushes can require several Next presses
before Sphere; repeated Box entries are intentional. The disabled palette
audition has its own per-palette Next stepping.

| Play | Scene | Family / source under `render-board/src/` | Notes |
| --- | --- | --- | --- |
| Disabled | Fractal Sculpture | Surfaces.h / GeometryEngine.h | Disabled after rough-sphere feedback; retained callable for comparison. |
| Disabled | Palette Audition | TestDemo.cpp / Shapes.h | 49 Linear Flow full-box samples when enabled. |
| Disabled | Spring Sculpture | SpringSculpture.h / GeometryEngine.h | Original single spring retained; audition ended by owner. Other spring cards removed. |
| 1 | Box | Shapes.h | Nine-brush full-volume texture rotation. No wait between frames since 2026-12-23 (owner: Clouds looked jerky); the still Sphere too. Same color speed. Soap reads three of its four noises from a grid (2026-12-26). |
| Trial | Waving Cell Deep | Boxes.h | Right after Box, whose last paint is Waving Cell (owner 2026-12-26). For the BurnCube, where the usual one is hard to see: two strong colors, chosen from Cones' six pairs plus purple and orange, all at full value, and a choice of shift from front to back: Calm (a quarter of the usual, so the layers mostly agree) or Full (the usual). Nothing goes dark. |
| 2 | Sphere | Shapes.h | Static or expanding sphere with textured coverage; expansion stops at the faces (radius 7.5, owner 2026-12-17). |
| 3 | Tetrahedron | Shapes.h / GeometryEngine.h | Expansion rolls equally: classic, merkaba-like companions, or alternating four/eight corner fill. Normal solid/wireframe choice; tumbling unchanged. BurnCube only: expansion at 125% (owner 2026-12-20). |
| 4 | Octahedron | Shapes.h | Spinning solid; two contrasting halves are available through shape color hooks. BurnCube only: spin at 125% (owner 2026-12-20). |
| 5 | Merkaba | Shapes.h | Tumbling interlocking tetrahedra; component contrast schemes. |
| 6 | Cylinder | Shapes.h | Tumbling body and end caps. |
| Trial | Cylinder Smooth | SmoothSolids.h | Right after Cylinder (owner 2026-12-26). Same size, turning and colors; the edge fades evenly over one light instead of in three steps over two. Keeps the end color where it touches the outside of the cube, which is intentional. |
| 7 | Hemispheres | Shapes.h | Opposed hemispheres; expansion or tumble. |
| Trial | Hemispheres Smooth | SmoothSolids.h | Right after Hemispheres (owner 2026-12-26). Same change of edge; tumbles only. |
| 8 | Cones (was Opposing Cones) | Shapes.h | Tumbling pinched waist profile (renamed from Hourglass, owner 2026-12-17; code keeps SHAPE_HOURGLASS). |
| 9 | Shape Morph | ShapeMorph.h / GeometryEngine.h | Complete: five full-size solids, random next shape without immediate repeats; static gradients/solids crossfade during morphs; grows from nothing; 0.5s holds. |
| 10 | Hinge Dance | Planes.h | Every wall on whole lights (Crisp promoted, Smooth deleted, owner 2026-12-20 on the BurnCube). BurnCube only: 125% speed. 50/50 ordinary-only or folding-enabled run; enabled runs fold on 1/4 of transitions. |
| 11 | Splat | Planes.h | Planes land/collapse in successive directions with independently selected materials. Holds of 8 steps, not 15 (Splat Quick promoted, owner 2026-12-20). |
| 12 | Bounce | Planes.h | Axis-oriented planes bounce through the volume. BurnCube only: 125% speed (owner 2026-12-20). |
| 13 | Smashing Planes | Planes.h | Single-voxel-thick sheets travel, split into counter-moving planes, then destroy into particles; no adjacent-layer interpolation. |
| 14 | Plane Trails | Planes.h | Sparse matrix of heads/trails moving along a randomly selected dimension. |
| 15 | Tartan / Passing Planes | Patterns.h / Planes.h | 50/50 on entry; Tartan is in Patterns.h, Passing Planes in Planes.h. |
| 16 | Saddle | Surfaces.h | Textured hyperbolic-paraboloid surface turning around a random axis each visit. Inconsistent on purpose (owner 2026-12-20): Z is a turntable, the same from all sides; Y a pinwheel, face-on from the operative side and its opposite, mostly edge-on from the other two; X tips over and at times lies flat. BurnCube only: Y at 125%, Z at 150%. On the clock since 2026-12-23. |
| 17 | Sine Wave | Surfaces.h | Every wave on whole lights (Crisp promoted, Smooth deleted, owner 2026-12-20). One-third rocking variant (around X or Y, a coin toss since 2026-12-18); otherwise ordinary wave / cuboid split wave; colors at the normal 1x texture speed (was 4x until 2026-11-30, as were Rocking and Split) |
| 18 | Julia 3D | Surfaces.h | Shared evolving fractal cavern with independently cycling colors. BurnCube: turned 90 degrees clockwise seen from above (owner 2026-12-20). Disabled on the BurnCube, on for the desktop (owner 2026-12-21). Julia Shell deleted. |
| 19 | Fractal Cavern | Surfaces.h / GeometryEngine.h | Moving Mandelbox window; 3× motion/color speed after first audition. |
| 20 | Wobbling Dish | Surfaces.h | Two kissing rings wobbling at 45 RPM, anti-aliased with a full-color center (Smooth promoted, owner 2026-12-20). |
| 21 | Aurora | Surfaces.h | Two wispy curtains; validate on large cube. |
| 22 | Vert Streamer | Streamers.h | Four independently painted wandering stream heads. On the clock since 2026-12-23; frames between two steps draw the path part of the way. |
| 23 | What The Helix | Streamers.h | Helical rope with non-solid material, drawn as the true curve and anti-aliased between layers too (Smooth promoted, owner 2026-12-20). |
| 24 | DNA (was DNA Spiral) | Streamers.h | Two intertwined strands with rungs, full-value Rainbow, softened up and down as What The Helix; the missing rung glides with the strands. The strands run on the outermost lights around a rounded square, to fill the corners (about 252 of 256 columns, 3% cut off by the faces). (DNA Spiral Smooth promoted, original deleted, owner 2026-12-21.) BurnCube only: 125% speed, colors too. Faster drawing 2026-12-26, same picture. |
| 25 | Fibonacci (was Fibonacci Scaffold) | Surfaces.h / GeometryEngine.h | Fourfold scaffold with an 8-plane trail. Spiral variant disabled; implementation retained. |
| 26 | Pretzel (was Lissajous, Chunchun (Liss)) | Streamers.h | Flock following a Lissajous path, also drawing the lights a bird passes between frames, each at full brightness (Smooth promoted, original and Thick deleted, owner 2026-12-21). Smooth was anti-aliased and flickered: a bird's total light varied by about 37% as it swelled from one light to eight and back between lights. Neighboring birds' colors are blended, so a light no longer jumps color as one bird follows another. |
| 27 | Birds (was Chunchun (Serp)) | Streamers.h | Original serpentine volumetric flock path. Twice the frames since 2026-12-23, so its trails have fewer gaps and more light. |
| 28 | PS Ghost Rider | Streamers.h | Travelling head with emitted spiral/diverging particle tail. |
| 29 | Hula | Streamers.h | Rotating swept hoop/streamer presentation; non-solid palette treatment. BurnCube only: 150% speed, colors too (owner 2026-12-21). |
| 30 | Floating Rings | Streamers.h / GeometryEngine.h | Finished: three equal near-full-size toruses continuously rotate and wander with gentle rainbow color evolution; no audio. Tube radius 0.8 bulb, was 0.525 (0.8 promoted, owner 2026-12-21): 1.7x the light. |
| 31 | Pipes | Streamers.h | Independent vertical pipe motion with its own coloring. |
| 32 | Waffles (was Recursive Cube) | Surfaces.h / GeometryEngine.h | Eight synchronized crisp rainbow mice; immediate start and deeper recursive rectangles. Faster drawing 2026-12-26, same picture. Its own 40 ms frame wait removed. |
| 33 | Wild Mouse | Streamers.h | Wandering heads with solid or independently selected palette materials. |
| 34 | PS Spray | Streamers.h | Disabled (owner 2026-12-17: a mess at both cube sizes). Position and aim randomized on entry. |
| 35 | Comets | Streamers.h | Volume-scaled 3D heads with fading rainbow trails. |
| 36 | Drift Rose 3D | Streamers.h | Non-audio shared irregular petal/rose geometry; full-value Rainbow and a partial (0.35) brightness boost for each anti-aliased point, 1.75x the light (Brighter promoted, owner 2026-12-21). A full boost flickered. The audio Drift Rose Volume is unchanged. |
| 37 | Vector Arms | Streamers.h | Vector-driven arms with its preserved color treatment. |
| 38 | Plasma Arms | Streamers.h | Rainbow plasma-field arm presentation. |
| 39 | PS Galaxy | Swirls.h | Two or three spiral arms chosen equally; full disc tumbling slowly in 3D, sized each frame to fill the cube (owner 2026-12-17; was a +/-45 degree rock). Each star's nearest light is at full brightness and full-value color, as Black Hole: about 1.7 to 2 times the light (tried and dropped 2026-12-21; promoted after seeing Galaxy on the BurnCube, owner 2026-12-26). BurnCube only: 125% speed (owner 2026-12-21). |
| 40 | Black Hole | Swirls.h | Orbital stars around the center, distinct from PS Galaxy: they glide between lights at full color (`SoftPoint.h`); full-value Rainbow; the center stays one crisp light (Smooth promoted, original deleted, owner 2026-12-21). |
| 41 | PS Attractor | Swirls.h | Deck enables AgeColor; Move/Swallow remain off. |
| 42 | Cyclone | Swirls.h | Organized winding streamers; volume-based footprint. |
| 43 | Tornado | Swirls.h | Spinning funnel/helix geometry with selected palette. Drew about 10 frames a second until 2026-12-23, too few to follow its arms. |
| 44 | Atomic Orbits | Swirls.h | Four rainbow-traced orbits, central cycling sphere, shared tumble/ellipse renderer. |
| 45 | Ribbons (was Coprime Weave) | Surfaces.h / GeometryEngine.h | Three broad ribbons with 2.5/3.5/5.5-second periods and shared tumble. |
| 46 | Pinwheel Arms (was Prime Symmetry) | Surfaces.h / GeometryEngine.h | Interacting 3/5/7-arm figures in orthogonal planes. Faster drawing 2026-12-26, same picture. Its own 40 ms frame wait removed. |
| 47 | Growing Pinwheel (was Pinwheel Arms) | Swirls.h | Progressive 4 → 6 → 8 → 10 arms with transitions. |
| 48 | Atom Smasher | Explosions.h | Incoming particles meet and launch a destruction burst. |
| 49 | Fireworks | Explosions.h | Random selection across the implemented burst families. |
| 50 | PS Impact | Explosions.h | Falling colored meteor, kinetic tail, and floor splash. |
| 51 | Scatter-Gather (was Vapor Burst / Reform) | SculptureBurst.h / ParticleEngine.h / GeometryEngine.h | Complete: 170 independent ballistic sparks explode and reform; full-value rainbow, 2.4s motion / 0.6s hold. |
| 52 | Flying Boxes | Boxes.h | Moving box with newly selected materials during its lifecycle. |
| 53 | Voronoi | Boxes.h / TextureEngine.h | Original fractured crystal treatment at 1×; fixed full-value Rainbow colors. Faster drawing 2026-12-26, same picture. |
| 54 | Kaleidoscope | Kaleidoscope.h / GeometryEngine.h | 50/50 hexagon/star or hexagon/diamond on entry; six interleaved outward-expanding contours, 1.25-voxel boundary blend. Slow on purpose (0.8 layers a second); the shape math is worked out once per run. |
| 55 | Lattice (was Box: XOR Lattice; renamed by owner 2026-12-21) | Boxes.h / TextureEngine.h | Rainbow/Party only; integer block shifts with 400 ms crossfades. Faster drawing 2026-12-26, same picture. |
| 56 | Moving Boxes | Boxes.h | Multiple independently painted moving boxes, on the clock since 2026-12-23, moving faces anti-aliased (owner idea, chosen over crisp on the desktop 2026-12-23, for both cubes; go back to crisp if it bothers on the BurnCube). |
| 57 | Rolling Ball | Balls.h | Textured moving sphere, solid or shell. No wait between frames since 2026-12-23 (owner). |
| 58 | Bouncing Balls | Balls.h | Strand-oriented bouncing scene, one ball per floor column; not the same as Bouncing Ball. Each ball is colored by a still Spatial Gradient of the palette at full value (owner, 2026-12-18; before, all balls shared one palette color). |
| 59 | PS Box | Balls.h | 200 reference balls; 250 ms displayed-color transition. |
| 60 | Bouncing Ball | Balls.h | Multiple material-bearing bodies; gravity, contacts, bounded energy reinjection. No wait between frames since 2026-12-23 (owner). |
| 61 | Lava Lamp | Balls.h | Palette-colored evolving volumetric blobs/metaballs; speed 1.0x or 0.3x (the 2.5x choice was removed, owner 2026-12-17). |
| 62 | Color Twinkles | Patterns.h | Independent colored sparkle/twinkle population. |
| 63 | Rain | Patterns.h | Falling textured/colored rain presentation. On the clock since 2026-12-23. |
| 64 | Random Fall | Patterns.h | Falling points with a faster return journey. On the clock since 2026-12-23. |
| 65 | Breathing (was BPM Volumetric) | Patterns.h | Ambient musical-rate mathematical pulse pattern; not live audio input. |
| 66 | The Matrix | Patterns.h | Original narrow green rain trails with pale tips. |
| 67 | PS Fire | Flows.h | Compact hot embers, floor-area emitters, shared wind and local turbulence. |
| 68 | PS Waterfall | Flows.h | Existing approved particle Waterfall; procedural trial removed. |
| 69 | PS Volcano | Flows.h | Deck sets plumeWidthScale=1.5; single wider jet. |
| 70 | Eye of Sauron | EyeOfSauron.h | Radial fire with black through-volume pupil. |
| 71 | Tetris | Games/ | Autonomous Tetris animation; distinct from interactive registry app. |
| 72 | Rubiks Cube | Games/ | Autonomous scramble-and-solve show. |
| 73 | Text: F Yeah | Letters.cpp / Icons.cpp | Fixed text/icon marquee with dimmed textured background. |
| 74 | Text: Just Yes | Letters.cpp / Icons.cpp | Fixed text/icon marquee with dimmed textured background. |
| 75 | Text: Cubina | Letters.cpp / Icons.cpp | Fixed text/icon marquee with dimmed textured background. |
| 76 | Text: Pizza | Letters.cpp / Icons.cpp | Fixed text/icon marquee with dimmed textured background. |
| 77 | Icons: CW | Letters.cpp / Icons.cpp | Clockwise wrapped icon sequence. |
| 78 | Text: FYB | Letters.cpp / Icons.cpp | Fixed text/icon marquee with dimmed textured background. |
| Disabled | Ovoid | Shapes.h (disabled) |  |
| Disabled | Torus | Shapes.h (disabled) |  |
| Disabled | Icons: CCW | TestDemo.cpp / retained experiment |  |
| Disabled | Text: Israel | TestDemo.cpp / retained experiment |  |
| Disabled | Noise Clouds | TestDemo.cpp / retained experiment |  |
| Disabled | Meteor 3D | TestDemo.cpp / retained experiment |  |
There are 78 enabled ambient concepts out of 88. Shuffled playback uses
weighted art and billboard bags rather than this order. `demoBoost` controls
bag multiplicity, and the Box brush rotation creates a slot for each of nine
materials. Enabled rules, permitted shape motions/renders, and dispatch remain
the source of truth; a method existing in a family file does not enable it.











## Audio play order and visual mapping

For the creator's goals, the auditions that shaped these routines, and their
degree of success, see [Audio routines](AUDIO.md).

Audio has a separate deck; default descending playback gives the order below.
The active source is independent of the selected visual. Each call starts its
local effect state again; managed playback owns timers and Next. Audio method
calls outside the managed deck are intentionally untimed development calls.

| Play | Card | Input and spatial idea |
| --- | --- | --- |
| 0 | Audio Data Monitor | Off (owner, 2026-12-04, after the try set; it was on and first for it, off before from 2026-11-29). Diagnostic (v6 data, 2026-11-29; phrase v7, 2026-12-04; v8: magenta 2x2 voice column, its top white for each syllable, yellow vertical edges for a drop): floor = 8 cells, one per beat of the 8-beat phrase (X quarter = beat in bar, Y half = first/second bar; beat 1 red, 3 orange, 2 and 4 blue; full brightness when set by a section change); before the phrase is known, floor half = strong beat (left red) or weak beat (right blue), dim white alternating while unknown, ceiling flash on each predicted beat, pillars = intensity (orange) and presence low/mid/high (red/green/cyan) |
| 1 | Vector Arms | The animation deck's Vector Arms unchanged (effect speed 132; no audio), beside its audio version to compare (2026-12-02) |
| 2 | Vector Arms Audio | Trial (2026-12-01, reworked 2026-12-02): the original's wander unchanged (8 rainbow rays from an origin near the middle to tips roaming the cube, at its own speed, with trails); the music adds a small loop around each tip, on a clock that runs only with sound (loudness speeds it x2.4, each beat kicks it x5.9, Cube Light's bass-onset envelope), 1 light wide when quiet, 3 when loud. Crisp rays 1.6 lights thick when quiet, 3.4 when loud. The first version sped the whole wander and swept too far |
| 3 | Pinwheel Arms | The animation deck's Pinwheel Arms unchanged (comparison look, effect speed 32; no audio), beside its audio version to compare (2026-12-02) |
| 4 | Pinwheel Arms Audio | Trial (2026-12-01, slowed 2026-12-02): Pinwheel Arms' comparison look with spin, tumble, twist and hue drift on a musical clock: the original's speeds when quiet (one spin per 3.5 s), loudness up to x1.6, each beat a x1.0 kick and a curl of the arms (about 6x slower than the first version, which was far too fast). The layout steps 4 -> 6 -> 8 -> 10 arms every 16 beats (64-beat cycle), morphing over 2 beats (PinwheelLayout.h, shared with the original). Arms 0.5 lights thick when quiet, 1.5 when loud |
| 5 | Box Music Flow | Trial (Box Music v2, one card per look since 2026-11-30): linear-flow slabs, the whole palette always lit (2026-11-30); the slabs rock back and forth once per beat for 8 beats (louder swings wider), then travel one color band per beat for 8 |
| 6 | Box Music Distance | Box Music look: three metaballs rock once per beat for 8 beats (louder swings wider), then travel along their orbits for 8 (2026-11-30, was 4 + 4); louder makes them bigger until they merge (white cores) |
| 7 | Box Music Hiphotic | Box Music look: the Hiphotic lattice tightens on each beat and relaxes; its colors rock once per beat for 8 beats (louder swings wider), then step forward once per beat for 8 (2026-12-01; was a steady one cycle per 4 beats); full saturation always (2026-12-01; loudness no longer changes it); the rock swings 25% less than Flow's and Distance's (2026-12-02: Hiphotic shows more bands, so the same swing read as faster) |
| 8 | Box Music Tartan | Box Music look (Rainbow): crossing planes drift in steps on the beat; louder lights more of the planes around each main plane (quiet: thin skeleton) |
| 9 | Audio Shapes | 50/50 Cylinder or Octahedron; the body changes color every 8 beats (2026-12-01; was dedicated kicks; a beat-stepped tumble card was tried and removed the same day), BPM changes rotation, volume sizes eight corner cubes |
| 10 | Frequency Cubes 8 Bands Corner | Merge adjacent FFT pairs into eight regions; grow solid cubes outward from the corner nearest center; size response with release smoothing, full color and minimum one point |
| 11 | Frequency Planes / Discs | Equal shape choice; eight paired bands control area of mirrored horizontal planes or filled discs |
| 12 | GEQ | Surround bars + center bass sphere (2/3 probability) or inward bars (1/3) |
| 13 | PS GEQ | Equal choice of 4-, 16-, or 32-nozzle same-band clusters; frequency-driven launches, spread, gravity, and short afterimage |
| 14 | Bouncing Balls Wave | Complete (2026-12-01; was "Bouncing Wave"): one ball per floor column; every 2 beats every resting ball is kicked up by two crossing Music Sheet-style waves (flowing and slowly turning), then only gravity, no bounce: the airborne balls form the wave, which rises, peaks and falls apart. Gravity follows the tempo so an average ball lands on the next kick; loudness sets the average height. A random non-solid palette per visit laid on the floor by the static Spatial Gradient; each ball keeps its floor spot's color, never changing in flight (2026-12-01); resting balls dim. Energy (2026-12-01): kick height x1.5 (bouncingWaveGain; the tallest balls may leave the top and fall back), and a 90 ms white flash as each ball leaves the floor |
| 15 | Bouncing Balls Audio | Rainbow tile groups jump on the beat clock (one section per beat; volume sets height, 90 ms white accent at launch; nothing launches in silence); paired OrbitInward pattern only, retained bounce energy |
| 16 | Music Sheet | Removed from the deck (owner, 2026-12-04; code kept as Audio::wavyBase for tools/cube_light_compare). Was Complete (2026-12-01; plays right after Bouncing Balls Audio). Trial from 2026-11-30; replaced the beat-stepped sheet): port of Cube Light's "Wavy base" preset of wavy-sheet (MIT; what the owner sees at cube.porg.dev/#wavy-sheet): two crossing waves flow continuously; each bass kick kicks the height and pops a center dome (0.25 s decay); loudness raises it a little; bass ripple, mid wave and treble shimmer; slow spin, faster when loud; fixed thickness 1.4 as in the browser; Sine Wave's shader and full palette pool (one-hue audition reverted, owner 2026-11-30), brightness falling off from the surface; inputs computed like Cube Light's browser (each band against its own recent range, its bass-onset beat), so at sensitivity 1 it matches the original's motion ([comparison](../tools/cube_light_compare/README.md)); `musicSheetSensitivity` (Audio::Controls) scales the sound terms; 1.25 (owner, 2026-11-30, after trying 1.5). The treble shimmer stays at Cube Light's height in lights, outside the beat kick and the lever: scaled up it made hits jagged (replay roughness 0.73 -> 0.48 lights/column; Cube Light 0.42) |
| 16b | Music Sheet Lurch Smooth Calm | Trial (owner, 2026-12-04: Music Sheet "never quite the same as the browser"; plays just before Music Sheet, which is unchanged). Music Sheet's Wavy base waves, Cube Light inputs, loudness (volume 0-100 x 0.5) and varied colors as Music Sheet shows them, with: the waves' clock idling at 0.4x and lurching on each beat (+3x on the bass-onset envelope, gone in 0.25 s, as Vector Arms; ~3 lights of flow per kick); the field turning ~13 degrees per kick (for the browser's beat-sped camera orbit); the surface anti-aliased as Sine Wave's rocking version (which splats through GeometryEngine::drawWuVoxel): a height field's x and y are whole lights, so the split is vertical only, GeometryEngine::drawStrandVoxel, one light shared between the two rows the surface falls between; steep slopes closed below it. Kept over Music Sheet Lurch Smooth (song-range loudness x 1.2, full value; removed the same day); the crisp versions (Lurch, Lurch Calm) were removed too (owner: a crisp sine sheet looks wrong next to our anti-aliasing) |
| 16c | Music Sheet Voice | Removed (owner, 2026-12-04, same day: "too much going on to notice"). Smooth Calm whose palette stepped 1/8 round on each sung syllable. In git |
| 16d | Lattice | Trial (owner, 2026-12-04/05, after an Apotheneum video at 1:10-1:20, where each hit cuts to a new picture; plays just before Tetra Division Beat). Its cross hatch is lines on a surface; Tartan failed here because a plane in a 16^3 volume is a wall that hides what is behind it (lit 23-89%, drifting). So the hatch is rods: a sparse lattice of crisp one-light rods along 2 of the 3 axes (3 axes read as chaos), spacing 3-5, each rod its own full-value Rainbow hue, moving straight (never bent): slide (the lattice glides one spacing per 2 beats along a random axis or two-axis diagonal), scissor (the two rod sets glide opposite ways, each across a random cross axis) or sway (rods swing 1.5 lights, neighbors out of phase). Follows the tempo (owner: the cuts are right above ~100 BPM, frenetic below). Calm (the start): one lattice moving continuously, no black, new rods every 8 beats, slide or scissor alternating with sway. Frenetic: each phrase, 4 beats of lattice flips (beats 1 and 3: slide or scissor, then sway; 1.75 beats on, a quarter beat of black) then 4 beats of a guest card from a shuffled bag, showing a moment, not its build-up: Cube Division at 8 or 27 cells or Tetra Division at its 4 or 8 corner pyramids (both pulsing per beat on the static Spatial Gradient, a new palette each visit), or Rotating Planes' own look. Guests draw through their cards' own code (drawTetraStage, RotatingPlanesLook; drawDivisionCells is Cube Division's steady-state boxes). Tempo gate with hysteresis: frenetic after the tempo is locked and > 104 BPM for 4 beats, calm after < 96 or unlocked for 8 beats (lock added 2026-12-05: unlocked, the BPM is a guess; the four Enya tracks were locked 1-6% and read 133-166 for 66-85, EDM is locked 61-98%), switching on the next bar line and starting with a lattice. Debug line: mode, BPM, the held-beat count, beat k/8, motion or guest; serial: each picture, guest and mode switch. Earlier: Lattice Flip alone (new lattice each weak beat; 0.2 s on then black; random motions; Orbit and a rod-bending Snake dropped) and Lattice Mix (frenetic only); merged 2026-12-05; Caveat (owner, 2026-12-05): the BPM is trustworthy only when the music has a steady beat; on soft, beatless music it reads wrong, so the gate can pick the wrong mode there |
| 17 | Funky Plank | Eight merged band lanes, two columns wide around perimeter; discrete ROYGBIV level buckets flow through history. Dark rows keep a dim rim outline: top and bottom rings and corner columns (sign of life, 2026-11-29). |
| 18 | Cube Division Beat | Complete (2026-12-01; plays just before Static Cartoons). Trial from 2026-11-30 ( after Apotheneum's 1 -> 9 -> many circles), crisp wireframe boxes (rasterFastBox): the cube is cut into equal cubic cells, 1 -> 8 (2x2x2) -> 27 (3x3x3), each held 8 beats. Every cell pulses one shape per beat: it appears at 15% of its cell, grows in the first 0.2 beat to a size set by loudness (30-100% of the cell, a dark light always between neighbors), then shrinks to 40% of that peak while fading out, gone by 0.75 beat. In the second half of beat 8 the shapes split out of their parent cell (or gather into the center before the single shape), so the new count lands on beat 1. Colors: static Spatial Gradient shader (never moves) from getSmartPalette (any palette, 1 in 8 a single vibrant color), chosen again only when the count changes. No white flash. Dropped: 2x2x4 '16', 4x4x4 '64', the single-color card with the flash, filled-box and sphere versions, Beat Builder |
| 19 | Cymatics | Complete, a big winner (owner, 2026-12-01; plays right after Cube Division Beat; was "Singing Cube 2", grew out of Singing Cube, which was removed with the Checker cards): standing-wave pools in two alternating colors that swap on the beat with a quick crossfade; every 8 beats the wave steps to its next mode (1x1x1, 2x2x1, 2x2x2, 3x3x2, blended over a beat), so the picture keeps evolving; size follows song-range loudness (~5% to ~60% of the cube) |
| 20 | Static Cartoons | Complete (2026-12-01; plays right after Cube Division Beat). Port (2026-12-01) of Cube Light's tv-static, "static cartoons" preset (MIT): black cube; each beat a burst of glitches flashes at random lights, a white center with pure red, green and blue arms along three axis directions; the beat stretches the arms, and the stretch sweeps 0 -> 4 -> 0 over 8 s. Scaled from Cube Light's 10^3 (lengths x1.6, count by volume). Arms crisp at full brightness, palette colors at full value (2026-12-01). Colors: every 16 beats a new equally likely choice among our non-dark palettes (static Spatial Gradient: each lit light shows the field's color where it is) and Cube Light's classic white/RGB look (so the classic look is rare); each choice is logged and named in the debug line |
| 21 | Audio Rain | Complete (2026-12-01; plays right after Cube Division Beat). Owner's Rain look driven by Cube Light's rain with the owner's settings ("Space elevator"): 1 drop/s plus a burst of 20 on every beat (per 10x10 floor), 12.5 layers/s +-60% sped up by tempo (x2 at 120 BPM), trail fade 0.52 per frame. Colors are ours (2026-12-01; Cube Light's palettes removed): a new random palette every 16 beats, each drop its own spot. Rain Sheet (the ambient Rain driven by the same triggers) was auditioned and removed 2026-12-01: Audio Rain won |
| 22 | Crystal | Complete and on, after Audio Rain (owner, 2026-12-01; no further work planned for now; replaced the original volume-sized Crystal): made and unmade every 32 beats in four 8-beat phases, one layer per beat, the second half mirroring the first (final, 2026-12-01): crystal grows to the outer faces (1-6) and rests (7-8); the 8 corner tetrahedra grow in to it, no gap (9-14), and rest full (15-18, four beats of the inner pulse around beat 16); they melt back (19-24); the crystal rests (25-26) and is unmade (27-32), the seed showing on beat 32 only. Phases follow the shared beat clock. White pulses on every beat, rests included (no dead beats): the crystal's outer surface, the tetrahedra's inner surface, or the seed when both are gone; at full size the crystal seems to pulse white inside the cube. Random palette per visit, bands by layer; each layer keeps its color for the whole cycle (no drifting in parts that aren't changing), and each new cycle starts from a new place in the palette; tetrahedra use the other half. Volume plays no part. Idea from hex-wall's snowflake pattern (concept only) |
| 23 | Rotating Planes | Complete (owner, 2026-12-02; was a trial at the head of the deck), right after Crystal among the beat-driven cards: port (2026-12-01) of Cube Light's rotating-planes (MIT) with the owner's settings: 4 planes in rainbow hues, rotation 0.05 rev/s, sweep 0.12, thickness 0.4; loudness speeds the turn (x2.4) and slide (x2.5) and fattens the planes (x1.5); each beat (Cube Light's bass-onset envelope) kicks the turn (x5.9) and slide (x6.0). The brighter color wins where planes cross; soft edge across each plane's thickness |
| 24 | Tile Planet | Complete (owner, 2026-12-02; plays right after Rotating Planes; colors replaced 2026-12-04 when Tile Planet Palette Rainbow won and took the name). After Synesthesia's HEXOplanet (concept only): a ball of radius 6 spinning steadily about an axis tilted 35 degrees, the axis circling slowly (40 degrees a second when quiet, 80 when loud), always tumbling, rising tiles included; tiled 4x4 on each cube-sphere face into four groups; on each beat one group's tiles rise outward as columns (up by 0.2 beat, back by 0.8), the groups taking turns; song-range loudness sets the reach (1-3.5 lights). Colors: a texture painted in the planet's frame so it tumbles with the ball, each column carrying the color of the surface spot it rises from; one of Uniform Cycle, Spatial Gradient, Linear Flow or Hiphotic (owner's list), palette from the full pool (Hiphotic native HSV). A rising tile turns one solid color, the hue of an always-cycling rainbow (~2.6 s a turn) taken as it starts to rise, held until it lands. Full value; shader, palette and lift named in the debug line. History: the 3x3 versions (whose thrown tiles flattened against the walls as big slabs) and the inset variant were removed; until 2026-12-04 the groups wore four Rainbow or Party colors handing off every 8 beats (in git); that day's trials Palette Raise (the texture itself rising) and the still-ball Flow and Cycle were removed |
| 25 | Freqwave | Equal wireframe-box or sphere shell; beat-clock emission (spheres carry on past the faces at full brightness, then fade out toward the corners, 2026-12-01), dominant band chooses hue, continuous outward travel at max sample brightness. A dim minimal shape stays lit at the center in the last emitted color (sign of life, 2026-11-29).. Complete (2026-12-01): chosen over Cube Light's audio-ripple, which was auditioned beside it and removed |
| 26 | Corner Burst | Equal Plane/Sphere/Box front; volume holds crest, sustained fall releases it to travel independently |
| 27 | Breathe | Equal Sphere, Checkerboard, Diagonal, Helix; shared musical clock controls breathing |
| 28 | Puddle Peak | Shared qualifying attacks spawn bursts; smoothed volume sizes them |
| 29 | Plasmoid Depth Mirror | WLED-inspired strip waveform mapped through mirrored cube depth; volume controls visible fill. Two beat-driven trials (Plasmoid Beat: a flash per beat; Plasmoid Beat Share: the beat setting the lit share) were removed 2026-12-01: the continuous volume response already follows the beat and is less jerky |
| 30 | Drift Rose Volume | Shared rose renderer, 80 spokes, volume/midrange fallback changes reach |
| 31 | Waverly | Volume-driven opening/closing surfaces; optional midrange fallback; curated moving looks |
| 32 | Julia Volume | Volume selects closure on the shared fractal parameter path, with effect-local smoothing |

Try set (2026-12-04, protocol v8; see [TRY_SET_2026-12-04.md](TRY_SET_2026-12-04.md)).
Outcome (owner, 2026-12-04): the alternates replaced their originals under
the original names. Crystal and Cube Division Beat now run on `PhraseSteps`
(elastic steps: they start stage 1 at once and reach the phrase line by one
longer or shorter step, never skipping; a drop restarts the cycle; Crystal
keeps its inner pulse). Fire Audio's voice warmth now comes from the command
board's voice level and syllables instead of the mid-band swing. The
shared-beat-count versions and the mid-band cue are in git. Voice Fountain,
the Audio Data Monitor and Syllable Sparks are off (descending play starts at
Audio Shapes). The other 8-beat-step cards went
elastic the same day (owner): Tetra Division Beat and Cymatics (any stage
4-12 beats), and Music Box: Linear Flow and Distance Field (only the rock
stretches, 4-12 beats; travel and freeze stay 8, so the freeze's colors
still make one full turn). Replay on 6 songs: 75-96% of steps start on
beat 1 of the phrase while it is known, no stage skipped. Linear Flow's
freeze now flips its colors on its first beat (it used to only stop on the
first beat and flip from the second, which looked like a skipped flip).

| Plays | Card | Input and spatial idea |
| --- | --- | --- |
| off | Syllable Sparks | Mid-height ring swelling with the voice and kicking on the beat; 1-2 sparks per syllable with 4-light trails, color stepping per syllable |
| off | Voice Fountain | Floor ring expands on every beat; 2x2 center column springs with the voice level (1-14 lights); each syllable throws 2 droplets that fall and splash. Random palette, logged |

Attack Monitor remains disabled between Corner Burst and Breathe in descending
order. Puddles is disabled (2026-11-28): it spawns on a timer, not on the music. Waverly chooses equally among six mechanisms, then equally between
Rainbow/Party for the five palette-based mechanisms; Hiphotic uses native hues.
This is not an equal choice among its eleven named looks. Waverly, Breathe,
and Planes/Discs remember their selected look through a source restart and
choose again after manual/automatic advance.

### PS GEQ layout names

The 4/16/32 labels describe repeated launch positions per band, not FFT size:

- **4** (`GeqLayout::Clusters`, `animateParticleGeqClusters`): 16 bands with
  16 nozzle copies each, arranged as 2×2 same-band clusters repeated in the
  four floor quadrants. Every quadrant contains all 16 bands.
- **16** (`Tiles`, `animateParticleGeqTiles`): 16 bands, one 4×4 same-band
  tile each. The placement intentionally swaps selected bands to put some
  mids toward the center.
- **32** (`PairedBands`, `animateParticleGeqPairedBands`): eight adjacent
  merged band pairs, each occupying a 4×8 patch (32 nozzle positions).

Each layout covers 256 reference floor positions on 16³. One compact record
can be replicated across nozzle copies; 256 nozzles do not require a distinct
simulated record per nozzle per launch. All use the approved simultaneous
batch approach, speed 165, random lifetime/speed variation, divergence,
gravity, a short retained image, and a full-brightness nozzle floor. This is
still an audition: brightness, visual flicker, overlapping RGB, and sparse
frequency energy make matching the upstream 2D GIF difficult. The removed
WLED-comparison and old V1/V2/V3 cards are not additional active deck entries.

## Crisp or anti-aliased

Rule 15 of the [design principles](AUDIO.md#design-principles-2026-12-02) decides,
for ambient cards too.

## Shape versus scene semantics

Ordinary shape cards randomly choose among allowed motions and render modes
from `SHAPE_RULES`; enabled motions are not uniform across shapes. Box is
stationary/filled with animated material. Sphere is static or expanding.
Octahedron spins at its halved deck rate. Merkaba tumbles. Cylinder tumbles.
Some methods support additional combinations not enabled in this deck.

Several visually related names represent distinct implementations:

| Names | Distinction |
| --- | --- |
| Black Hole / PS Galaxy | Tumbling orbital stars versus a persistent spiral disc with two/three arms |
| Bouncing Balls / Bouncing Ball / PS Box | Older strand bounces versus material-bearing colliding bodies with energy replenishment versus WLED-inspired force-driven particle box |
| Pinwheel / Plasma / Vector Arms | Progressive rotating arm geometry versus plasma field arms versus vector burst motion |
| Comets / Plane Trails | Free 3D heads versus a sparse matrix moving along a selected dimension |
| Fire / Volcano / Waterfall | Floor flame/turbulence versus an upward bouncing hot jet versus a falling four-face curtain |
| Corner Burst / Freqwave | Post-crest release from a corner versus beat-emitted shells from the center |

## Marquees, games, and preserved experiments

The final ambient group contains the enabled text/icon cards and autonomous
Rubiks/Tetris shows. Interactive games are separate CubeSystem registry apps;
selecting a game menu entry does not make it an ambient card.

Disabled ambient concepts are Ovoid, Torus, Icons CCW, Text Israel, Noise
Clouds, Meteor 3D, Palette Audition, and Fractal Sculpture. Disabled does not mean removed from
source. Previously deleted experiments (Octopus, Vortex, Rocktaves, audio
Merkaba/Sine Wave, PS Blobs/Ballpit, audio Spray/Attractor, and extra shell or
Matrix auditions) should not be described as merely waiting in the active deck.
The current source catalog takes precedence over historical chat names.

The eight-band Frequency Cubes card uses seven canonical rainbow swatches
plus white for its eighth region. Audio Shapes' corner cubes are a different
volume-driven overlay: their shared cycling color is ROYGBIV-only, with white
excluded. Cylinder's maximum corner cube is 3³; Octahedron's is 4³ on the
reference canvas. Their hue changes every six seconds with a 600 ms transition,
independently of the kick-driven body colors. Rotation maps quiet input toward
0.1× and faster BPM up to 3× through the shared shape frame-control callback.

## Fractal auditions

The regular grouped order is restored. Coprime Weave sits beside Prime Symmetry
and Pinwheel Arms in Swirls; Recursive Cube and Wild Mouse are adjacent in
Streamers. One combined Fibonacci card follows DNA Spiral. **Fractal Cavern** is accepted and plays immediately
after **Julia 3D**. **Fractal Sculpture**
is disabled after the first physical audition. Both use Rainbow at full material brightness with fractional boundary
coverage. Cavern now cycles the palette in eight seconds; Sculpture retains
its original 24-second cycle. They use GeometryEngine's shared fractal fields
and volumetric rasterizer, TextureState's cycling palette sampler, and the
existing cached tumble transform. Julia's renderer and existing look are
unchanged. There is no separate per-face rendering or camera projection.

Cavern samples a gently changing four-fold Mandelbox while translating through
it on three axes. On 16³ the translation component peaks at approximately
1.25 / 1.04 / 0.89 voxels per second in X/Y/Z, with an additional
1.5 / 2.4 / 0.9 degrees-per-second field rotation. A shared 3× cavern
speed multiplier also accelerates the small fold-scale evolution and color
cycle, leaving the shape, path, and palette intact. The path traverses the
fractal rather than repeatedly zooming unresolved details. The sampled region
was selected to keep visible surfaces and openings on all six faces.

Sculpture is a centered, five-iteration power-eight Mandelbulb with a shared
2.0 / 3.2 / 1.2 degrees-per-second tumble. Its low-order lobes remain a stable
object as its orientation and contour colors change. The power calculation
uses algebraic angle doubling instead of repeated trigonometric calls.

`Surfaces::FractalSettings` exposes shortest frame (16 ms, so no wait of its own), color period,
cavern speed multiplier/travel rate, and sculpture tumble rate. Serial reports the selected
look, cycle, motion rate, lit count, draw time, and frame work time. Slow
frames skip additional waiting; these are target rates, not hardware timing
measurements. No additional framebuffer or scratch arena is allocated.

Host checks cover 90 sampled seconds on both canvases, changing geometry and
colors, all-face cavern participation/openings, finite fields including poles,
Mandelbulb equivalence to a trigonometric reference at selected points, Hold,
clock wrap, and front-of-deck registration. On 16³ the sampled cavern occupies
roughly 37–49% of voxels and the sculpture roughly 40–41%. Physical speed,
smoothness, color, and visibility still require auditioning.

First physical feedback: Cavern is promising and received the 3× speed
increase. Sculpture reads as a rough sphere with artifacts, so additional
fractal detail is not the desired next step. A clearly deforming or recursive
open structure is the replacement direction. Both locally supplied video
references were subsequently inspected: organic multiscale branching in the
first and porous repeated architecture in the second informed the three
scaffold auditions below.

## Recursive scaffold auditions

**Recursive Cube** and **Wild Mouse** are adjacent at Wild Mouse's original
Streamers position: **Pipes → Recursive Cube → Wild Mouse → PS Spray**.
**Fibonacci Scaffold** follows **DNA Spiral** and precedes Chunchun
(Liss). The spiral variant is disabled (owner, 2026-12-03); every sweep uses
the scaffold. Spiral sweep and geometry code remain available for later.
Serial identifies the actual selected variant on each sweep. Shared geometry
owns all coverage; no private voxel renderer, framebuffer, particle pool, or
extra task is added.

Recursive Cube starts its eight synchronized mouse trails immediately, with no
outline hold. They share one spatially accelerated arclength clock, starting at
mirrored corners and tracing the parent frame, one-third-size corner cubes,
and center copies. This same connected walk now recurses again within every
copy while the smallest rectangle can still span at least one voxel, capped at
five levels. On 16³ there are three levels with sides 15, 5, and about 1.67
voxels; desktop also uses three levels. Each walk covers all edges, retracing
four edges per cube to close without jumping between generations. Tails grow
from entry and span three times Wild Mouse's length: three times (RNDR_X × 3
positions, capped at 64, minus one). On 16³ this is 141 voxels, 1.5x the prior
94-voxel trail. Speed is now 36 voxels/second on the outer faces and increases
linearly with cubical depth toward a 108-voxel/second center limit. The one-third
inner cube runs at about 84 voxels/second. The center-depth metric uses the
largest normalized axis distance, preserving mirrored synchronization. A
5ms-step midpoint integrator accumulates travel continuously, independently of
render cadence. Trail length/fading remain spatial rather than time based. Paths stay fixed, with crisp one-voxel plotting and
whole-hue overlap selection; only tail age reduces material brightness.

The original scale/tumble cube director remains callable through FractalLook
for comparison. The Sierpinski Octahedron audition has been deleted.

Fibonacci Scaffold keeps the previous pattern's outer-face design: four
quarter-turn copies of a right-angle path whose segments shorten by 1/phi.
A sweep starts from a randomly chosen side face (±X or ±Y, never ±Z),
moves through the full depth, and rotates smoothly by 45 degrees
per voxel of travel. One sweep takes eight seconds, including 400ms pauses at
each edge. Starting faces come from a shuffled four-face cycle: each of
±X/±Y occurs once before reshuffling, with no immediate repeat at a cycle
boundary. Pattern size remains fixed
while rotating, so corners can clip at the cube boundary instead of shrinking.
The old six-face, inward/outward layer sequence has been removed.

The Spiral variation of the combined card uses the identical sweep, rotation, and
18-second Rainbow cycle, but draws tangent quarter-circles with Fibonacci radii
1,1,2,3,5,8,13. Its 21x13 bounding rectangle is centered and uniformly scaled to
fit the starting face. This preserves the arc proportions and gives a clear
comparison against the angular fourfold pattern. Both use shared plane frames
and the core SDF line renderer; zero core radius keeps lines thin, with coverage
blending the moving leader between voxel layers. Both Scaffold and Spiral have an eight-plane trail footprint. The leader leaves an
impression on each integer plane it passes. That impression stays at its
original position and 45-degree-per-plane orientation, fading linearly as the
leader advances. The entry-face image therefore fades once to zero; no delayed
copies subsequently enter from outside the cube. Palette cycling continues
across the material, and strongest whole-hue blending avoids whitening.
At integral head positions the eight impressions include the leader; fractional motion
also blends the head onto its adjacent voxel layer. All impressions reset when
a new sweep begins. Tests check that the entrance geometry stays fixed and its
brightness falls monotonically to zero for both variants on both canvas sizes.
The previous moving-copy model fails this regression, even after its abrupt
entry gate was softened.

Since 2026-12-18 (owner) the Scaffold's corners snap to whole lights in its
square position (`Surfaces::drawScaffold`). Square planes are sharp, with nothing
on neighboring lights; its turning and diagonal lines are anti-aliased, because
they pass through every angle. A fully crisp version was tried the same day and
dropped: it stair-stepped while turning.

The field director prints the look, palette period, tumble rate and frame work
time. The sweep director prints the pattern, chosen face, sweep duration, and
rotation per plane. It has no frame wait of its own (since 2026-12-26).
Actual hardware timing and whether the recursive hierarchy reads clearly from
several sides still need auditioning. Tests cover both canvas sizes, finite
bounded drawing, changing geometry/colors, scale-loop continuity, and the
thin primitive support, eight-plane trail lengths/fading and side-face-only
selection in both sweep variants, alongside the earlier
fractal and playback checks.

## Prime motion studies

These two auditions use full-brightness Rainbow material with an 18-second
color lap; fractional geometry coverage supplies edge smoothing. They share a
frame loop without a wait of its own, duration/Next handling, and existing geometry coverage.
They add no framebuffer or particle pool. Serial prints the actual motion
periods, arm speed, and target timing for each selection.

- **Coprime Weave:** three broad curved strips span X, Y, and Z. Their bend/drift
  cycles now take 2.5, 3.5, and 5.5 seconds (2x original speed). Their local
  deformation repeats after 192.5 seconds; shared tumble continues independently.
  The whole weave rotates about the fixed cube center with the common tumble
  helper at 10/16/6 degrees per second (twice its prior tumble speed). Centerlines and ribbon width vectors rotate
  together. Size stays fixed, allowing tips to clip at the cube faces rather
  than making the object breathe as its orientation changes. Ribbon half-width
  is 22% of the inscribed half-span. Cross-strokes use the shared SDF line
  renderer with strongest whole-color overlap. The 18-second color lap is unchanged.
- **Prime Symmetry:** three-, five-, and seven-arm figures occupy three
  orthogonal planes, rotating over 2.5, 3.5, and 5.5 seconds (4× original arm speed). Curvature varies
  smoothly. Its shared tumble now matches the ribbons at 10/16/6 degrees
  per second. Each figure has a distinct cycling hue region and uses Pinwheel's circumscribed outer radius, half the canvas diagonal, so arms reach and
  clip at the cube faces throughout the tumble. The inner radius is unchanged. The prime counts govern recognizable rotational order.

Visual success and hardware frame rate still require auditioning. Host checks
cover both canvas sizes, drawing bounds, live geometry/color changes, scaffold
one-plane support, and coprime realignment.

Coprime Weave, Prime Symmetry and Pinwheel Arms are grouped in Swirls,
at Pinwheel's original deck location. Descending playback is **Atomic Orbits →
Coprime Weave → Prime Symmetry → Pinwheel Arms → Atom Smasher**. The comparison card uses `comparison=true`, leaving
Pinwheel's original behavior available by default. Comparison mode uses a
3.5-second main spin, the same 10/16/6-degree tumble, an 18-second hue cycle,
and no frame wait of its own. Its material is full-brightness at all radii,
with the same SDF stroke coverage and strongest whole-hue overlap as the other
auditions. Radial dimming, additive Wu accumulation and persistent frame fading
remain in normal mode. Arm-layout transition fades remain in both modes.
`TestDemo::ArmComparison` owns the common comparison timing defaults.

Pendulum Wave was deleted after audition because its sinusoidal motion overlapped
too much with existing sine-wave routines.

Recursive Cube and Wild Mouse now share Wild Mouse's restored Streamers
location; their current motion/render settings are preserved.

## Retained brushes and Hinge Dance (2026-11-29)

The retained ambient material studies are XOR Lattice and Voronoi. The original
Symmetry Fold study has been replaced by the combined Kaleidoscope card.
They remain explicit scene brushes in `TextureStudies`, separate from the
production `ShaderMode` enum and the existing nine Box shader slots. Geometry
is rendered through GeometryEngine, not a private voxel rasterizer in each
animation. Settings expose scale, phase, intensity and evolution controls;
world-to-material coordinates and shared tumble remain in the director.

### XOR Lattice

Eight block labels come from a spatial integer XOR pattern. The label grid
shifts every 0.8 seconds; each shift crossfades for 400 ms and then holds for
400 ms. Rainbow or Party is selected once per invocation with equal probability.
The state pattern is deterministic, with no per-frame random color reassignment.
Only the ordinary deck identification prints; extra startup and performance
logs were removed at the owner's request.

### Voronoi

Eight seed sites wander through the cube. Each voxel belongs to its nearest
site, producing a moving crystalline partition. The accepted standalone card
uses the **original fractured appearance at 1×**: independent sine-coordinate
paths and a narrow nearest-two HSV boundary blend. Each seed owns a fixed
Rainbow color for the whole invocation; no time-based palette scrolling or
sinusoidal brightness modulation is applied. Palette swatches and blended
results are normalized to a maximum RGB channel of 255. Different hues retain
their natural perceptual luminance; total scene light need not stay constant
as differently colored cells change size. Canonical seed ordering/endpoints
avoid hue-route or conversion jumps across two-cell boundaries.

A constant-speed circular-path variant with multi-site RGB blending was tried
at 1× and then 3×. It reduced the fractured character and was rejected as a
standalone card. No current live card selects this smooth source. The retained
Voronoi director selects `fracturedVoronoi=true` explicitly for the retained Voronoi card. Both
Voronoi diagnostic banners and recurring performance prints are disabled.

### Expanding nested shapes (2026-11-30)

The owner's screenshots clarified the desired mechanism: filled shapes nested
inside other shapes, expanding from the center and falling off the edges.
The five rotating outline/fill attempts were removed, not retained as hidden
card choices. One **Kaleidoscope** card now plays between Voronoi and XOR Lattice,
choosing **Hexagon + Star** or **Hexagon + Diamond** with equal probability at entry.
Their orientations are fixed. Neither rotates, breathes inward, or resets a
visible shape back to the center.

Each frame prepares at most six contours, including the offscreen tail. Both
shape families are normalized to the face extent and interleaved at equal
radial intervals of 0.24, advancing 0.8 layers/second. This replaces exponential
spacing, whose broad outermost region could dominate the face with one color.
Neighboring contours are 97 rainbow palette steps apart.
Contours alternate between a regular hexagon and the second geometry: a true
six-point concave star (inner radius 0.50) or a diamond. Each family is
normalized to its face extent before interleaving. Contours are
painted outside-to-inside as filled regions. At a generation boundary, physical
shapes move to the next array slot while retaining radius, family and color
identity; tiny new shapes enter below voxel resolution. Large shapes continue
beyond every face corner before disappearing naturally off the canvas.

The whole face stays lit, including shared edges and corners; no black margin
or dark shape hole is used. Rainbow hues distinguish successive shapes, with a
third hue offset at symmetric crossings. Boundary smoothing blends palette
coordinates, never brightness or complementary RGB toward white. Palette samples
request brightness 255; normal global electrical limits still apply. Slow hue
drift is 4 palette steps/second. No random palette or extra debug stream.

GeometryEngine owns regular/star polygon gauges, contour coverage and a single
outer-surface rasterizer. Each surface voxel is written once. A 1.25-voxel seam
strip blends the neighboring face fields on a common palette-coordinate basis,
so no face erases another's edge and no seam is forced dark. Mapping preserves
isotropic geometry on 10×16 faces; contours grow beyond the longer face edges
as well. The interior stays empty. Existing shapes, shaders and audio routines
are unchanged.

Settings are in `Kaleidoscope::Settings`: layerSpacing, layersPerSecond,
boundaryFeather (1.25 voxels) and colorStepsPerSecond. Tests on both canvases check
strict outward growth, fixed shape gauges, generation handoff, six completely
lit faces including corners, empty interior, mirror symmetry and changing color
fields. Physical visual acceptance remains pending.

### Hinge Dance

Every wall is on whole lights at full brightness. The owner compared it with an
anti-aliased twin on the BurnCube and kept the crisp one (2026-12-20).

One entry-time coin flip selects ordinary-only or folding-enabled for the
whole invocation. When enabled, each wall transition has a 1/4 chance of a
three-stage move: fold the wall in half about its midline, carry it 90 degrees
around the retained cube-edge hinge, then unfold onto an adjacent wall. A new
transition is selected only after unfolding. User exit can interrupt normally.
Materials are retained through all three stages.

All operations use a shared elapsed-time move clock. A half-width 180-degree
fold, a full-wall 90-degree hinge/carry and the 180-degree unfold each take one
normal hinge interval: the half-width outer edge travels the same arc length
through 180 degrees as a full-width wall does through 90. There are no eased
stops or duplicate endpoint frames at stage boundaries. Pacing accounts for
render/show cost, texture time advances by actual elapsed time, and unsigned
clock differences preserve wrap behavior.

Crisp ordinary hinges use `GeometryEngine::drawHingedWall`, and crisp folds
follow its rule in `Planes::drawCrispFold`. It reproduces the original
integer-rounded full-material voxel writes. The interim fractional panel
renderer changed per-LED brightness unintentionally and was removed from the
ordinary path. Every Smooth wall uses `foldedWallFrames` and `drawPlanePatch`
coverage rendering in GeometryEngine, with no extra thickness since 2026-12-18
(owner): a wall lying on a layer lights only that layer. Overlapping halves share physical LEDs
rather than adding brightness; the visible emitting area shrinks when folded.
Global brightness and other plane effects remain unchanged.

### Placement, removals and verification

There are 88 ambient concepts, 78 enabled. Descending playback starts with Box and the normal Shapes group, followed by Shape Morph. Vapor Burst / Reform is complete and plays after PS Impact in the Explosions group (Atom Smasher → Fireworks → PS Impact → Vapor Burst / Reform). In the Boxes group the order is
**Flying Box → Voronoi → Kaleidoscope → XOR Lattice → Moving Boxes → Rolling Ball**. Hinge Dance is in its normal Planes
position. Fibonacci Scaffold's residual trail is now eight planes, matching
Spiral; both keep the existing motion and timing.

Rejected morph, field-line, Hilbert, flock, 4D slice, Truchet, SmoothLife,
ridged-vein, isoslice, spiral-sheet, standalone origami and release-waterfall
trials are removed. Original PS Waterfall remains unchanged. Anamorphic text
and wrapped emblem auditions were removed together with their projection code
and dedicated tests; Letters.cpp/.h and Icons.cpp/.h exactly match the preceding
checkpoint. The owner skipped A10 overlap blending. No proposal remains untried.

Sanitized host checks exercise both supported canvases: stable/full-value seed
colors, XOR crossfades, continuous blends and preserved analytic motion,
1,512 wall poses per canvas, legacy ordinary-hinge brightness/footprints,
equal-duration moves, render-load compensation, responsive exit and clock wrap.
The fractal harness's TextureState stand-in now provides `getColor`, fixing the
compile failure introduced when shared geometry began using that existing API.
Firmware builds establish compilation, not physical aesthetic acceptance.


## Isolated audio ideas branch — historical integration

The original sandbox added Enso Hoops, Ensemble Sheets and Beat Architecture.
Those audio auditions have all been retired. The surviving non-audio rings were
accepted as **Floating Rings** and moved into Streamers.h and ambient playback
on 2026-12-03. The shared audio pipeline was not changed by this promotion.
See [the historical ensemble notes](ideas/AUDIO_ENSEMBLES.md) for the earlier
proposals and audition history; the active deck tables above describe playback.

### Reflection branch follow-up, 2026-11-30

The owner's explicit request supersedes the earlier Symmetry Fold quarantine:
reflection is back as two filled, outward-expanding nested-shape auditions. Audio
ensemble cards and audio data processing are unchanged. See the reflection
section above. The owner authorized integrating this non-audio follow-up into
main on 2026-11-30. It is now on main; no flash or push was performed.

### Tetrahedron expansion treatments (2026-12-03)

The classic **Tetrahedron** card now chooses one of three expansion treatments
with equal probability at the start of each expand/contract visit:

1. Original tetrahedron expansion/contraction.
2. Merkaba-like Companions: center expands, pauses at full size, then holds while
   four regular corner tetrahedra grow and retract; the center then contracts.
3. Alternating four/eight corner fill: center expands/contracts completely, then
   four corner pyramids expand/retract; the next inverted center cycle is followed
   by eight corner pyramids, repeating four/eight on successive center cycles.

The center and companions share the selected texture, shader and palette. Both
added treatments alternate orientation and use the classic 3 × moveMs hold
(normally 150 ms); there are no white flashes. All three honor the deck's normal
filled/wireframe selection. In wireframe mode the corner pyramids use the same
core two-face coverage rule as the classic tetrahedron, retaining individual
pyramid edges without painting face interiors or adding RGB at overlaps.
Since 2026-12-18 (owner) every wireframe in these three treatments is crisp
instead: one light thick at full brightness (`Shapes::drawCrispEdges`). Nothing
here turns, so all edges are cube-edge or exact 45 degree lines. The soft rule
added a half-bright copy beside each growing edge, and newborn companions
flashed as blobs of up to 20 lights. Filled versions, the only ones
that tumble, stay soft.
Tumbling is unchanged. The standalone Companions, four-only Gap Fill and eight-
corner audition cards and their dispatch wrappers have been removed. The four-
only Gap Fill sequence is not a fourth random option. Tests exercise all three
choices in both render modes, sequence timing and exact corner-pyramid geometry.

### Floating Rings — finished (2026-12-03)

Formerly Enso Non-Audio, now a finished ambient routine in Streamers.h. It plays
immediately after Hula and before Pipes in descending playback. Three circular
toruses retain equal major radii and near-face size while rotating and wandering
continuously; their related rainbow colors evolve gently. There are no holds,
RGB arrival celebrations, radius changes or audio inputs. The final visual
behavior is preserved during the move; the director now uses the ambient
duration/Next lifecycle. Its old audio card, AudioEnsembles.cpp, unused
AudioEnsembleMotion.h and obsolete audio-only test were removed. The new
floating_rings_test.py exercises actual core rendering, five-minute geometric
bounds, ambient duration and early exit on both supported canvases.

### Retired volumetric kaleidoscope auditions (2026-12-03)

Crystal Frames and Mirror Tunnels were auditioned both as open geometry and
continuously filled volumes with brightness contrast. Both were removed after
physical audition: illuminating the dense interior did not provide enough visual
value. Their deck entries, implementation, exclusive geometry helpers and
experimental background-coverage option were removed. The original face-based
Kaleidoscope remains between Voronoi and XOR Lattice, unchanged.

### Shape Morph — complete (2026-12-03)

Replaces the initial Growing Crystal experiment. Five full-size forms: cube
(regular hexahedron), beveled cube, octahedron, hourglass and mirrored
hemispheres. Start by growing the cube from nothing over two seconds; at entry and each arrival draw uniformly from
the other four forms, once per transition. No fixed sequence or return path.
Each arrival holds for half a second, then morphs for two seconds to its target.
Hold/shape-name debug output has been removed. Initial cube is held.

All forms share the same center, fixed Z orientation and full available axis
extents, including on the cuboid. They are filled solids; no tumble or scale
breathing. GeometryEngine owns the interpolated fields. Hourglass uses the
existing primitive's 70% linear / 30% square-root taper, and hemispheres follow
the existing top/bottom sphere-center convention, with their tips inward and
flat caps on the top/bottom. Existing standalone shape rendering is unchanged.
The existing volume rasterizer supplies edge antialiasing (0.65 voxel); there is
no illuminated background or additive overlap. Each reached form selects a stationary material using
PaletteUtils::getRandomStaticTexturePlan(): 33% vibrant solid, 67% static spatial
gradient, through getSmartPalette with the full centralized pool and dark
palettes excluded. TextureState::getColor supplies the existing shader; there
is no texture advancement, moving noise or color cycle. The current and next stationary materials crossfade with smooth easing
between 25% and 75% geometric morph progress. Arrival promotes the already
visible target material without a jump; the new next material is selected for
the following morph. Holds keep their material fixed. Startup grows the initial
cube from zero scale using its initial material, before the first hold. Palette/shader choices use the standard color log. Only boundary
coverage and the global output limit scale brightness. No audio, allocations or framebuffers. Accepted complete; plays immediately after the Shapes group. Tests check landmark geometry, exact holds,
all 20 directed transitions, uniform no-repeat selection, stable cyan and bounded rendering on both canvases.

### Vapor Burst / Reform — complete (2026-12-05)

Promoted into the Explosions group, immediately after PS Impact in descending
playback, near Fireworks and Atom Smasher. Vapor Flow and the original Scatter /
Reform were removed from the deck and implementation. The rejected continuous
gas, grouped-root and flow-field trials are not retained as active alternatives.

The sculpture breaks into 170 independent fireworks-style spherical launches.
Each spark gets its own direction and speed (1.1–2 shortest-canvas spans/s), with
an outward bias from its initial position. Shared ParticleEngine integration,
drag, gravity and boundary resolution govern travel. Gravity is 0.7 shortest
spans/s²; velocity retention is 75% per second. Gathering into the next shape
starts after 42% of the 2.4-second transition, with exact smooth settling after
72%, then a 0.6-second stationary hold. Each spark keeps its material rainbow
color. PaletteUtils::fullValue normalizes source colors to peak RGB 255; there
is no density dimming. Fractional Wu coverage remains.

Targets and material coordinates use GeometryEngine::StirredMaterialField,
with no private voxel renderer. GeometryEngine::drawWuVoxel has an optional
brightest-color overlap policy for these sparks; its additive default remains
unchanged for existing callers. Coverage is distributed among neighboring LEDs,
avoiding the earlier eight-neighbor full-brightness particle cores.

The final particle layout removes unused fade and root state: 170 sparks plus
target positions occupy 6,800 of the existing 8,192 scratch bytes, checked at
compile time, without heap allocation or a full image cache. Particle count,
motion, timing and brightness remain as auditioned. Unused flow/cached-density
trial code was removed. Both-canvas host tests cover minute-long burst cycles,
independent velocities, stable full-value colors, bounds, exact holds, smooth
reassembly, actual Wu drawing and arena guard bytes. They also verify fractional
coverage and the unchanged additive default.

### Spring Sculpture retained, disabled (2026-12-05)

The owner ended the spring audition. Only the original single-spring code and
its disabled deck card remain. Independent two-/three-spring cards and the
synchronized pair, including its route-specific implementation, were removed.
The retained spring uses distant random wall destinations alternating with
floor/ceiling, one compression per landing, equal wire-length rainbow regions
and GeometryEngine coil rendering. Existing single-spring regression coverage
is retained so the disabled card can be revisited safely.
