# Unified plan: how Cubina moves forward

Written 2026-11-26 at the owner's request. This merges this thread's research
([BORROWING_INVENTORY.md](BORROWING_INVENTORY.md), [MORE_SOURCES.md](MORE_SOURCES.md),
[COMMERCIAL_AUDIT.md](COMMERCIAL_AUDIT.md)) with the other AI's investigation in
[`docs/research/`](../research/README.md). That folder was read only and is left
unchanged. Where the two disagreed or I was unsure, I re-checked source or
documentation; each check is noted.

**Updated 2026-11-28.** This is the single current plan. Everything from
[FOLLOW_UP_2026-11-27.md](FOLLOW_UP_2026-11-27.md) (Voxelite clip, WiFi without
a third board) and [FOLLOW_UP_2026-11-28.md](FOLLOW_UP_2026-11-28.md)
(Apotheneum videos, Synesthesia's scenes, music-driven textures) is folded in
below. The follow-ups hold the evidence; you don't need them to follow the plan.

---

## 0. Staged plan (the owner's order, 2026-11-28)

This is the order of work. The sections below describe *what*; this section
decides *when* and *who*. The owner co-drives every stage: nothing moves to the
next stage without the owner's OK.

### Stage 1: two tracks in parallel

| | Track A: audio (Claude, this session) | Track B: animation and games (the other AI) |
|---|---|---|
| What | Finish audio tuning (section 3), then **every audio animation**: the music drive for Box and Fractal Cavern, Storm with rain pool, Music Sheet vs Pond, Grain Crest, Build and Drop, Knockout, Singing Cube, Crystal, Morph, Beat Builder, volumetric spectrogram, Rail Ride, Beat Mouse, Freqwave variants | **Non-audio animations** from [ANIMATION_CHEAT_SHEET.md](ANIMATION_CHEAT_SHEET.md) (4D Slice, Field Lines, Truchet, Hilbert, Murmuration, SmoothLife, six Box brushes, Origami, Waterfall streaks, saturation blend, Anamorphic Text, Emblem faces). **Games** from [GAMES.md](GAMES.md): prove the existing games on the two-board setup, then Slide, Crossing and Pellet chase |
| Files | Audio files, `command-board/`, protocol, audio tools and tests | Non-audio routine files, `Games/`, deck tables, `CubeSystem` registry |
| How | Replay-tested; one trial card per idea, next to its neighbour | Each item reviewed with the owner (owner vetoes), then bulk-built, then tuned on the cube |
| Owner checkpoints | After audio tuning; after each audio audition batch | After the veto pass; after the bulk build; after tuning |
| Gate to finish | Owner accepts the tuned audio and audio cards | **Claude audits Track B's code** against the cheat sheet and games brief, and the owner accepts the cards |

**No collisions:** Track B never edits audio files or reads audio data.
Routines that may later react to music expose their motion inputs, so Track A
hooks them up afterwards without rewriting them.

### Stage 2: WiFi, guest messages, then foundation and console

The owner's priority within this stage: **guest messages first**, then the
console. WiFi is required either way, and a third board is acceptable if the
render board can't do it.

1. **WiFi.** Run the render-board flicker test (section 5, item 4). If it
   passes, use the render board plus the return wire. If it fails, use a third
   board.
2. **Guest message marquee:** "show your message on Cubina". People on the
   cube's hotspot open a page, type a message, see a preview, and it plays on
   the cube.
   - Uses the existing text renderer (Anamorphic Text later, if kept).
   - Has the owner's controls: a queue, approve or auto-show, length and rate
     limits.
3. **Foundation and management console, built as one piece:**
   - the versioned preset and playlist format, seeded from today's decks;
   - parameter tables;
   - the phone console (next, previous, hold, brightness, presets, playlists,
     guest mode, beat-1 tap);
   - the power limiter;
   - watchable replay or simulation, as far as time allows.

### Stage 3: everything else

Transitions, field recorder, phone game pad and controller extras, more games
(Snake autopilot, light-trail duel, snow globe), proximity and depth input,
Ableton Link if wanted, public simulator and sharing, and the second-wave
animations not taken in Stage 1.

**Owner rules applied:** no computer at the cube; no commercial software; Cube
Light (MIT) code first; hex-wall and Apotheneum as ideas only; never look dead
in silence; tune to each routine's intent; auditions as one trial card next to
the related routine.

---

## 1. The plan in one page

1. **Finish audio tuning first** (parent session), adding the audio items in section 3.
2. **Build the foundation:** a versioned preset format seeded from today's decks,
   replay frames you can watch, a power limiter. (Both reports agree.)
3. **Make texture scenes move to music:** a shared "music drive" (band clocks,
   eased beat steps) feeding Box and Fractal Cavern (sections 3 and 4).
4. **Audition new kinds of animation**, one trial card at a time (section 4).
5. **Add the console**, on the **render board** if a WiFi flicker test passes
   (one return wire, no third board), otherwise on a third small board:
   playback control, then presets, playlists, guests, the beat-1 tap and a
   field recorder.
6. **Open it to people:** message page, phone game pad, transitions; new games
   ([GAMES.md](GAMES.md)).
7. **Later:** controller extras, depth/proximity input, Ableton Link (optional),
   sharing and contributions.

The answer to the owner's two main questions:

- **Can audio processing improve?** Yes, but by *adding* features and fixing two
  suspected hit-detection weaknesses, not by replacing the current system. Both
  reports found Cubina's analysis ahead of every readable project.
- **Are important kinds of animation missing?** Yes. Cubina has no tension-and-release
  routine, no music-driven surface that moves like water, no weather, no growth,
  no flocking, no response built from darkness, nothing that shows pitch as
  shape, no 4D slicing, and no transitions between scenes. Section 4 lists them.
- **What the big installations teach** (2026-11-28): Apotheneum's film is
  composed (one person wrote its music and lighting), and its volumetric
  patterns are plain solids lit by smooth colour. Synesthesia's 87 scenes get
  their motion mostly from clocks that run faster when a band is loud, plus
  eased steps on the beat. Neither needs high resolution, so Cubina's lever
  is the same: big shapes and fields moved by the music.

---

## 2. Where I agree and disagree with the other assessment

Each line names the claim, my position, and the evidence.

### Baseline and facts

1. **"Desktop 10x10x16 canvas and full 16³ cube"** ([baseline](../research/CUBINA-BASELINE.md)):
   **disagree, it is reversed.** `CubeCore.h` defines `HARDWARE_DESKTOP` with a
   16x16x16 canvas; 10x10x16 is the commented-out `TARGET_2026_CUBOID` for the
   Burning Man build (checked: `render-board/src/CubeCore.h` lines 16-40). Their
   advice to test both canvases stands.
2. **Depth: a 512-byte occupancy frame at about 30 Hz already exists; the source
   adapter returns nothing**: **agree** (protocol and adapter read earlier).
3. **Apotheneum's node count conflict (13,280 vs 26,560)**: **agree**, both
   sources say what they say.
4. **Cube Light: 22,050 Hz, about 43 Hz bins, 8 octave bands, floor/peak per band**:
   **agree** (read in `audio_capture.cpp`).
5. **Their Cube Light WebAssembly smoke test and fill counts**: **accept as
   reported.** They ran it; I was not permitted to run outside code, so I
   cannot confirm. The counts are plausible from the code I read.
6. **Voxelite: "tiny LEDs read less clearly at playa distances"**: **unverified
   either way.** In the debut video I sampled, its looks read clearly at crowd
   distance ([audit](COMMERCIAL_AUDIT.md)).
   *Update 2026-11-27: the owner judged Voxelite a messy route to resolution:
   loose strands with no rails, dim seed pixels, blurry and jerky motion. I
   mostly agree (the loose lattice is visible on video; some blur is phone
   video). Its density does show things Cubina can't, such as a recognisable
   head, but Cubina's choice of crisp, exact, bright voxels stands.*
7. **Voxelite's remembered "flowing morphs" are a valid lead (shortlist 8)**:
   **disagree on priority.** Every Voxelite look I could see on video (slices,
   stripes, rain, helix, full curtain) is already in Cubina's catalog. Keep it
   at the bottom until someone finds the clip.
   *Update 2026-11-27: the owner found it (a fast shape-and-colour-changing
   blob). It is portable and small; added as **Morph**. See
   [FOLLOW_UP_2026-11-27.md](FOLLOW_UP_2026-11-27.md).*

### Management, preview and WiFi

8. **Priority 1 is a typed catalog, versioned preset format and playlists,
   seeded from `TestDemo`**: **agree, and I adopt their order.** I had the
   simulator first; their point that preview and console both need the same
   preset vocabulary is right. Version it from the first export.
9. **Preview starts from Cubina's own replay exporting logical RGB, before
   WebAssembly**: **agree.** It matches my Steps A-C. I add one finding they
   did not mention: Cubina's routines are blocking loops that wait in
   `showCube()`, so WebAssembly needs a Web Worker or Emscripten's Asyncify.
10. **Preview should show physical style (bead size, strand jitter, occlusion)
    and slices for commissioning**: **agree**; adopted from their Voxelite notes.
11. **WiFi placement: compare the command board, a gateway and the render board
    by measurement**: **partly disagree.** Measuring is right, but the command
    board is already at about 121.7 KB of roughly 124.5 KB static memory (from
    the build on disk), with Bluetooth running. I would not test it there. A
    third board is my recommendation; render only if a frame-timing test passes.
    *Update 2026-11-27: static RAM was the wrong test (WiFi lives in heap and
    flash). The command board is still out, because it shares one radio with
    Bluetooth audio. New recommendation: WiFi on the render board plus the
    documented return wire, if a flicker test passes; third board as fallback.
    See [FOLLOW_UP_2026-11-27.md](FOLLOW_UP_2026-11-27.md).*
12. **Prototype the console on a laptop or gateway first**: **agree for
    development only.** The owner ruled out a computer at the cube.
13. **Topology: guided verification, not Cube Light's automatic solver**:
    **agree.** Cubina's spacers and lanes need their own rules.
14. **Mobile: a phone web app first, native only if a need appears**: **agree.**
15. **No need for a DMX/DDP transport**: **agree.**

### Audio

16. **A/B a Cube Light-style per-band floor/peak normalization on the same
    PCM**: **agree to test, disagree as a direction.** It is cheap in replay,
    so run it. But it makes every band look busy and erases true balance,
    against the owner's reproducibility rule. Expect it to lose.
17. **A clean pre-fader feed or external cues for DJ shows** (from Apotheneum):
    **agree**, as an optional DJ mode. I add Ableton Link: rekordbox, Serato and
    Traktor can share exact tempo and beat over WiFi, and Link has an ESP32
    example (GPL; console board only).
18. **SyNEThesia timbre as an offline look selector**: **agree it is low
    priority**, now moot: the owner settled that Bruce meant the commercial
    Synesthesia. Its feature timing (about 167 ms windows) checks out in code.
19. **What their audio section is missing:** both suspected hit-detection
    weaknesses, section intensity, presence, a manual beat-1 tap, tempo-scaled
    refractory and a field recorder. All are in section 3.

### Animations

20. **Audio Storm (Cube Light Cloud) ranked first**: **agree it is top tier.**
21. **Beat-detonated fuses (Apotheneum Liftoff)**: **agree, and it strengthens
    my Build and Drop.** Checked in source: kicks detonate "ready" fuses and a
    big bass jump sets off a whole volley. Same family as Build and Drop
    (tension, then release), so they become one routine family with two looks.
22. **Musical wave surface (Wavy Sheet) as a variant of the existing Sine Wave**:
    **agree**, and I add Pond (real wave physics) as its rival; audition both.
23. **Rail ride ranked fourth**: **agree it is the best of the "flight" ideas**,
    better than my Tunnel Flight, with the same one-viewpoint risk.
24. **Grain crest (ParticleWave)**: **agree as a third surface look**, judged
    against Waverly, Music Sheet and Pond.
25. **Hilbert tracing**: **agree, medium.** Recursive Cube is the comparison.
26. **Emblem/image faces**: **agree, medium**, mainly for the message page.
27. **Fireball heat wake, Stigmergy**: **agree they are medium to low.**
28. **Origami as a Hinge Dance variant; Waterfall's release-time trick for PS
    Waterfall**: **agree, both adopted.** I checked the Waterfall source: it
    indexes noise by release time, `tau = sqrt(2h/g)`, so streaks stretch as
    water falls with no per-drop state. A cheap engine improvement I had missed.
29. **Audio Ripple, Rez Tunnel, Spectrum Discs mostly covered**: **agree.**
30. **Games: autonomous play with phone takeover first; any chase game original**:
    **agree.**
31. **What their shortlist is missing:** Pond, Singing Cube, Crystal,
    Murmuration, Knockout, 4D Slice, Field Lines, Truchet maze, Symmetry Fold,
    Anamorphic Text, scene transitions, power limiter. All appear below.

---

## 3. Audio: the unified list

In order. Each is tested in `audio_replay` with `score_rhythm.py` before
firmware. Items marked **(v6)** change the protocol; batch them into one version.

1. **Two suspected hit-detection weaknesses** (mine; S each):
   - Averaging the rise over a whole band group may hide hits that lift only
     some bands. Try the mean of the top two bands.
   - With overlapping windows, an attack can split across two 8 ms steps. Try
     comparing with two steps back.
2. **Gap between hits scaled to the tempo** (Pixelblaze Music Sequencer idea; S):
   once locked, a fraction of a beat instead of a fixed 100 ms.
3. **Manual "beat 1" tap** (Apotheneum/Chromatik idea; S, phone or button):
   real bars now, and labels for building a downbeat detector later.
4. **Beat and bar counting shared by all routines** (hex-wall idea; S) **(v6)**.
5. **Section intensity, measured before AGC** (Synesthesia idea; S-M) **(v6)**:
   fixes breakdowns looking as bright as drops.
6. **Presence per group** (M) **(v6)**: method from TouchDesigner's audio
   component: energy that stays steady over about a second (pads, voices)
   versus energy that changes fast (drums). Mids first, as the vocal stand-in.
   Replaces the removed render-side midrange boost.
7. **Snare/"crack" event** separate from the kick (TouchDesigner idea; M) **(v6)**.
8. **Pitch center** (S): spectral centroid for Singing Cube and Freqwave color.
9. **Music drive** (Synesthesia idea, confirmed in its scene files; S, render
   side, no protocol change). One shared set of values every routine can read:
   band clocks that run faster when a band is loud (with a small floor, so
   nothing stops in silence), an eased beat step, toggle and random on beat,
   beat-synced waves, fade in/out, plus presence and intensity from items 5-6.
10. **Per-hit on-beat/off-beat flag** (already planned) **(v6)**.
11. **Normalization A/B** (their item; S): run it, expect to reject it.
12. **Field listening recorder** (hex-wall idea; M, console board).
13. **Optional DJ inputs** (M; owner decision): a clean line feed, and Ableton Link
    on the console board.
14. **Real beat tracker** (L; later): no studied project has one.

---

## 4. Animation: the unified list

Grouped by the *kind* of animation Cubina lacks. Each family names its first
trial card and where it sits. "MIT code" means Cube Light, zranger1 or
Voxelite code may be adapted; everything else is written fresh from the idea.

**A. Tension and release** (missing entirely)
1. **Build and Drop / Fuses**: beats stack blocks or prime rising fuses; the drop
   detonates them together. *Trial:* next to Corner Burst. Ideas: hex-wall `build`,
   Apotheneum Liftoff.

**B. Music-driven surfaces** (Cubina has a closing cavern, not a moving sea)
2. **Music Sheet** (MIT code), **Pond** (MIT code), **Grain Crest**: three ways to
   make a surface move with sound. *Trial:* next to Waverly, keep the best one or two.

**C. Weather and darkness**
3. **Storm with rain pool** (MIT code): lightning on strong hits; rain collects
   in a floor pool (Voxelite video). *Trial:* next to Puddle Peak.
4. **Knockout**: a lit field knocked dark by kicks, then refilling. *Trial:*
   next to Bouncing Balls Audio.

**D. Shape from pitch**
5. **Singing Cube**: 3D standing waves whose shape follows pitch. *Trial:* next
   to Julia Volume. Needs item 3.8.

**E. Growth, flocks and paths**
6. **Crystal**: grows one layer per counted beat, then melts. *Trial:* after Fractal Cavern.
7. **Murmuration**: a flock with a "hawk" on strong hits. *Trial:* next to Chunchun.
8. **Hilbert Tracer**, **Rail Ride**, **Beat Mouse**: path families. *Trials:*
   next to Recursive Cube, Freqwave and Wild Mouse.

**F. New geometry**
9. **4D Slice**: the 3D cross-section of a rotating tesseract morphs through
   polyhedra. A true volume shows this better than any screen. *Trial:* next to Merkaba.
10. **Field Lines**: lines between moving poles, like iron filings. *Trial:* next to Atomic Orbits.
11. **Truchet Maze**: random tube tiles join into endless 3D pipes. *Trial:* next to Pipes.
12. **New textures**: ridged-noise veins, an XOR block lattice, a
    **Symmetry Fold** that mirrors any texture into 3D mandalas, and
    **Isoslices** (from Synesthesia's Transparent Isoslices): a 3D noise field
    drawn as contour shells that swell with the music; **Voronoi crystal
    cells** (Synesthesia's Voronoi Geode); a **wide spiral sheet** turning
    through the volume (Apotheneum film; a filled cousin of What The Helix).
    *Trial:* Box brushes.
12d. **Volumetric spectrogram** (L3D idea): each spectrum frame enters at the
    floor and older frames rise, so the volume shows the last second of music.
    *Trial:* next to Funky Plank; drop it if it reads as mush.
12a. **Morph** (Voxelite clip): one central blob that switches between sphere,
    torus, swirl and streak, with a new colour on each strong hit or bar.
    *Trial:* next to Lava Lamp.
12b. **Beat Builder** (Apotheneum film motif): one ring or shell multiplies on
    each beat (1, 2, 4, 8) and collapses at the bar. *Trial:* next to Freqwave.
12c. **3D SmoothLife** (Synesthesia idea): continuous Game of Life with audio
    feeding growth; joins family E. *Trial:* next to Crystal.

**G. Text and images**
13. **Anamorphic Text**: letters readable from one spot. **Emblem faces** (MIT
    code). *Trials:* next to the text cards; both also serve the message page.

**H. Improvements to existing cards**
14. **Origami fold** as a Hinge Dance variant; **release-time streaks** for PS
    Waterfall; **saturation-limit blend** (Voxelite MIT code) to stop overlapping
    colors turning white; **Shatter Shell** and **Slow-center Slabs** for Freqwave.
14a. **Box and Fractal Cavern on the music drive** (owner's idea, 2026-11-28):
    Box textures flow at the bass-clock speed and step zoom or rotation on the
    beat. Fractal Cavern travels by the bass clock, and its fold parameter steps
    each beat and resets each phrase, so its geometry changes form on the beat.
    Keep features three or four voxels wide. *Trial:* one card each, next to the
    current ones, right after the audio work.

**I. Between scenes**
15. **Transitions**: crossfade, noise dissolve or plane wipe instead of a hard cut.

**J. Games** *(moved to their own page on 2026-11-28, with the owner's road
crossing, maze chase and colour sliding puzzle: [GAMES.md](GAMES.md))*
16. In order: **Slide** (3D colour sliding puzzle, 63 blocks on 16³),
    **Crossing** (road crossing in layers), **maze chase** (own design, stacked
    floors, can play itself), then **autopilot with takeover** for Snake (MIT
    code), **light-trail duel**, gamepad **motion tilt** for a snow globe.

**Dropped or deferred:** more equalizers; Audio Ripple, Rez Tunnel, Spectrum
Discs (covered); Overtones (like the deleted Pendulum Wave); Stigmergy and
Fireball (cost versus distinction); SyNEThesia; Synesthesia camera-flight,
tunnel and video scenes; Apotheneum's image and logo looks.

**First wave to audition** (highest expected value, mostly MIT code):
Box and Fractal Cavern on the music drive, Storm, Music Sheet vs Pond, Build
and Drop, Knockout, 4D Slice, Morph.

---

## 5. Systems: the unified list

1. **Versioned preset and playlist format** seeded from `TestDemo`, with stable
   routine keys and a parameter table per routine (both reports; Cube Light code).
2. **Replay frames you can watch** (host first, physical and diagnostic views,
   both canvases), then WebAssembly in a Web Worker.
3. **Power limiter and crash/health report** (Cube Light code).
4. **Console**, with the command board staying the authority. **Where:** WiFi
   on the render board (its radio is idle, its memory is mostly free) plus the
   return wire already documented in `HARDWARE.md`, if a flicker test passes;
   a third ESP32-S3 board only if it fails. Not on the command board: its radio
   carries Bluetooth audio. Static memory there could be trimmed by about 12 KB
   cleanly, but isn't needed. Serve the page from a WiFi task on core 0,
   never from the render loop (hex-wall lost 19-98 ms frames that way), and
   move to a larger app partition (`min_spiffs.csv`). **What:** next/previous/hold/brightness, then presets, playlists with
   "switch on the beat / at the drop" and weighted next choices timed in bars
   (Ableton Follow Actions, Music Sequencer ideas), guest mode, global reactivity and audio
   speed knobs, beat-1 tap, field recorder.
5. **Message page** on the local hotspot: preview through Cubina's own text
   renderer, owner queue, limits; hosted version later.
6. **Phone game pad**, then **controller extras** (lights, rumble, second stick,
   triggers) using Bluepad32 features already present.
7. **Transitions** between scenes.
8. **Proximity sensor** (small 8x8 ranging sensor), then depth camera through
   the existing occupancy packet.
9. **Ableton Link** (optional, owner decision) and **sharing** (simulator links,
   contributor guide).

---

## 6. Phased roadmap

*Superseded on 2026-11-28 by the owner's order in section 0. Kept for the
dependencies it shows.*

| Phase | Work | Depends on |
|---|---|---|
| 0. Audio | Section 3 items 1-10 (one protocol v6), including the music drive; OLD path removed | Parent session |
| 1. Foundation | Preset format and parameter tables; watchable replay; power limiter | None; can start alongside 0 |
| 2. First auditions | Box and Fractal Cavern on the music drive; Storm, Music Sheet vs Pond, Build and Drop, Knockout, 4D Slice, Morph; Waterfall and blend improvements | 1 helps; music drive and intensity from 0 |
| 3. Console | Flicker test on the render board, then console there (or a third board): playback, presets, playlists, guests, tap, recorder | 1, return wire |
| 4. Second auditions | Beat Builder, Isoslices, Singing Cube, Crystal, 3D SmoothLife, Murmuration, Field Lines, Truchet, Hilbert, Rail Ride, textures | 0 (pitch, bars), 2 results |
| 5. People | Message page, phone pad, transitions, anamorphic text | 3 |
| 6. Play and sense | Games (Slide, Crossing, maze chase), controller extras, autopilot, trail duel, proximity sensor | 3; return link for rumble |
| 7. Share | Public simulator, remix links, contributor guide; Link if chosen | 1-3 |

For a Burning Man deadline: phase 0, the foundation, the first-wave
auditions, and a minimal console, with the power limiter first.

---

## 7. Open decisions for the owner

1. ~~WiFi placement~~ **Settled 2026-11-28:** WiFi is a must (for guest
   messages). Try the render board first; a third board is acceptable if
   the flicker test fails.
2. Ableton Link with a DJ's laptop nearby: allowed, given the no-computer rule?
   (GPL would apply to whichever board's firmware runs it.)
3. Message page: playa hotspot only, or internet too? Approval before showing?
4. Burning Man canvas: confirm the 10x10x16 cuboid, so auditions are judged on both.
5. ~~First wave~~ **Settled 2026-11-28:** replaced by the two Stage 1 tracks
   (section 0). The owner vetoes items one by one with each track.
