# Commercial software audit: Synesthesia, TouchDesigner, Ableton, Voxelite videos

Researched 2026-11-26 for this thread (see [BORROWING_INVENTORY.md](BORROWING_INVENTORY.md)
and [MORE_SOURCES.md](MORE_SOURCES.md)). Nothing was installed, bought, signed into
or run. Owner rules apply: no computer at the cube, no commercial software, ideas only.

Evidence: **[code]** source read, **[site]** documentation or page read,
**[video]** frames I sampled myself, **[inferred]** my judgment from a
title or description, not from seeing the work.

## What I could and could not see

1. **Synesthesia:** the scene list, scene descriptions and audio features come
   from its [release notes][syn-cl] and [docs][syn-bp] [site]. I did not see the
   scenes run: that needs the app. Its YouTube channel holds tutorials, not
   scene demos ([feed][syn-yt]).
2. **Voxelite:** Tyler's Instagram profile shows only six posts without login.
   One public 103-second reel from the 2025 debut plays in the browser; I
   sampled frames at 0, 20, 35, 50, 65, 80 and 95 s ([reel][vx-reel]) [video].
3. **TouchDesigner:** its component catalog and audio-analysis component are
   documented ([palette][td-pal], [audioAnalysis][td-aa]) [site]. Community
   components found on GitHub are binary `.tox` files.
4. **Ableton Live:** makes no visuals. What matters is its timing and control
   ideas, and Ableton Link, which is open source ([repo][link]) [code].

## Voxelite in video [video]

The reel's caption names the two pieces shown: "Voxel Slice" and "Rain".

| Moment | What it shows | Cubina today |
|---|---|---|
| 0-20 s | Solid colored vertical slices (red, blue, cyan) moving through the volume, then a full rainbow gradient across slices | Passing Planes, Plane Trails, Tartan: **covered** |
| 35-80 s | "Rain": nearly dark volume, a small glowing blue pool on the floor, sparse drops falling into it | Rain covers falling drops; **the growing floor pool is new**, and was the crowd favorite in the comments [site] |
| Other frames | White curtain fully lit, then bright diagonal white stripes | Planes / Tartan: covered |
| Profile thumbnails | A helix-like tube winding down the volume; color-graded rain | DNA Spiral, What The Helix, Rain: covered |

**Verdict:** what I could see is already in Cubina's catalog. Voxelite's impact
comes from scale (20,000+ LEDs, 10 feet up), interaction stations and sound,
not from unusual animation ideas. One idea to take: **rain that collects in
a visible pool**, which supports the Storm and Pond ideas already planned.

## Synesthesia: scenes judged for a 16x16x16 volume

Names and descriptions are from its release notes; judgments are mine [inferred].

| Scene(s) | Description | Fit for Cubina |
|---|---|---|
| Beats in 4D; Hypercubism (marketplace) | "Glowy twisted grids", a 4D-cube theme | **New and well suited (rank 1 below)** |
| Magnetismic (nimitz) | Field-like flowing lines | **Good: 3D field lines (rank 2)** |
| Dark Mandala, KaleidoWHOA | Kaleidoscope symmetry | **Good as a symmetry effect (rank 3)** |
| Vein Melter, SutureV3, Turbo Encabulator Fluid, Fluid Body | Dynamical systems, growing veins | Same family as the planned Crystal; memory-heavy in 3D |
| Neon City, Terrain Lattice, Traced Tunnel, Fire Tunnel, SkaiWalker, Raymarched Reflections | Camera flights through 3D scenes | Weak: one viewpoint, fine detail. Tunnel Flight already covers the idea |
| Cosmic Dust, Particulate, Swarm Pillars, Squiggle Pulse | Particles | Covered by Cubina's particle effects |
| lava lamp, Mandelbrot Pattern, Fractilian Foundation | Blobs, fractals | Covered (Lava Lamp, Julia, Fractal Cavern) |
| Logo Grid Pulses, Bouncy Hexagons, REDRUM, media effects | Built around images or video | Skip |

Their [scene-writing guide][syn-bp] lists audio recipes [site], several of which
map directly to Cubina:

1. Move the "camera" by a bass clock: motion that advances with bass.
2. Shift color slowly with bass presence: song-level mood, not per-hit.
3. Jump to a new random position on each beat; toggle a state on each beat.
4. Shake on bass hits (tiny displacement).
5. Their advice: highlight what is unique in each scene with audio, and offer an
   on/off switch for the audio link. Cubina's "routine intent" rule agrees.

Product ideas worth noting: crossfades between scenes (their headline feature
in 1.25) [site]; global **Reactivity** and **Audio Speed** sliders that scale
every scene's audio response [site]; automated shows built from presets with
timers ([tutorial][syn-auto]) [site].

## TouchDesigner

