# Borrowing inventory: what Cubina can take from other projects

> This is the independent inventory from this thread. `docs/research/` is a
> separate investigation by another AI. Its findings and rankings were not read
> for this report; only its `BRIEF.md` was read, as background, at the start.

**Owner decisions (2026-11-26), applied throughout:** Bruce meant the
commercial Synesthesia VJ software, so the SyNEThesia repository is dropped. No
computer at the cube and no commercial software: from Synesthesia and Ableton
only ideas that run on Cubina's boards, a console board or a phone (section
4.6). Mine Cube Light's code first; hex-wall and Apotheneum stay concept only.
Voxelite code was re-checked (section 3.5). A summary of changes is at the end.

Researched 2026-11-25. Cubina baseline: commit `730a610`, plus uncommitted
docs only (the other AI's animation work was committed as `730a610` during
handover, so those animations count as existing).

**Evidence marks**
- **[code]** read in the source. **[site]** read on a site or seen in its demo.
- **[inferred]** my reasoning, not shown by a source.
- Nothing from another project was built or run locally. Nothing was tested on
  hardware. I watched only a few seconds of `cube.porg.dev`, and no installation
  videos, so visual judgments come from code and descriptions.

**What was studied** (links below are pinned to these commits; site, wiki and docs pages cannot be)

