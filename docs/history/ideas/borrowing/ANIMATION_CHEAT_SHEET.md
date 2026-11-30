# Animation cheat sheet (for the animation AI)

Written 2026-11-28 by the Claude session that owns audio and the borrowing
research. It is addressed to the **AI that builds and tunes non-audio
animations** together with the owner. Everything you need is here. The
evidence behind each idea is in [UNIFIED_PLAN.md](UNIFIED_PLAN.md) and the
follow-ups, but you shouldn't need them.

At the end, the audio session **audits your code against this sheet**. So treat
each "Done when" list as the contract. If you and the owner change a spec, write
the change into this file's **Change log** at the bottom, so the audit checks
the agreed version.

---

## 1. How to work through this list with the owner

1. **Go through the items one at a time with the owner.** For each one:
   - summarise it in two or three sentences;
   - give **your own proposal** for what to build, including any change you'd
     make to the spec below and why;
   - let the owner **veto** it, keep it, or change it.

   Record the outcome in the change log.
2. **Bulk-build the kept items** as a batch. Each one is a **trial card** placed
   next to the named neighbour in the ambient deck.
3. **Tune them with the owner on the physical cube**, then keep or drop each
   card. Update `docs/ANIMATIONS.md` and `docs/STATE.md` ("Auditions and
   unfinished work") as you go.

## 2. Ground rules

### 2.1 The audio boundary (no collisions)

Audio animations belong to the audio session. Do not touch:

- `render-board/src/Audio.cpp`, `Audio.h`, `AudioShapes.cpp`,
  `TestDemoAudio.cpp`, `AudioFrame.h`, `AudioFrameClock.h`, `MidrangeBoost.h`,
  `BpmRenderer.h`
- anything in `command-board/`, `shared/SharedProtocol.h`,
  `tools/audio_replay/`, and the audio tests in `tests/`

Also:

- Your routines **must not read audio data** (`AudioFrame`, `RemoteInputs::audio`).
- If an item below would also make a good audio card, build the ambient version
  only. The audio session adds the audio version later as a separate card.
- **Expose motion inputs.** Each new routine and Box brush must take its time,
  speed, zoom/scale, rotation and palette offset as inputs (a small parameter
  struct), not read `millis()` deep inside. The audio session will later drive
  the same routines from music. This one rule prevents rewrites.

### 2.2 Shared engines

- Changes to `GeometryEngine.h`, `TextureEngine.h`, `ParticleEngine.h`,
  `CubeCore.*` or `TestDemo.cpp` playback logic must be **additive or opt-in**.
  Existing routines, audio ones included, must render the same as before.
- Say so to the owner before merging any such change.
- Adding entries to the ambient deck tables in `TestDemo.cpp` is fine.

### 2.3 Every routine must

- **Never look dead:** no fully dark cube for more than about 1 second.
- **Use the palette system** ([PALETTES.md](../architecture/PALETTES.md)), not
  hard-coded colours, unless the spec says otherwise.
- **Keep major forms three or more voxels wide**, and the gaps between them.
  Fine detail does not read at 16. Lines, trails, flock points and particle
  heads may be one voxel thin if the overall arrangement reads.
- **Run on both canvases:** 16x16x16 (desktop default) and 10x10x16
  (`TARGET_2026_CUBOID` in `CubeCore.h`). Size everything from the canvas
  constants, never a literal 16.
- **Stay within budget:**
  - ~60 Hz is the show **cap, not a target**. Stateless fields render at
    **25 Hz or better on 16³** without hurting LED output timing (Fractal
    Cavern's accepted 40 ms is the precedent). Simulations may step slower
    than the render rate if motion looks continuous. Fail only below 25 Hz or
    on visible stutter;
  - no heap growth while running (fixed pools, per
    [GRAPHICS.md](../architecture/GRAPHICS.md));
  - report CPU time, output time, and persistent and scratch memory, as well
    as the static RAM change.
- **No sustained clipping that whitens colours or loses their hue.** Fully
  bright saturated palette colours, antialiasing, trails and deliberate fades
  are fine; don't dim lit voxels to meet a quota. (The owner's "under ~10%"
  rule is about audio elements pegged at maximum over *time*; it does not
  apply here.)
- **Motion inputs** (see 2.1) also include an **intensity gain** 0-1.
  Stateful effects may expose `advance(dt, controls)`, `render(inputs)` and
  named triggers instead of an absolute time.
- **Fill the volume:** favour participation near the faces; oversized parts
  may clip rather than shrink. On the cuboid each effect may clip or use an
  axis-specific layout, keeping physical distances consistent.

### 2.4 Licences

| Source | Licence | What you may do |
|---|---|---|
| Cube Light (`organisciak/cube-light` @ `d813f07`) | MIT | Adapt code; keep a one-line MIT attribution comment in the file |
| Voxelite `voxelite-td` (`d25b552`) | MIT | Adapt code with attribution |
| Apotheneum (`c7a0e88`) | PolyForm Noncommercial | **Ideas only.** Read it, then write fresh code |
| hex-wall | CC BY-NC-SA | **Ideas only** |
| Pixelblaze pattern library | "for use with Pixelblaze" | **Ideas only** |
| ISF files | Per file | Check the file's credit; otherwise ideas only |
| Synesthesia | Proprietary | **Ideas only.** Never copy its shader code |

Links are pinned to the commits above.

### 2.5 Checks before handing back

- `tests/check.sh` passes.
- The render regression test passes, or every change it flags is explained.
- Watch each new card in `tools/render_replay` where possible, then on the
  physical cube with the owner.

---

## 3. The items (non-audio)

Each item lists:
- **Look**: what you should see.
- **Source**: where the idea comes from, and whether code may be adapted.
- **Why it earns an audition**: how it differs from what Cubina already has.
- **Build**: the spec.
- **Neighbour**: the existing card it sits next to.
- **Done when**: the audit contract.

### A1. 4D Slice

- **Look:** a glowing shell that keeps turning into different solids (cube,
  prisms, octahedron-like shapes and morphs between them). It is the 3D
  cross-section of a tesseract (4D cube) rotating through the fourth dimension.
- **Source:** idea from Synesthesia's "Beats in 4D" and the marketplace scene
  "Hypercubism" (ideas only). The maths is standard. No code to copy.
- **Why it earns an audition:**
  - nothing in Cubina changes topology like this;
  - a real volume shows it better than any screen;
  - Merkaba is the nearest card, and it is a rigid shape.
- **Build:**
  - For each voxel, form a 4D point `(x, y, z, w0)` centred on the canvas, where
    `w0` is a slice position that slowly oscillates.
  - Apply a 4D rotation in the **XW, YW and ZW planes**, each angle advancing at
    a different slow rate.
  - Light the voxel if it lies within about 0.8 voxel of the **surface** of a
    hypercube of half-size about 0.42 x canvas: `abs(max(|p_i|) - r) < t`.
  - Antialias by distance.
  - Colour by the rotated w coordinate, so the "4D depth" reads as hue
    (emerging and receding parts differ), plus a shared palette offset. No
    unrelated texture on top.
  - **Variant:** wireframe, showing the **edges of the actual 3D section**
    (not the tesseract's 32 edges projected).
  - The section of a convex tesseract stays convex: no holes or splits. The
    attraction is the changing silhouette and facets.
- **Neighbour:** Merkaba.
- **Done when:**
  - the silhouette or facet count visibly changes at least once every 10 s
    (for example cube to hexagonal or triangular-prism section);
  - it never collapses to nothing (keep `w0` inside the solid's range);
  - both solid-shell and wireframe variants exist;
  - all rotation rates and `w0` are inputs;
  - it renders at 25 Hz or better on 16³ (section 2.3).

### A2. Field Lines

- **Look:** two or three glowing "poles" drifting through the cube, with 12-20
  curved light lines tracing the field between them, like iron filings in 3D.
- **Source:** idea from Synesthesia's "Magnetismic" (ideas only). The physics is
  standard.
- **Why it earns an audition:** curves that bend continuously as the poles move.
  Atomic Orbits has fixed ellipses, and Chunchun follows a set path.
- **Build:**
  - The poles are **at least three** charges (two of one sign and one of the
    other, or 2 + 2) moving on slow Lissajous paths inside the cube, so lines
    can switch which pole they end on.
  - Seed lines evenly on a small sphere around each positive pole.
  - Integrate the field direction (sum of `q * r / |r|^3`) in steps of about 0.5
    voxel, up to about 60 steps, or until a line reaches a negative pole or
    leaves the cube.
  - Draw the lines with the existing antialiased line drawing. The poles are
    small bright spheres.
  - Colour by line index across a palette.
  - Optional: a dim travelling pulse along each line.
- **Neighbour:** Atomic Orbits.
- **Done when:**
  - lines visibly bend as the poles move, and within 30 s at least one line
    visibly switches endpoint (or leaves the cube and returns);
  - no line is drawn through a pole;
  - the line count and step limit are inputs;
  - per-frame cost is measured and reported.

### A3. Truchet Maze

- **Look:** endless glowing pipes that wind through the whole cube and reroute
  when a tile turns.
- **Source:** idea from the ISF "Truchet Tile" shader, which is 2D. Check that
  file's credit before copying anything; writing it fresh is simplest.
  [Link](https://github.com/Vidvox/ISF-Files/blob/395072d48b3ce7351ccb20a5fda54470591324df/ISF/Truchet%20Tile.fs)
- **Why it earns an audition:**
  - a new texture family;
  - crisp at 16 voxels;
  - Pipes is straight vertical pipes only.
- **Build:**
  - Divide the canvas into cells of 4x4x4. On 16³ that makes 4x4x4 cells. On
    the cuboid, clip the partial edge cells.
  - Each cell holds the **3D Truchet tile**: three quarter-circle tubes, each
    joining the midpoints of two adjacent faces, so all six faces are used.
  - Give each cell one of the tile's orientations at random. The tubes then
    join across cells into continuous pipes.
  - Tube radius about 0.7-0.9 voxel, drawn by distance to the arc.
  - Every 2-4 s, one random cell **rotates 90°**, animated over about 0.5 s, so
    the paths reroute.
  - Colour flows **coherently along whole connected pipes** by arc-length
    phase, recomputed after each reroute (a turning tile may break the flow
    briefly). Fallback if tracing is too costly: per-tile flow with matching
    direction across faces; tell the owner.
- **Neighbour:** Pipes.
- **Done when:**
  - tubes are continuous across cell borders (no gaps when unrotated);
  - the rotation is animated, not a snap;
  - the cell size is an input;
  - it renders correctly on the cuboid.

### A4. Hilbert Tracer

- **Look:** a dim, faintly lit 3D path that fills the cube in an orderly
  zig-zag, with bright pulses racing along it and leaving fading tails.
- **Source:** Apotheneum `HilbertTracer.java`, which is 2D on the walls (ideas
  only).
  [Link](https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/drmrrdmr/HilbertTracer.java)
- **Why it earns an audition:**
  - one continuous space-filling path;
  - Recursive Cube uses mirrored closed walks, a different structure.
- **Build:**
  - Use a **3D Hilbert curve of order 2**: 64 points.
  - On 16³, space the points 5 voxels apart. That spans 0-15 exactly.
  - On the cuboid, use spacing 3 on X and Y and 5 on Z.
  - Draw the path dimly (about 10-20%, a deliberate exception to full
    brightness), with a pulses-only toggle for comparison. Run 3-5 pulses
    along it at different speeds, each with a tail of about 10 voxels that
    decays. Pulses **bounce** at the endpoints; never wrap or teleport.
  - Each pulse takes a palette colour.
  - Optional: occasionally switch to order 1 (8 points) for a coarse phase.
- **Neighbour:** Recursive Cube.
- **Done when:**
  - the path is the true Hilbert ordering, checked by a unit test that every
    step moves exactly one grid step;
  - the pulses never stall;
  - the cuboid spacing works.

### A5. Murmuration

- **Look:** a flock of 40-60 points wheeling through the cube, coloured by
  heading, so turns ripple through the colours. Now and then a "hawk" dives
  through and the flock bursts apart, then re-forms.
- **Source:** ideas from hex-wall `pat_murmuration.cpp` (NC-SA) and Apotheneum
  `Boids.java` (NC). Ideas only from both.
- **Why it earns an audition:** emergent group motion. Chunchun follows a set
  path; it is not a flock.
- **Build:**
  - Standard boids: separation, alignment and cohesion, with soft steering away
    from the walls and a speed clamp.
  - The hawk is a bright point that enters every 20-40 s on a random path. Birds
    within a radius flee.
  - Each bird is drawn as a small glow with a 2-3 step trail.
  - The colour comes from horizontal heading (azimuth), so aligned neighbours
    share a colour and a turn spreads as a colour wave. Do not dim by pitch.
  - Baseline is a **coherent flock**; its overall shape changes and turns
    ripple across it. The hawk causes an unmistakable scatter and re-form.
  - Scale the population by density; 40-60 is the 16³ figure.
- **Neighbour:** Chunchun (Serp).
- **Done when:**
  - the flock never collapses to one point or leaves the cube;
  - the hawk visibly scatters it;
  - the bird count is an input;
  - it uses a fixed pool.
  - The audio session may later add "hawk on strong hits". Leave a function the
    audio side can call to trigger the hawk.

### A6. 3D SmoothLife

- **Look:** soft blobs and ribbons that grow, split and dissolve, like living
  tissue. It is the continuous version of the Game of Life, in 3D.
- **Source:** idea from Synesthesia's "Gaussian SmoothLife", which credits
  Stephan Rafler's SmoothLife (ideas only). The algorithm is published.
- **Why it earns an audition:**
  - lifelike growth;
  - Lava Lamp blobs only drift, and nothing in Cubina is born or dies.
- **Build:**
  - Use a float field over the canvas.
  - Each step, compute an "inner" and "outer" fullness with **separable blurs**:
    a Gaussian or box blur along X, then Y, then Z, with an inner radius of
    about 1.5 and an outer radius of about 4.5. Avoid a full 3D convolution.
  - Apply birth and survival intervals, starting from Rafler's 2D values
    (birth about 0.278-0.365, survival about 0.267-0.445) and retuning for
    3D. It is a measured adaptation, not exact SmoothLife.
  - Memory: quantized state (8 or 16 bits) at full resolution with a fixed,
    separately budgeted static workspace, reported. Priority: smooth evolving
    density, then spatial detail, then rule fidelity. Reduced resolution only
    if the memory report forces it.
  - Render the density through the palette, with a soft threshold.
  - **Never dead:** if the total density drops below a floor, or stops changing
    for about 5 s, drop in a few random seeds.
- **Neighbour:** Lava Lamp.
- **Done when:**
  - it shows growth and dissolution within a minute; splitting is the target,
    and if it doesn't appear, that is reported;
  - the reseed guard works (test it by starting empty);
  - all rule intervals are inputs;
  - simulation time per step is reported, and the simulation may run below the
    render rate.

### A7. Box brush pack (six additions)

- **Look:** new full-volume textures in the existing **Box** rotation.
- **Sources** (all ideas only unless noted):
  - Pixelblaze "Coral Plasma" (ridged noise);
  - Pixelblaze "xorcery" (XOR lattice);
  - Synesthesia "Transparent Isoslices";
  - Synesthesia "Voronoi Geode";
  - the spiral from the Apotheneum film;
  - mirror symmetry (Synesthesia kaleidoscope scenes).
- **Why they earn auditions:** each gives a new kind of texture. Cubina's brushes
  are mostly soft noise and gradients.
- **Build:** add each brush as a **Box-only audition slot** in `Shapes.h` /
  `TextureEngine.h`. Leave the random shape and audio material pools and the
  original nine slots unchanged; a brush becomes broadly available only after
  the owner accepts it.
  Each takes the parameter struct from 2.1 (time, zoom, rotation, palette
  offset).
  1. **Ridged veins:**
     - compute `v = (1 - |noise3(p)|)^2` in a slowly tumbling frame;
     - light only where `v` is above a threshold, so you get thin bright
       crumpled walls, not clouds. If they read like Noise Field, offer a
       filament option: the intersection of two noise fields' near-zero sets.
  2. **XOR lattice:**
     - use integer coordinates plus slow offsets;
     - compute `value = (x ^ y ^ z)` masked to a few bits, which gives nested
       self-similar blocks;
     - map the value through the palette;
     - animate by shifting the offsets in integer steps, intentionally digital,
       with a short crossfade (about 100 ms) so steps don't flicker.
  3. **Isoslices:**
     - take a 3D noise field `f`;
     - light voxels where `fract(f * k + t)` is less than a width, which gives
       stacked contour shells;
     - the shells drift as `t` moves.
  4. **Voronoi cells:**
     - 6-10 seeds drifting through the cube;
     - colour each voxel by its nearest seed;
     - make it brighter where the nearest two distances are within about one
       voxel, so the cell walls glow; interiors start dim but coloured (about
       15-25%), with a "filled" toggle.
  5. **Spiral sheet:**
     - light voxels where `angle(x, y) - k * radius - w * t`, taken mod 2π, is
       near zero;
     - twist slowly along Z;
     - use a wide arm, at least three voxels.
  6. **Symmetry Fold (an option, not a brush):** mirror the coordinates around
     the centre (octant fold, or full cube symmetry) before sampling **any**
     brush. Off by default; offered as one extra Box slot that picks a brush at
     random and folds it.
- **Neighbour:** Box itself. Each brush is an extra entry in its rotation.
- **Done when:**
  - all six exist and are reachable by Next;
  - each reads at 16³, with features three or more voxels wide;
  - none reads time directly;
  - the existing nine brushes are unchanged.

### A8. Origami fold (variant of Hinge Dance)

- **Look:** a striped sheet creases along a line and folds over, revealing a new
  colour and a new stripe direction on the other side. Then it folds again.
- **Source:** Apotheneum `piemonte/Origami.java`, where folds are triggered by
  hits (ideas only).
  [Link](https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/piemonte/Origami.java#L28)
- **Why it earns an audition:** each fold reveals a different surface. Hinge
  Dance swings planes but never reveals anything new.
- **Build:**
  - Start from a flat sheet with stripes.
  - Every 2.5-4 s, choose a crease line across it. The part on one side rotates
    180° about the crease over about 1.5 s, eased.
  - The back face has the next palette colour, with stripes at 90°.
  - At most two folds are in motion at once.
  - An art-directed, cumulative sequence of **3-4 controlled folds**, keeping
    the crease geometry; no arbitrary creases and no collision physics. The
    sequence is chosen to avoid obvious penetration.
  - Reset to a flat sheet after 3-4 folds.
  - Reuse Hinge Dance's plane rendering.
- **Neighbour:** Hinge Dance.
- **Done when:**
  - each fold reveals a different colour and stripe direction;
  - nothing intersects visibly wrongly mid-fold;
  - the fold period is an input;
  - Hinge Dance itself is unchanged.

### A9. PS Waterfall: release-time streaks (improvement)

- **Look:** falling water streaks that stretch longer as they speed up, like
  real water.
- **Source:** Apotheneum `doved/patterns/Waterfall.java` (ideas only). The idea
  is a single formula.
  [Link](https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/doved/patterns/Waterfall.java)
- **Why:** an existing card looks better at almost no cost.
- **Build:**
  - For each voxel at fall distance `h` below the source, sample the
    brightness noise at **release time** `t - sqrt(2h / g)` instead of `t`.
  - Streaks then stretch with no per-drop state. Only splash particles keep
    state.
  - Offer it as a trial card next to the current PS Waterfall. It is a
    procedural fall renderer; reuse the floor-splash physics where it fits.
    Existing droplet controls need not keep their meaning in the trial.
  - Keep the four-face framing, Ocean palette and source footprint, so the
    only obvious difference is streak stretching.
- **Neighbour:** PS Waterfall.
- **Done when:**
  - the streaks visibly lengthen toward the bottom;
  - the original card is kept unchanged until the owner chooses.

### A10. Saturation-limit blend (engine improvement)

- **Look:** where coloured objects overlap, the colours mix instead of turning
  white.
- **Source:** Voxelite `vox_elize`, MIT; code may be adapted with attribution.
  [Link](https://github.com/tybotlabs/voxelite-td/blob/d25b5522892b7cd657c4b4188ef024d3f36360d0/vox_elize/help.md)
- **Build:**
  - Add an **opt-in** blend helper. The limited quantity is the **summed
    contribution weight** (Voxelite's combined alpha), not RGB:
    `out = Σ(cᵢ·wᵢ) / max(1, Σwᵢ / L)`, then an ordinary clamp. L is an
    input; start at 1. Examples with w = 1: red + blue gives (128, 0, 128) at
    L = 1 and (255, 0, 255) at L = 2; red + green + blue gives (85, 85, 85) at
    L = 1.
  - Neutral results from balanced mixes are legitimate. The target is
    whitening caused by clipping (red + orange + yellow clipping toward
    white). It does not replace strongest-hue selection.
  - Apply it to **one non-audio** routine with heavy overlap (Moving Boxes or
    Flying Box) as a trial card.
  - Do not switch it on globally. Audio routines will adopt it later through
    the audio session.
- **Done when:**
  - the helper is opt-in;
  - the trial shows fewer white overlaps;
  - every other routine is unchanged.

### A11. Anamorphic Text

- **Look:** a cloud of scattered voxels that, from one spot, suddenly line up
  into readable letters. Walk away and the word dissolves.
- **Source:** idea from the TouchDesigner community component `td-volumetric`
  (no licence; ideas only).
  [Link](https://github.com/fughilli/td-volumetric/tree/f2bb4d3f1f214f3201bb3e36bf5ffefe27b618b3)
- **Why it earns an audition:**
  - a truly volumetric trick;
  - the text cards are flat marquees;
  - pairs with the planned message page.
- **Build:**
  - Choose an eye point outside the cube: in front of one face, at about 2-3
    cube widths.
  - Render the word with `Letters.cpp`'s font into a 2D image in the eye's view
    plane.
  - For each lit pixel, cast a ray from the eye and place one or two voxels at
    random depths along it inside the cube.
  - From the eye, the letters read. From anywhere else they look scattered.
  - **Animation:** scatter (an off-ray cloud), converge (interpolate to the
    reading positions), hold (depth motion along the rays, which keeps the
    word readable), then switch the eye to another face.
  - Font, word length, eye distance and voxels per pixel may all change.
  - Take the text as a parameter, ready for guest messages.
- **Neighbour:** Text: Cubina.
- **Done when:**
  - first gate: a 2-3 letter word (or large glyphs) is readable in
    `render_replay` from the eye point on 16³; five letters is the goal, and
    the usable length is then established per canvas. The idea fails only if
    no short word reads under any allowed setting;
  - the text is a parameter;
  - it works on the cuboid.

### A12. Emblem faces

- **Look:** a small picture (an emblem) on the cube's faces, slowly rotating
  around the cube.
- **Source:** Cube Light `pat_image3d.cpp`, MIT; code may be adapted.
  [Link](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_image3d.cpp)
- **Why it earns an audition:**
  - real images instead of the current icon set;
  - the groundwork for message-page pictures.
- **Build:**
  - Use one original emblem at face resolution (ask the owner for one; a Cubina
    mark is the default).
  - Show it on the four side faces as a coherent wrap (as Cube Light does),
    optionally extruded one or two voxels deep. Upright on every side, and
    each face reads correctly from outside (corrected, not mirrored).
  - Optionally scroll slowly around the ring. No planes rotate through the
    cube.
  - Store images as small palette-indexed arrays in flash.
- **Neighbour:** Icons CW.
- **Done when:**
  - the image reads on 16³ and on the cuboid's 10-wide faces (scaled, not
    cropped);
  - adding a new image needs only one new data array.

---

## 4. For reference only: audio animations (owned by the audio session)

**Do not build these.** They are listed so you can see the whole picture, and
so you know which ideas are taken:

- Music drive for Box and Fractal Cavern
- Storm with rain pool
- Music Sheet and Pond
- Grain Crest
- Build and Drop / Fuses
- Knockout
- Singing Cube
- Crystal
- Morph
- Beat Builder
- Volumetric spectrogram
- Rail Ride
- Beat Mouse
- Freqwave variants (Shatter Shell, Slow-center Slabs)
- Audio hooks for your A5 hawk and A7 brushes

Scene **transitions** affect all playback, so they wait for the later
management stage. Don't build them now.

## 5. What the audit will check

For every kept item:

- its "Done when" list;
- the ground rules in section 2, including the audio boundary (I will check the
  diff for audio files and audio reads);
- licence handling (MIT attribution present; no copied code from ideas-only
  sources);
- both canvases;
- reported frame cost and static RAM change.

## Change log

Record owner decisions here: kept, vetoed or changed, with the date and the
new spec if it changed.

| Date | Item | Decision | Spec change |
|---|---|---|---|
| 2026-11-28 | All (2.3, A1-A12) | Owner accepted the author's answers to the animation session's intent questions | Applied as written in [ANIMATION_INTENT_ANSWERS.md](ANIMATION_INTENT_ANSWERS.md): pegged rule replaced by no-clipping rule; thin strokes allowed; 25 Hz floor; intensity input; face participation; A1 facets not topology, section edges; A2 three+ poles; A3 connected flow; A4 bounce, dim scaffold; A5 coherent flock, azimuth hue; A6 adaptation and memory; A7 Box-only slots and brush details; A8 3-4 folds; A9 procedural trial; A10 formula; A11 converge and first gate; A12 four-face wrap. Items themselves not yet kept or vetoed. |

### Audition decisions, 2026-11-28

- A2 Field Lines: related to existing arm effects; keep at the head for now.
- A4 Hilbert: both cards rejected; remove. Carry its persistent dim structure
  treatment into a separate Recursive Rectangles audition instead.
- A5 Murmuration: rejected as a single blob; Chunchun covers flock territory.
- Next batch authorized: A1 4D Slice (shell and edges), A3 Truchet Maze, and A6
  SmoothLife 3D. All remain auditions, not accepted permanent cards.

Later audition update: A2 Field Lines and the dim Recursive Outline experiment
were removed. Original Recursive Cube remains. A1/A3/A6 remain for discussion;
no motion/rule retuning is implied by this cleanup.

Further audition update: remove the standalone A1 Edges card, retain A1 Shell
unchanged. A3 now auditions larger cells, faster tile rearrangement and bright
traveling packets on dim pipes. A6 now auditions slowly varying growth conditions
and gradual localized renewal instead of hard whole-field resets. These are
explicit artistic changes for visibility, not unmodified source algorithms.

### 2026-11-29 batch

A1/A3/A6 rejected and removed after audition. New owner request: a wandering,
progressively rainbow-colored shape occupying about one-third volume while
morphing. Next three authorized items are A7 (all six Box-only brush treatments),
A8 (controlled Origami folds), A9 (release-time Waterfall trial, original retained).
All are implemented for audition, not accepted. Remaining: A10/A11/A12.

### Later 2026-11-29 review

Remove Ridged Veins, Isoslices, Spiral Sheet, Origami and Release Waterfall.
Retain XOR with 400 ms fades; Voronoi without brightness weighting; Symmetry Fold
adjacent to Prime Symmetry, mostly Rainbow (4/5; Party 1/5). Fold sources are only
retained XOR/Voronoi. Replace the wandering morph with eight fixed-octant morphs
and uniform whole-shape rainbow cycling. Add a 1/3 half-wall fold/carry/unfold
option to Hinge Dance, retaining its corner hinge and normal 2/3 hinge behavior.
Original Waterfall returns to Flows. All retained new concepts remain auditions.

Octant Morphs subsequently rejected and removed. Explain XOR palette changes,
Voronoi's palette-driven apparent dimming, and inconsistent fold/carry timing
before further modifications to those effects.

Follow-up authorized: XOR selects Rainbow/Party equally. Voronoi uses stable
full-value seed colors and no palette scrolling. Hinge and fold paths share a
constant elapsed-time angular rate and core AA renderer; 180 degrees takes
twice 90 degrees, without intermediate ease-to-stop pauses. Hardware review next.

Next review: keep XOR unchanged (owner likes it). Voronoi is fixed Rainbow;
audition a narrow full-value hue blend at boundaries. Make each 180-degree
half-wall fold/unfold take the same time as a full-wall 90-degree hinge, matching
outer-edge travel speed. Restore original ordinary-hinge voxel brightness: the
AA renderer had unintentionally altered its per-LED values. Fold AA remains.