1. **Audio analysis component** [site]: low, mid and high levels, **kick and
   snare** detection, rhythm, spectral centroid, and two less common features:
   **slow-moving and fast-moving partials density**. The second pair separates
   sustained, tonal sound (pads, voices) from fast-changing sound (percussion).
   That is a usable recipe for the "presence" feature Cubina lacks: measure,
   per band, how much energy is steady over about a second versus newly
   changing. [method inferred; the docs give names, not the algorithm]
2. **Volumetric community components** ([td-volumetric][tdv], no license, binary)
   [site]: slicing 3D geometry into a volume, a **3D decay trail**, and
   **anamorphic text**: letters that read correctly only from one viewing point.
   Anamorphic text is a genuinely volumetric trick; worth an audition next to
   the text marquees.
3. **RayTK** (open raymarching toolkit, large repository; not cloned): a
   catalog of shape-distance operators. Cubina's GeometryEngine already works
   this way, so it is reference material, not a source of new looks.

## Ableton

1. **Ableton Link** ([repo][link], GPL-2.0 or later, or paid license) [code]:
   shares tempo, beat phase and bar position between devices on the same WiFi.
   rekordbox, Serato DJ and Traktor support it ([rekordbox][rb], [Serato][ser],
   [Traktor][tr]) [site], as do many phone music apps. The repository includes
   an **experimental ESP32 example** [code]. If a DJ plays from one of those
   programs, a console board could join the Link session and receive exact BPM,
   beat and downbeat: no detection errors at all.
   - Cost: M. GPL means the console firmware would have to be GPL (Cubina is MIT);
     keep Link in the console board only, or ask Ableton for a license.
   - Conflict: the DJ's laptop is a computer near the cube. It is not *at* the
     cube or required, so I treat this as an optional bonus. **Owner decision.**
2. **Follow Actions**: Live can chain clips with probabilities ("after 8 bars,
   go to the next, any, or another clip"). A good model for playlists: weighted
   next-card choices timed in bars once bar tracking exists.
3. **Envelope follower, LFO, tap tempo**: already covered in the inventory's
   section 4.6.

## Ranked additions

1. **4D Slice** (ambient, optional audio; M). Show the 3D cross-section of a
   rotating 4D shape: a tesseract slices into cubes, prisms and morphing
   polyhedra as it turns through the fourth dimension. A volume is the natural
   display for this; a screen has to fake it [inferred]. Audio: rotation speed
   follows a bass clock; a strong hit flips the 4D rotation plane. Cubina
   already has shape-distance rendering, so it is a 4D distance function plus a
   moving slice. *Audition:* next to **Merkaba**.
2. **Field Lines** (ambient or audio; M). Two or three moving "poles", with glowing
   lines tracing the field between them, like iron filings in 3D. Audio: pole
   strength from bass and mids. *Audition:* next to **Atomic Orbits**.
3. **Symmetry Fold** (effect; S). Mirror any running scene into octants, or full
   cube symmetry, turning noise textures into 3D mandalas. One routine-level
   option rather than new scenes. *Audition:* on **Box** brushes first.
4. **Anamorphic Text** (S-M). A message whose scattered voxels line up into
   letters from one spot. Pairs with the message page. *Audition:* next to the
   text cards.
5. **Rain Pool** (part of Storm or Pond; S). Drops collect into a visible floor
   pool that rises with the music and drains in quiet.
6. **Snare detector and partials density** (audio data; M). Adds a "crack" event
   distinct from the kick, and a steady-versus-changing measure for presence.
   For the parent session's feature work.
7. **Global Reactivity and Audio Speed knobs** (console; S).
8. **Ableton Link** on the console board (optional; M; owner decision).

**Overall:** the commercial tools add a few strong ideas (4D slicing, field
lines, symmetry, anamorphic text, Link), but their scene libraries are mostly
screen effects. Voxelite's visible animations are already covered by Cubina.

[syn-cl]: https://app.synesthesia.live/docs/resources/changelogs.html
[syn-bp]: https://app.synesthesia.live/docs/ssf/best_practices.html
[syn-yt]: https://www.youtube.com/@synesthesialive/videos
[syn-auto]: https://www.youtube.com/watch?v=w8UEmeAf7SE
[vx-reel]: https://www.instagram.com/_cy.matic_/reel/DNjaMEPTLim/
[td-pal]: https://docs.derivative.ca/Category:Palette
[td-aa]: https://docs.derivative.ca/Palette:audioAnalysis
[tdv]: https://github.com/fughilli/td-volumetric/tree/f2bb4d3f1f214f3201bb3e36bf5ffefe27b618b3
[link]: https://github.com/Ableton/link/tree/8f9252413a71008ed3aa3ecb466be2ae492e3352
[rb]: https://rekordbox.com/en/support/faq/ableton-link
[ser]: https://serato.com/dj/pro/expansions/more/abletonlink
[tr]: https://support.native-instruments.com/support/solutions/articles/69000879473-how-to-sync-traktor-to-other-applications-via-ableton-link