| Project | Commit | License | May Cubina (MIT) copy code? |
|---|---|---|---|
| [Cube Light][cl] | `d813f07` | [MIT][cl-lic] | **Yes**, keep the notice |
| [hex-wall][hx] (Peter's newer sibling) | `70d03c0` | [CC BY-NC-SA 4.0][hx-lic] | **Concept only** (non-commercial, share-alike) |
| [Apotheneum][ap] | `c7a0e88` | [PolyForm Noncommercial][ap-lic] | **Concept only**; art and project files are all rights reserved |
| [VezerGenerator][vz] (Apotheneum show playlists) | `bd7126a` | none found | Concept only (no license) |
| [LX / Chromatik][lx] (Apotheneum's engine) | `a950c54` | [Custom, revenue limit][lx-lic] | **Concept only** |
| [voxelite-td][vx] | `d25b552` | [MIT][vx-lic] | Allowed, but no animation code exists to take (3.5) |
| [cables-ops][vc] (tybotlabs) | `9e4aebc` | [MIT][vc-lic] | Yes, only a DDP sender |
| Synesthesia VJ software (what Bruce meant) | [public docs][sn] | Proprietary | Ideas only, on our own boards (4.6) |

---

## 1. Ranked top 10

Re-ranked 2026-11-26 for the owner's rules: Cube Light (MIT) code first,
nothing that needs a computer at the cube, hex-wall and Apotheneum as ideas only.

1. **Browser simulator running Cubina's real code.** *(Cube Light code, MIT.)*
   A development tool at home, not at the cube. Tune and preview without
   flashing. Peter's [simulator][cl-sim] runs his firmware engine as WebAssembly
   with three.js; his [bridge][cl-bridge] and [audio page][cl-simaudio] are
   starting code. Cubina's blocking loops need a Web Worker (5.3).
2. **WiFi console on a small third board.** *(Cube Light code, MIT.)* Presets,
   weighted playlists, guest mode and knob modulation exist as code to adapt
   ([presets][cl-preset], [guest tier][cl-guest], [modulation][cl-mod]).
3. **One parameter table per routine.** *(Cube Light code, MIT: [specs][cl-spec].)*
   One list of knobs drives the console, presets, simulator and tuning loop.
4. **New audio features: intensity, presence, music clocks.** *(Synesthesia
   ideas, on the command board.)* Answers breakdown lift and missing midrange presence.
5. **"Beat 1" tap, beat counting, field recorder.** *(Ableton/Apotheneum and
   hex-wall ideas.)* Tap from a phone or button; the recorder lives on the console board.
6. **Music Sheet** (audio routine). *(Cube Light [`wavy-sheet`][cl-wavy] code.)*
   Moved up: it is the wave you wanted, and the code is free to adapt.
7. **Pond** (audio routine). *(MIT [ripple tank][zr-ripple] code from zranger1,
   plus a cube project's [wave idea][ct-waves]; [details](MORE_SOURCES.md).)* Hits
   drop stones into a water surface; the rings spread, cross and bounce. Several
   hits combine visibly, which Music Sheet cannot show.
8. **Power limiter and crash/health report.** *(Cube Light [code][cl-power].)*
   Small; protects an unattended cube.
9. **"See your message on Cubina!"** *(Starts from Cube Light's text and image
   endpoints and [`image-3d`][cl-img]; the queue, moderation and preview are new work.)*
10. **Storm** (routine). *(Cube Light [`cloud`][cl-cloud] code.)* Lightning on
    strong hits, dark air below a cloud.

Just outside: Build and Drop (still the strongest new behavior, but ideas only),
3D Truchet maze, Singing Cube, Crystal and Murmuration (ideas only), Snake
autopilot ([Cube Light code][cl-snake]), richer controller support.

---

## 2. Features matrix

| Want | Cube Light / hex-wall | Apotheneum / Chromatik | Voxelite | Cubina today | Recommended |
|---|---|---|---|---|---|
| Console | **Yes**, phone page on the ESP32 [code] | Desktop studio app | TouchDesigner on a computer | Buttons, USB serial | Third board; borrow Cube Light's structure |
| Presets | **Yes**, up to 40 (hex 150) [code] | Project files, snapshots | `.toe` files | None | Yes |
| Playlists | **Yes**: named lists, dwell, 0-5 priority, shuffle [code] | Timeline shows (Vezér) | Not found | `TestDemo` decks | Extend `TestDemo` |
| Palette control | **Yes**, plus "single color drift" | Global color engine | Not found | 49 curated, not user-controlled | Global override where a routine allows it |
| Simulation / preview | **Yes, best of all** | Studio + headless renderer | 3D viewer (TouchDesigner) | Numeric replay, audio only | Yes, rank 1 |
| WiFi / topology config | WiFi page; **wiring solver**; hex layout editor | Desktop config | Not found | Compile-time | WiFi yes; topology read-only |
| WiFi | **Yes**: hotspot and home | Network on a computer | UDP | None (no WiFi code) | Yes, third board |
| Message page | `/api/text` and Home Assistant text; no designer | No | No | Text renderer, fixed strings | Build |
| Mobile app | Phone web page, no native app | No | No | None | Web app, not native |
| Game control | Phone pad; ESP-NOW remote **planned only** | No | Buttons, dials | Bluepad32, 2 players | Use more of Bluepad32 |
| Time-of-flight | No | No (floor sensing mentioned) | 2 ultrasonic rangers | Transport and renderer, no sensor | Small 8x8 sensor first |
| Third-party C++ | One file per pattern | Java package | Guest animators | Add to a deck | Simulator, then pull requests |
| No-code creation | Knobs, dice, shareable look links (hex) | Full studio | TouchDesigner | None | Remix, not an editor |
| More animations | 28 / 31+ patterns | 100+ | 0 in any readable file (3.5) | 72 ambient + 16 audio + trials | 12 trials, section 3 |
| More games | Snake, pellet chase | No | No | **7 action-game modes** (3D/2D counted separately), plus Rubik's | Two original ideas |
| Audio fundamentals | Simpler than Cubina | Done in the music software | Channel preview | **Strongest here** | Take features, not detection |
| Light transport | DNRGB | Art-Net etc. via Chromatik | DDP | UART + FastLED | **Skip** |

---

## 3. Animations, audio animations and games

### 3.1 What Cubina already covers

Checked against `TestDemo.cpp`, `TestDemoAudio.cpp` and the game registry in
`CubeSystem.cpp`. Families already present: solids and wireframes; planes; saddle, sine
and cavern surfaces; helices and streamers; arms and galaxies; explosions;
bouncing bodies; metaballs; rain and twinkle; fire, water and volcano; text and
icons; 3D fractals; equalizers; beat shells; corner waves; puddles.
Games: Tetris, Breakout and Snake (3D and 2D each), Asteroids 3D, Rubik's.

Families I did **not** find: flocking with neighbor rules, growth and
cellular automata, lightning, flight/tunnel, music-displaced thin surfaces,
tension-and-release builds, and negative-space hits (a lit field knocked dark).

### 3.2 Per project

**Cube Light** (10x10x10 and a real volume, so it transfers best)

| Pattern | Cubina status | Verdict |
|---|---|---|
| [`wavy-sheet`][cl-wavy] | Ambient Sine Wave exists; Waverly closes a cavern. Neither moves a thin sheet by frequency | **Take** |
| [`cloud`][cl-cloud] (storm) | Rain only | **Take** |
| [`rez-tunnel`][cl-rez], [`rail-grind`][cl-rail] | Not covered | Try one; viewing risk |
| `wander` (turns on beats) | Wild Mouse, ambient | Small variant |
| [`tv-static`][cl-tv] | Puddle Peak is close | Low |
| [`image-3d`][cl-img] | Icons only | Useful for the message page |
| [`audio-ripple`][cl-ripple] | Near-duplicate of Freqwave sphere | Take only its color rule (4.4) |
| `spectrum-discs`, `bar-eq` | Duplicate of Frequency Discs, GEQ | Skip |
| `orbit`, `spin-cube`, `double-helix`, `comet`, `rain`, `fireworks`, `bounce`, `rotating-planes`, `spiral`, `scan`, text | Covered or near-duplicates | Skip |
| [Pellet chase][cl-pac], Snake solver | Not covered | Genre and solver ideas (3.4) |

**hex-wall** (flat; ideas need a third dimension; [pattern guide][hx-pat])

| Pattern | Cubina status | Verdict |
|---|---|---|
| [`build`][hx-build] | Not covered | **Take** |
| [`cymatics`][hx-cym] | Not covered | **Take, rethought** |
| [`snowflake`][hx-snow] | Not covered | **Take, rethought** |
| [`murmuration`][hx-mur] | Chunchun follows a set path; it is not a flock | **Take** |
| `glass` (one band per pane) | Like the dropped Audio Merkaba if brightness-only | Only as a geometry idea |
| `bloom` (neighbor flood) | Distance waves exist | Low: a cube has no interesting corridors |
| `starfield` (still until tempo locks) | Not covered | Use the *rule* in other cards |
| `sun`, `ring-eq`, `megahex`, `bar-eq`, `prism` | Equalizer variants | Skip |
| `plasma`, `fire`, `tunnel`, `lattice`, `stripes` | Covered, or flat / too fine | Skip |

**Apotheneum** (surface-mapped: four 50-column walls and a cylinder)

| Pattern | What transfers | Verdict |
|---|---|---|
| [Re-Up][ap-reup] | Lit strands knocked dark on a hit, then refill | **Take** |
| [UFO Abduction][ap-ufo] | Beat-launched slabs that slow at center then speed out | **Take the motion curve** |
| [Come Up][ap-come] | A tide that fills, churns and changes color | Take, tied to song intensity |
| [Friend Zoned][ap-friend] | Rings that crack and shatter as they expand | Freqwave variant |
| [Origami][ap-ori] | Sheet folding away to show another layer | Maybe; near Hinge Dance |
| [Wet Geometry][ap-wet] | Reaction-diffusion growth | Too heavy as is; Crystal covers the family |
| [Boids][ap-boids], Murmuration | Flocking plus a predator | Same as hex-wall's |
| Lightning algorithms | Midpoint displacement | Use for Storm |
| Hyperspace, Space Bound Species, Tunnel Vision | Flight | Same trial as tunnel |
| Overtones | Like the discarded Pendulum Wave | **Skip** |
| Text, smiley, curtain, tiling, op-art and fine-line patterns | Need a large flat surface | Skip |

**Voxelite:** no animations in any readable file; see 3.5. Flowing morphing
shapes: Lava Lamp, Soap, Noise and Distance Field likely cover the description,
but I could not confirm against a video [inferred].

### 3.3 Overall ranking: new visuals

All are concepts to redraw with Cubina's own engines unless marked "MIT".

1. **Build and Drop** (audio, M). Each beat adds a block to an orderly stack;
   when low-end energy returns or the stack fills, it bursts outward.
   *Why:* visible cause and effect, and anticipation. Beat tracking must be decent;
   until then, count hits. Idle: one block pulses. Risk: a wrong drop trigger.
   *Audition:* trial card next to **Corner Burst**.
2. **Music Sheet** (audio, S-M, MIT). Thin horizontal surface; loudness sets wave
   height, bass a center bump, mids a cross wave, treble fine ripple. Keep treble
   coarse at 16 voxels. *Why:* three parts of the sound change three visible things
   in one shape. Reuse `sineWaveHeight()`. Idle: slow ripple. This differs from the deleted
   Audio Sine Wave, which masked *brightness*; this moves *geometry*.
   *Audition:* next to **Waverly**.
3. **Singing Cube** (audio, M). Light gathers where a sum of cosine products is
   near zero (the 3D version of sand on a vibrating plate). Smoothed pitch center
   selects the figure; volume thickens it; a strong hit turns it. *Why:* symmetric
   whole-volume shapes, and pitch finally has a readable home. Keep wave numbers at
   about 1-4 so shapes survive 16 voxels. Cosines factor by axis, so cost is small
   tables plus multiplies [inferred]. *Audition:* next to **Julia Volume**.
4. **Crystal** (audio, M). Grow a symmetric crystal one generation per counted
   beat; each layer keeps its birth color; melt from the tips when full.
   *Why:* a new family (growth) with slow memory of the music. About one to two
   bytes per voxel; fits the 8,192-byte arena if packed.
   *Audition:* after **Fractal Cavern**, audio version beside **Julia Volume**.
5. **Murmuration** (ambient and audio, M). 40-60 birds, colored by heading so a
   turn sends color through the flock; a strong hit is a hawk splitting it.
   *Why:* natural motion unlike any scripted path. 60x60 checks per step is
   manageable but must be benchmarked. Risk: your rule that chaotic particles
   hide the music, so let audio do only one thing (the hawk). *Audition:* next to
   **Chunchun**.
6. **Storm** (ambient and audio, M, MIT). Cloud at the ceiling, dark air, a bolt
   to the floor on a strong hit, and the cloud lit from inside. Bolts branch by
   midpoint displacement. *Why:* strong negative space; a hit is unmistakable.
   Risk: flashing, so cap the rate. *Audition:* next to **Puddle Peak**; ambient
   copy next to **Rain**.
7. **Knockout** (audio, S). Vertical strands lit in a soft texture; a kick darkens
   a patch, which refills. *Why:* the only response made from darkness. Light
   only a share of strands for power and to avoid a pegged look.
   *Audition:* next to **Bouncing Balls Audio**.
8. **Slow-center Slabs** (audio, S). Beat-launched slabs race in, hang at center,
   and race out, arranged so the crossing spans whole beats. *Audition:* next to
   **Freqwave**.
9. **Shatter Shell** (audio, S). Freqwave's sphere cracks with distance and throws
   embers. *Audition:* trial beside **Freqwave**; drop it if the difference is small.
10. **Tide** (audio, M). Water level follows *song intensity* over 20-60 s, with
    waves from hits. Depends on that feature. *Audition:* next to **Plasmoid**.
11. **Tunnel Flight** (audio, M, MIT). Shapes launched on the beat rush past.
    It has one good viewing axis, so rotate it slowly. Riskiest visually.
    *Audition:* next to **Freqwave**.
12. **Beat Mouse** (audio, S). Wild Mouse that turns corners on hits and speeds up
    with loudness. *Audition:* next to **Wild Mouse**.

**Added 2026-11-26 from the second pass ([MORE_SOURCES.md](MORE_SOURCES.md)).**
Placed in this ranking: Pond after Music Sheet (2a), Truchet after Storm (6a).

- **2a. Pond** (audio, M; MIT code available). A 16x16 water surface run by the
  wave equation. Each strong hit drops a stone where its band lives; rings
  spread, interfere and reflect from the walls; loudness sets the damping.
  About 2 KB for two float grids. Idle: an occasional slow drip.
  *Audition:* next to **Waverly**, then compare with Music Sheet; keep one,
  or both if they read differently on the cube.
- **6a. 3D Truchet maze** (ambient, S-M; idea from a [2D ISF shader][isf-tru]).
  Each 4x4x4 cell holds a randomly turned tile of quarter-circle tubes, and the
  tiles join into endless 3D pipes. Optional audio: a hit turns one tile so a
  path reroutes. *Audition:* next to **Pipes**.

**On your suspicion that interesting animations are nearly exhausted:** for
ambient geometry, mostly yes. Across well over 150 external patterns I found
about a dozen worth a trial, and most are *audio behaviors* or *simulations*
rather than new shapes. Audio meaning, interaction and games are not exhausted.

### 3.4 Games

1. **Attract mode for existing games** (M). Cube Light's [snake solver][cl-snake]
   plays when nobody does. Autonomous Tetris and Rubik's already exist; Snake
   would be new. A full path search over 4,096 cells needs care: plain 16-bit
   distance and queue arrays alone are 16 KB, double the shared arena.
2. **Original pellet-and-chaser game** (M). Cube Light shows the
   genre works in 3D: dim pellets, pursuers, wall bounce, autopilot. Design
   Cubina's own rules, look and name rather than recreating the arcade original.
   At 16 per axis use sparse pellet paths; a full field of 4,096 is tedious and opaque.
3. **Two-player light-trail duel** (S-M, my idea, prompted by Apotheneum's many
   colliding snakes). Party-friendly, and it reuses Snake's movement.
4. **Direction hint** (S, MIT idea). Flash the face you are steering toward;
   solves the six-direction problem for newcomers.

### 3.5 Voxelite: what can actually be taken

Checked 2026-11-26, read only. Nothing was run, and TouchDesigner was not used.

1. **License:** both repositories are MIT ([voxelite-td][vx-lic],
   [cables-ops][vc-lic]). Copying is allowed with the notice.
2. **TouchDesigner files** (`example.toe`, `example.19.toe`, five `.tox`
   components, 1.5 KB to 880 KB): **not readable.** Their bytes are
   indistinguishable from random (about 8 bits of entropy per byte), have no
   readable strings, and no compressed streams were found at any of the first
   4,096 offsets. Opening them needs TouchDesigner itself, which the owner has
   ruled out. Any GLSL or Python stored inside them is therefore out of reach.
   [code check; their internals not inferred]
3. **Plain files** (all of them, across the full history: 22 commits on `main`,
   plus the `docs` branch):
   - Three GLSL shaders for **voxelization**: weighted points are summed into the
     26x40x26 voxel grid, and a "saturation limit" divides the sum so crowded
     voxels keep their color instead of going white ([help][vx-help]).
   - Five short TouchDesigner Python callbacks: sensor scaling (ultrasonic
     3-60 cm to 0-1, rotary limit/loop modes), a MIDI stand-in, a reset button,
     audio device selection.
   - Docs, a hex mask image, and in cables-ops one DDP sender for the cables.gl tool.
4. **No animation code exists in either repository at any commit.** The repo is
   a kit for guest animators; the show's animations are not published.
5. **Verdict: concept only, in practice.** The one idea worth having is the
   saturation-limit blend (a few lines, MIT, so it may be copied): it addresses
   Cubina's known problem of overlapping colors turning white. Audition it in a
   particle routine as an alternative to additive and strongest-color blending.
   The sensor scaling ideas suit the proximity sensor (5.7). DDP: skip.

---

## 4. Audio fundamentals

### 4.1 Their approach versus Cubina's

| | Cubina | Cube Light / hex-wall | Apotheneum | Synesthesia (VJ) |
|---|---|---|---|---|
| Spectrum | 16 bands, 512 FFT, 8 ms hop | 8 octave bands, about 23 ms | No pattern reads the audio meter (source searched) | 4 groups plus full texture |
| Level | Calibrated, slow AGC | Per-band floor and peak | Set in Ableton | Normalized |
| Hits | 3 groups, log flux | Bass threshold | External pulse | 5 hit signals |
| Tempo | Autocorrelation + kick grid + arbiter, phase | Median bass interval, no phase | Tap or sequencer beats | BPM, confidence, beat clocks |
| Measured | **Yes, vs librosa** | Not found | Not found | Not published there |

**Cubina's detection is ahead of every readable codebase here.** Do not replace
it with any of theirs. [Cube Light's detector][cl-audio] is a bass threshold and
[median interval][cl-bpm]; it has no beat phase. Its per-band normalization
makes every band look lively but erases true spectral balance, which would break
your reproducibility rule.

### 4.2 The Apotheneum surprise

Its patterns deliberately **do not** read live audio levels. Their guide says the
built-in meter has no AGC, so looks change with volume; they follow the music in
Ableton and send `Level` and `Pulse` over OSC ([guide][ap-audio],
[code][ap-param]). The patterns also use a *pseudo-spectrum*: one level plus slow
drift per band. Much of the show is timed to known tracks by Vezér, DAWs and MIDI
([generator][vz]). So what you admired is largely **composition with the music
known in advance**, not better listening. Cubina cannot copy that with a live
Bluetooth feed, but two ideas transfer: scripted cues for a favorite song, and
separate "level" and "event" inputs.

### 4.3 FLAG: could help the current tempo and hit work

Each is an experiment for `audio_replay` + `score_rhythm.py`, not a known fix.

1. **Hit recall: the group average may be diluting hits.** `HitDetector` averages
   rise over all bands in a group and requires 1.4. A kick that lifts two of four
   low bands by 10 dB scores about 1.15 and is rejected. *Test:* mean of the top
   two bands (or a soft maximum) in each group. [inferred from Cubina code]
2. **Hit recall: compare against two hops back.** Windows overlap 50%, so an
   attack's rise can be split across two 8 ms differences. *Test:* subtract the
   value two hops earlier; optionally the max of neighboring bands, which is the
   "SuperFlux" idea from published onset work. [inferred; general knowledge]
3. **Off-beat bass: score the click together with the low rise.** Your own
   next idea; nothing in these projects contradicts or solves it.
4. **Downbeat: manual tap first.** Chromatik's [BandGate][lx-gate] can tap the
   tempo from a detected band, and Apotheneum's [TempoTap][ap-tap] sends an
   *absolute position in the phrase*, so one lost message repairs itself. A
   "tap = beat 1" button gives true bars now, and labels for tuning a detector.
5. **Every Nth beat as a shared gate.** hex-wall's [`BeatGate`][hx-gate] counts
   1/2/4/8 beats. Put the count in the shared frame so routines agree.
6. **Real beat tracker.** None of these projects has one. BTrack is the known
   candidate for ideas, but [a listing][bt] says GPL-3.0, so concepts only for MIT
   Cubina; I did not verify its license file.

### 4.4 Worth taking

1. **Section intensity, measured before AGC** (S-M). Compare about 2 s loudness
   with a 30-60 s reference and send one byte. Directly addresses breakdowns that
   AGC lifts. Synesthesia's [`syn_Intensity` and `syn_FadeInOut`][sn] are the model.
2. **Presence per group** (M). A slow "is this part of the music present" signal,
   separate from level and hits. Start with mids as the vocal stand-in: sustained
   energy above its own long-term floor and not percussive. It is *presence*, not
   vocal recognition. Synesthesia documents the behavior, not its algorithm.
3. **Music clocks** (S, render side). A phase that advances faster when a band is
   strong ([`syn_BassTime`][sn]). Motion speeds up without jumping. Also
   `BPMTwitcher`: eased movement from beat to beat.
4. **Pitch center** (S). Needed for Singing Cube and Freqwave color. hex-wall
   smooths it over 1.5 s; Cube Light colors rings by bass/mid/treble balance.
5. **Field listening log** (M). [`ListenLog`][hx-listen] keeps every frame for
   about 18 s and one summary per second for 4 minutes in about 14 kB, with
   `listen.py` to review it. Log raw features *before* smoothing and AGC. Put it
   on the console board; the command board has no room.
6. **Soft silence knee** (S). Cube Light [fades between half and full
   threshold][cl-gate] to avoid stutter. Only if gate chatter is still visible.

Protocol cost: items 1, 2 and 5 need a version bump and both boards flashed.
Batch them with the on/off-beat flag into one v6.

### 4.5 Which Synesthesia: settled

**Settled by the owner (2026-11-26):** Bruce meant [**Synesthesia**][sn-home],
the commercial VJ software (80 built-in scenes, MIDI/OSC, a shader format)
[site]. The [SyNEThesia repository][sy], a 2018 TensorFlow research project,
is dropped from consideration. Synesthesia's scenes are proprietary shaders
that need a computer; only its documented audio ideas are kept (4.6).

### 4.6 Ideas from Synesthesia and Ableton that run on our own boards

Rule: each runs on the command board, render board, console board or a phone.
Ideas only; no code or software is taken. Sources: Synesthesia's [audio
features][sn]; Apotheneum's [Ableton workflow][ap-audio], [TempoTap][ap-tap]
and Vezér [show playlists][vz].

**From Synesthesia**
1. **Intensity and fade-in/out** (command board): slow measures of how strong
   the song is now and whether music is starting or ending. For breakdowns.
2. **Presence per group** (command board): "bass/mids/treble is present now",
   separate from level and hits. Mids as the vocal stand-in.
3. **Music clocks** (render board): a phase that runs faster when a band is
   strong, so motion speeds up without jumps.
4. **Eased beat clock** (render board): moves quickly to each beat, then rests.
   Cubina's `beatAngle`/`beatPulse` are close; this is a third shape.
5. **Toggle and random value on each beat** (render board): flips or new random
   choices that change only on beats.
6. **Level history** (render board): a short ring of recent levels for trails.
   Funky Plank already does this privately; share it.
7. **Presets, favorites, playlists, hotkeys** (console board and phone).

**From Ableton and Apotheneum's show workflow**
1. **Separate "level" and "pulse" inputs** with each routine deriving its own
   envelopes. Cubina's audio frame already mostly works this way; keep it so.
2. **Measure before the volume stage.** Their follower sits before the master
   fader; Cubina's equivalent is calibration plus a pre-AGC intensity.
3. **Tap tempo and "beat 1" tap** (phone button or a cube button), with an
   absolute position in the phrase so a missed tap repairs itself.
4. **Count beats and bars** (every 2nd/4th/8th beat).
5. **Cue sheets and show playlists** (console board): looks per song section,
   started by a phone tap at song start, plus an intro "waiting room" look and
   fades between entries. Without a computer there is no song clock, so cues
   follow the tap and tempo, not exact timing.
6. **One "wow" macro knob** on the phone, standing in for a MIDI controller.

**Skipped because they need a computer:** Ableton's envelope followers
themselves, OSC from a DAW, Vezér timelines, MIDI controllers over USB, Syphon
and NDI video, and Synesthesia's shader scenes.

---

## 5. Systems: architecture and costs

### 5.1 Where WiFi should live

From the ELF files already on disk (2026-11-24/25 builds):

| | Static RAM | App size | Conclusion |
|---|---|---|---|
| Command board | **121,716 bytes** (about 124,500 available) | 785 KB | No realistic room; it also shares Bluetooth radio time |
| Render board | 52,452 bytes | 803 KB | Might fit, but risks frame timing |

hex-wall's [lessons][hx-learn] show the render-board risk: requests froze frames
19-98 ms when web and rendering shared a loop, flash access during LED output
scrambled pixels, and free-memory figures misled. Its driver is different from
Cubina's, so this is a warning, not proof.

**Recommendation: a third ESP32-S3 "console board"** (roughly $10-15, my estimate).

```mermaid
flowchart LR
    PHONE[Phone / laptop browser] <-->|WiFi| CON[Console board]
    CON -->|UART requests| CMD[Command board]
    CMD -->|protocol v6+| REN[Render board]
    REN -->|status, names| CON
```

- The command board stays the authority, so modes and revisions still work.
- Its RX pin 14 is defined and the render-to-command return is optional; confirm
  it is free on your wiring before choosing it.
- Losing the console board must change nothing on the cube.
- Cost: M for "next/hold/brightness/pick", L for the whole console.

### 5.2 Console

1. Borrow from Cube Light (MIT): [parameter specs][cl-spec], [preset
   format][cl-preset], weighted shuffle, curated lists, [guest mode][cl-guest],
   and optional [knob modulation][cl-mod]. It is a useful starting point, but
   the page is about 63 KB of HTML tied to his API and one board, so **borrow the
   structure and JSON shapes, not a straight clone**.
2. Cubina's `TestDemo` already has order, shuffle, weights, hold and duration.
   Missing: runtime edits, names, persistence and parameters. I saw nothing
   showing those decks came from WLED (the palettes and several effects did).
3. Parameter table: start from `Audio::Controls`, which `render_replay --set`
   already names. Ambient settings can follow one family at a time.
4. Palette control: one optional global palette, only where a routine opts in.
   Keep intentional fixed colors.
5. Topology: show it, do not edit it. Cube Light's wiring solver assumes its
   strand layout; Cubina's spacers and two cubes make runtime topology
   risky for little benefit. WiFi settings yes.
6. Security: change the default hotspot password, separate guest from owner, and
   never put pairing or updates behind guest access.

### 5.3 Simulator

How far today's tools go: `render_replay` already compiles the **real** audio
routines with real FastLED on the Mac, and `audio_replay` runs the real analysis.
Missing: saved voxels, a picture, ambient scenes, games, live input.

1. **Step A (S-M):** save each frame's RGB; a small three.js page plays it beside
   the song. Any audio routine, any song, reproducible.
2. **Step B (M):** add the ambient deck and games to the host build.
3. **Step C (M-L):** WebAssembly. Catch: Cube Light's patterns are "draw one
   frame" functions; Cubina's routines are **loops that block in `showCube()`**
   and exit by exception. Run them in a Web Worker that waits at each frame
   (or use Emscripten's Asyncify), with exceptions on. That avoids rewriting effects.
4. Audio input: file, [shared tab or microphone][cl-simaudio], or synthetic beat.
   Run Cubina's own analysis in WASM, not a JavaScript imitation.
5. Limits: screens exaggerate subtle brightness and hide occlusion; Apotheneum's
   [simulation notes][ap-sim] advise bigger shapes and slower motion than looks
   right on a monitor. Final judgment stays on the cube.
6. Apotheneum also [renders patterns headlessly to image sheets][ap-head], which
   suits automated before/after checks.

### 5.4 Message page

1. **On the playa:** join Cubina's hotspot, page opens, type, pick color and icon,
   see the simulated result, submit. No internet needed.
2. **Elsewhere:** a small hosted page with a queue; the cube *asks* for new
   messages. Never expose the cube to the internet.
3. Must have: length limit, allowed characters only, rate limit, owner approval
   or a "pause messages" switch, expiry. `Letters` treats backticks as icon codes,
   so public text must be cleaned first. Messages can contain personal data; keep
   them briefly.
4. Needs: one text packet, a runtime string buffer, one "Guest message" card.
5. Effort: M locally once the console exists, L with hosting and moderation.
   Cube Light's text endpoint is a reference; no project has a designer or queue.

### 5.5 Mobile app

Skip a native app. A phone web page covers it with no store, accounts or
updates. Revisit only if you need phone Bluetooth or background control.

### 5.6 Controllers

Others have **not** gone further than Cubina: a phone pad exists, and the
wireless cube-shaped remote is [a plan][cl-ctl]. The easy win is in the library
you already use. Its header exposes the right stick, analog triggers, motion
sensors, rumble, controller lights, battery, mice, keyboards and balance boards;
Cubina maps one stick and digital buttons for two players.

1. Player light colors and a low-battery warning (S).
2. Rumble on events (S-M; needs a render-to-command return message).
3. Right stick and analog triggers (S-M; protocol change; Asteroids gains most).
4. Phone pad (M, after the console); good for guests, slower than a gamepad.
5. Four players: check the compiled device limit and packet size first.
   Supported models: verify in Bluepad32's list rather than assume.

### 5.7 Time-of-flight

No project has a camera. Voxelite's stations have [buttons, dials and two
sky-facing ultrasonic sensors][vx-sens] at about 10 Hz. Cubina is ahead: a
16x16x16 occupancy packet and a renderer exist, but the default source returns no
data and the "Depth" button is now Hold.

1. Start with an 8x8 ranging sensor (VL53L5CX class, my suggestion): hand height
   pushes a surface or scatters a flock. M.
2. A true depth camera needs a Pi or laptop, then the existing packet. L.
3. Raw green occupancy is a demo, not art; plan a response (ripple, repel, paint).

### 5.8 Third-party contributions

Voxelite opens its canvas to [guest animators][vx-site] [site] and Apotheneum runs on many
contributors, but both use big desktop tools. For a solo owner:

1. **Remix:** knobs, palette, save, share a link. hex-wall's ["copy
   link/cue"][hx-web] is the model. Cheap once parameters exist.
2. **C++ in the simulator**, then a pull request. Documentation plus Step C.
3. **No visual programming editor.** Large cost, few users.

### 5.9 There may be more

1. **Power limiter** (S, MIT): [estimate current and scale the frame][cl-power].
   Measure your LED current; do not reuse its numbers. FastLED has a built-in
   limiter too, but check that its model handles parallel outputs and spacers.
2. **Crash breadcrumbs** (S): last scene, reset reason, uptime, lowest free RAM.
3. **Cue sheets for favorite songs** (M): [hex-wall shows][hx-shows] set the look by
   section while live audio moves it. Measured there at about 45 ms over WiFi;
   fine for sections, not beats.
4. **Scene transitions** (M): cuts are abrupt today. Fade, wipe or dissolve from
   the last frame; a full copy is 12,288 bytes, more than the arena.
5. **Shared wow/surprise control** (S): Apotheneum gives [every pattern in one
   family the same leading knobs][ap-param].
6. **Wireless update of the console board** only. Leave the other two on USB.
7. **Auto-pick looks by music** (L, later): hex-wall has [a design][hx-pred], not built.
8. **Home Assistant** (S-M): free-standing nicety at home; not for the playa.

---

## 6. Item ledger

Effort: S = a day or so, M = several days, L = weeks. Rough, solo.
"Fit" is ESP32 fit.

| Item | Source | Benefit | Effort | Fit | Risk | Take |
|---|---|---|---|---|---|---|
| Simulator A/B | [sim][cl-sim] | Tune without flashing | M | Host | Low | Code OK (MIT) |
| Simulator C | [bridge][cl-bridge] | Browser preview | M-L | Browser | Blocking loops | Code OK |
| Console board | [firmware][cl-main] | Control, guests | L | New S3 | Scope | Code OK, mostly structure |
| Presets/playlists | [presets][cl-preset] | Curated sets | M | Console flash | Sync with deck | Code OK |
| Parameter table | [specs][cl-spec] | One source of knobs | M | Good | Gradual migration | Code OK |
| Modulators | [cube_mod][cl-mod] | Living presets | S | Good | Too much motion | Code OK |
| Message page | no whole source | Delight | M-L | Console + host | Moderation | Own work |
| Intensity/presence | [docs][sn] | Breakdowns, mids | M | Small | Tuning | Idea only (proprietary) |
| Music clocks | [docs][sn] | Smooth reactivity | S | Trivial | Low | Concept |
| Listening log | [hex_listen][hx-listen] | Field debugging | M | Console RAM | Storage | Concept (NC-SA) |
| Tap/phrase | [TempoTap][ap-tap] | True bars now | S | Trivial | Human error | Concept (NC) |
| Beat gate | [BeatGate][hx-gate] | Consistent counts | S | Trivial | Low | Concept (NC-SA) |
| Build and Drop | [build][hx-build] | Tension/release | M | Good | Drop trigger | Concept (NC-SA) |
| Music Sheet | [wavy][cl-wavy] | Readable wave | S-M | Good | Treble too fine | Code OK |
| Pond | [ripple tank][zr-ripple] | Hits combine visibly | M | Good, about 2 KB | Overlaps Music Sheet | Code OK (MIT) |
| Truchet maze | [ISF][isf-tru] | New look family | S-M | Good | Busy at 4x4x4 tiles | Idea; check that file's credit before copying |
| Singing Cube | [cymatics][hx-cym] | Pitch made visible | M | Good with tables | Pitch noise | Concept (NC-SA) |
| Crystal | [snowflake][hx-snow] | New family | M | Good if packed | Fills solid | Concept (NC-SA) |
| Murmuration | [hex][hx-mur] | Natural motion | M | Benchmark | Chaos | Concept (NC-SA) |
| Storm | [cloud][cl-cloud] | Clear hits | M | Good | Flashing | Code OK |
| Knockout | [ReUp][ap-reup] | Dark response | S | Good | Power | Concept (NC) |
| Slow-center Slabs | [UFO][ap-ufo] | Motion quality | S | Good | Like Bounce | Concept (NC) |
| Shatter Shell | [FriendZoned][ap-friend] | Freqwave variety | S | Good | Too subtle | Concept (NC) |
| Tide | [ComeUp][ap-come] | Song-scale arc | M | Good | Needs intensity | Concept (NC) |
| Tunnel Flight | [rez][cl-rez] | New family | M | Good | One viewpoint | Code OK |
| Beat Mouse | [wander][cl-wander] | Cheap trial | S | Good | Near-duplicate | Code OK |
| Snake autopilot | [snake][cl-snake] | Attract mode | M | RAM tight | Search cost | Code OK |
| Original chase game | [genre reference][cl-pac] | New game | M | Good | Readability | Concept: own design |
| Trail duel | own idea | Party game | S-M | Good | Low | Own work |
| Controllers | Bluepad32 header | Better games | S-M | Present | Protocol | Use existing library |
| Proximity input | [stations][vx-sens] | Interaction | M | I2C | Calibration | Concept (their Python only runs inside TouchDesigner) |
| Saturation-limit blend | [vox_elize][vx-help] | Fewer white overlaps | S | Good | Dimmer crowds | Code OK (MIT), a few lines |
| Power limit | [power][cl-power] | Safety | S | Small | Wrong constants | Code OK |
| Song cues | [shows][hx-shows], [Vezér][vz] | Composed moments | M | Console | No song clock | Concept (NC-SA / no license) |

"NC" / "NC-SA" = the license's noncommercial terms do not fit an MIT project.
Independently written effects based on general ideas (flocking, automata,
standing waves) are the safe path. This is not legal advice.

---

## 7. What Cubina does better, and what to skip

**Better in Cubina**
1. Measured audio quality: replay, references, scores, calibration profiles.
2. Beat phase, three hit groups, silence handling and AGC in one system.
3. 4,096 true voxels with antialiased shared geometry and a particle engine.
4. Breadth: 72 enabled ambient scenes, plus real gamepad games.
5. Clean separation: two boards, checked protocol, stable frames, regression tests.

**Tempting, but skip**
1. Cloning Cube Light's firmware or audio analysis wholesale.
2. A neural visualizer on-chip; anything that needs a computer at the cube.
3. Chromatik, TouchDesigner, Ableton or Synesthesia at the cube (owner rule).
4. **DMX/DDP/Art-Net:** not worth it. The only good case, a laptop driving the cube
   live, does not serve your goals, and the simulator gives preview without it.
5. Porting Apotheneum's surface patterns; two-dimensional shader scenes.
6. More equalizers. The deck has enough ways to draw sixteen bands.
7. Runtime topology editing, native app, visual programming editor.
8. Per-band auto-normalization: lively, but not reproducible.

---

## 8. Draft roadmap (after audio tuning)

Re-ranked 2026-11-26: Cube Light code first; ideas from the others written fresh.

| Phase | Work | Depends on | Done when |
|---|---|---|---|
| 0. Finish audio | Section 4.3 tests 1-2; intensity and presence (4.6); one protocol v6; hardware check of current commits; remove OLD path (frees command RAM) | Parent session | Scores improve, owner approves |
| 1. See it (Cube Light code) | Simulator A, then B; power limiter; health report | None (A can start now) | Any card plays on screen with a song |
| 2. Audition, code first | Music Sheet, Pond and Storm (MIT code), saturation-limit blend (Voxelite code); then Build and Drop, Truchet maze, Singing Cube, Crystal, Murmuration, Knockout (written fresh) | 1 saves time; features from 0 | Each kept or dropped, one trial at a time |
| 3. Knobs (Cube Light code) | Parameter table; presets and playlists in the simulator | 1 | A preset saves and reloads |
| 4. Console (Cube Light code) | Third board: pick/next/hold/brightness, then presets, playlists, guest mode, beat-1 tap, field recorder | 3, wiring | Works with no internet; cube unaffected if unplugged |
| 5. Guests | Local message page, phone pad, phone "wow" knob; hosted page last | 4; WASM for preview | A stranger succeeds without help |
| 6. Play | Controller extras, trail duel, Snake autopilot (Cube Light code), proximity sensor | v6+; return link for rumble | Party-tested |
| 7. Share and shows | Simulator C in public, remix links; cue sheets on the console | 1-4 | One outside contribution; one cued song |

If Burning Man is the deadline, do 0, 1, the best of 2, and a minimal 4, with
power and health first.

---|---|---|---|
| 0. Finish audio | Section 4.3 tests 1-2, intensity, presence, tap; one protocol v6; hardware check of current commits; remove OLD path (also frees command RAM) | Parent session | Scores improve, owner approves |
| 1. See it | Simulator A, then B; power limit; health report | None (A can start now) | Any card plays on screen with a song |
| 2. Audition | Build and Drop, Music Sheet, Singing Cube; then Crystal, Murmuration, Storm, Knockout | 1 saves time; features from 0 | Each kept or dropped, one trial at a time |
| 3. Knobs | Parameter table; presets and playlists in the simulator | 1 | A preset saves and reloads |
| 4. Console | Third board: pick/next/hold/brightness, then presets, guest mode | 3, wiring | Works with no internet; cube unaffected if unplugged |
| 5. Guests | Local message page, then phone pad; hosted page last | 4; WASM for preview | A stranger succeeds without help |
| 6. Play | Controller extras, trail duel, autopilot, proximity sensor | v6+; return link for rumble | Party-tested |
| 7. Share | Simulator C in public, remix links, contributor guide | 1-3 | One outside contribution |

If Burning Man is the deadline, do 0, 1, the best of 2, and a minimal 4, with
power and health first.

---

## 9. Assumptions, gaps and questions

**Corrections to the starting notes**
- [Apotheneum's site][ap-site] says 26,560 nodes; its README says 13,280 (likely counting
  back-to-back pairs differently). 40 ft cube and 30 ft cylinder confirmed.
- It *does* have haptics: servo motors in a 24 ft hexagonal bed [site].
- Voxelite: 20,000+ LEDs, after a [2,877-LED prototype][vx-site] [site]; [tybot.ca][vx-home] and the [builder's forum thread][vx-forum] agree. Output volume is
  26x26 wide and 40 tall with a hexagonal mask [code]. I found no support either
  way for "small pixels mute it"; additive points per voxel are weighted to avoid
  early saturation.
- Cube Light is 10x10x10 with 28 registered patterns (including tools), and
  *does* use seed pixels. It calls its sparse look an advantage.
- Cubina's docs say protocol v4 in one place; source is v5. Its test and board
  facts here come from source and files on disk.

**Gaps**
- No videos of Apotheneum or Voxelite watched. Voxelite's TouchDesigner files
  cannot be read without TouchDesigner (3.5); Chromatik projects' modulation
  contents were not fully decoded.
- tybotlabs repositories enumerated: `cables`, `cables-ops`, `cables_docs`,
  `github-issue-in-code`, `voxelite-td`. Only `voxelite-td` and `cables-ops` are
  relevant; the forks and the utility were not read.
- Apotheneum's 100+ pattern files were surveyed by headers and parameters; only
  selected ones were read further. A hidden gem could have been missed.
- Cube Light's main effects, audio, simulator and console paths were read; not
  every line of its 2,500-line main file.
- No frame-time measurements for any proposal. Dollar and effort figures are guesses.

**Questions for the owner**
1. Is a third small board acceptable, or must it be two?
2. Where must the message page work first: playa hotspot or the internet?
3. Should messages need your approval before showing?
4. Are MIT terms important to keep, and might Cubina ever earn money? (This
   decides whether noncommercial code is off limits.)
5. Is a manual "beat 1" tap acceptable as a bridge, and from a phone or a button?
6. From where do people view Cubina, one side or all around? (Decides Tunnel.)
7. Which comes first for you: new looks, or the console?
8. What power supply rating should the limiter protect?


---

## What changed on 2026-11-26

1. **Synesthesia settled:** Bruce meant the commercial VJ software. The
   SyNEThesia repository is dropped from the tables, 4.5 is marked settled, and
   the question to the owner is removed.
2. **No computer, no commercial software:** new section 4.6 lists only
   Synesthesia and Ableton ideas that run on Cubina's boards, a console board or
   a phone, and names what was skipped.
3. **Voxelite checked again (3.5):** its TouchDesigner files cannot be read
   without TouchDesigner; no animation code exists in either repository at any
   commit. Verdict: concept only, except a few MIT lines for a
   saturation-limit blend, now a small audition.
4. **Top 10 re-ranked** toward Cube Light's code: the console and parameter table
   moved up, as did Music Sheet, the power limiter and Storm (all Cube Light
   code). Build and Drop dropped from 7 to 10 and Singing Cube left the top 10,
   because they are ideas only.
5. **Roadmap re-ordered** the same way: code-based work first in each phase,
   tap and recorder in the console phase, cue sheets last.
6. **Second research pass added** ([MORE_SOURCES.md](MORE_SOURCES.md)): Pond enters
   the top 10 at 7 (MIT code), pushing Build and Drop just outside; the 3D
   Truchet maze joins the visual ranking, ledger and audition phase.

[ap-site]: https://www.anthonyfieldman.com/architecture/apotheneum-ca9sp
[vx-site]: https://signals.digibc.org/digibc_projects/voxelite/
[vx-home]: https://tybot.ca/
[vx-forum]: https://talk.vanhack.ca/t/voxelite-a-volumetric-light-sculpture/16079
[bt]: https://kandi.openweaver.com/c++/adamstark/BTrack
[zr-ripple]: https://github.com/zranger1/PixelblazePatterns/blob/3d276450f59b40a187e9b427ac9682b3fa80e895/2D_and_3D/rippletank-stargate-2D.js
[ct-waves]: https://github.com/simmsb/cube-thing/blob/6d930ea6a98c5223c728bae44f4e8fec4829460e/src/animations/waves.rs
[isf-tru]: https://github.com/Vidvox/ISF-Files/blob/395072d48b3ce7351ccb20a5fda54470591324df/ISF/Truchet%20Tile.fs
[cl]: https://github.com/organisciak/cube-light/tree/d813f07297574226d81430f5bfce7a387b0dde6b
[cl-lic]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/LICENSE
[cl-sim]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/simulator/README.md
[cl-bridge]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/simulator/wasm/bridge.cpp
[cl-simaudio]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/simulator/web/audio.js
[cl-wavy]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_wavy_sheet.cpp
[cl-cloud]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_cloud.cpp
[cl-rez]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_rez_tunnel.cpp
[cl-rail]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_rail_grind.cpp
[cl-tv]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_tv_static.cpp
[cl-img]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_image3d.cpp
[cl-ripple]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_audio_ripple.cpp
[cl-pac]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_pacman3d.cpp
[cl-snake]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_snake3d.cpp
[cl-wander]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_wander.cpp
[cl-audio]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/cube_audio.cpp#L16
[cl-bpm]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/cube_audio.cpp#L59
[cl-gate]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/src/audio_capture.cpp#L176
[cl-spec]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/cube_param_specs.h
[cl-preset]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/src/cube_presets.h
[cl-guest]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/src/main.cpp#L1312
[cl-main]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/src/main.cpp
[cl-mod]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/src/cube_mod.h
[cl-ctl]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/docs/controller-plan.md
[cl-power]: https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/cube_power.cpp
[hx]: https://github.com/organisciak/hex-wall/tree/70d03c0b4392d0a6304c2cb8556c2836b6768667
[hx-lic]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/LICENSE
[hx-pat]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/docs/patterns.md
[hx-build]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/firmware/lib/core/pat_build.cpp
[hx-cym]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/firmware/lib/core/pat_cymatics.cpp
[hx-snow]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/firmware/lib/core/pat_snowflake.cpp
[hx-mur]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/firmware/lib/core/pat_murmuration.cpp
[hx-gate]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/firmware/lib/core/hex_pattern.h#L92
[hx-listen]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/firmware/lib/core/hex_listen.h#L34
[hx-learn]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/LEARNINGS.md
[hx-web]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/docs/webapp.md
[hx-shows]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/docs/shows.md
[hx-pred]: https://github.com/organisciak/hex-wall/blob/70d03c0b4392d0a6304c2cb8556c2836b6768667/docs/visual-predictor.md
[ap]: https://github.com/Apotheneum/Apotheneum/tree/c7a0e8847edec829346381b1b6c732717899e206
[ap-lic]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/LICENSING.md
[ap-audio]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/docs/audio-modulation.md
[ap-head]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/docs/headless-rendering.md
[ap-param]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/piemonte/ParameterPattern.java
[ap-reup]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/piemonte/ReUp.java#L25
[ap-ufo]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/piemonte/UFOAbduction.java#L32
[ap-come]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/piemonte/ComeUp.java
[ap-friend]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/piemonte/FriendZoned.java#L38
[ap-ori]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/piemonte/Origami.java#L28
[ap-wet]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/thesilveresa/WetGeometry.java#L227
[ap-boids]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/doved/patterns/Boids.java#L32
[ap-tap]: https://github.com/Apotheneum/Apotheneum/blob/c7a0e8847edec829346381b1b6c732717899e206/src/main/java/apotheneum/doved/modulators/TempoTap.java#L87
[ap-sim]: https://github.com/Apotheneum/Apotheneum/wiki/Simulation-Principles
[vz]: https://github.com/Apotheneum/VezerGenerator/tree/bd7126a3cbb99a4fd47f56e3a9ef54f033319459
[lx]: https://github.com/heronarts/LX/tree/a950c548db00b1d3b72db3b5ac4a80f2b8519415
[lx-lic]: https://github.com/heronarts/LX/blob/a950c548db00b1d3b72db3b5ac4a80f2b8519415/LICENSE
[lx-gate]: https://github.com/heronarts/LX/blob/a950c548db00b1d3b72db3b5ac4a80f2b8519415/src/main/java/heronarts/lx/audio/BandGate.java#L180
[sy]: https://github.com/RunOrVeith/SyNEThesia/tree/0ef5de759b4bf74cb318fc5e6e9be64520b8faf5
[sn]: https://app.synesthesia.live/docs/ssf/audio_uniforms.html
[sn-home]: https://synesthesia.live/
[vx]: https://github.com/tybotlabs/voxelite-td/tree/d25b5522892b7cd657c4b4188ef024d3f36360d0
[vx-lic]: https://github.com/tybotlabs/voxelite-td/blob/d25b5522892b7cd657c4b4188ef024d3f36360d0/LICENSE
[vx-help]: https://github.com/tybotlabs/voxelite-td/blob/d25b5522892b7cd657c4b4188ef024d3f36360d0/vox_elize/help.md
[vx-sens]: https://github.com/tybotlabs/voxelite-td/blob/d25b5522892b7cd657c4b4188ef024d3f36360d0/vox_sensors/sensors.md
[vc]: https://github.com/tybotlabs/cables-ops/tree/9e4aebc831613f16b590d18bac3e82b6fd8a6199
[vc-lic]: https://github.com/tybotlabs/cables-ops/blob/9e4aebc831613f16b590d18bac3e82b6fd8a6199/LICENSE
