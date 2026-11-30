# Cubina roadmap from four external projects

**Build the management and preview foundation first after the current audio tuning.** Cube Light demonstrates that pattern parameters, presets, playlists, a phone console and a browser preview can share one vocabulary. Cubina already has curated decks, multiple physical layouts and a deterministic host renderer. Those are the starting point.

| Priority | Contribution and upstream evidence | Cubina gap and recommended first test | Effort / dependency |
| --- | --- | --- | --- |
| 1 | Cube Light's typed effect catalog, portable preset documents and playlist controls | Expose stable IDs for a small representative group. Round-trip existing TestDemo choices including shuffle/dwell, variant rules and palettes. Run malformed/old preset and power-cycle tests | Medium. Requires a shared schema and explicit owner of persistence |
| 2 | Cube Light's real-engine WASM preview, Apotheneum fixture views, Voxelite physical preview | Begin with Cubina's real replay loop exporting logical RGB. Preview one ambient and two audio families, scrub the same timestamp against replay metrics, display both canvases, and add physical and diagnostic views | Medium for host-backed preview. Higher for portable WASM, all effects and browser live audio |
| 3 | Cube Light's phone console, access point, station setup and calibration wizard | Owner playback/status first, then settings and safe topology commissioning. Start with existing hardwired profiles plus map verification. Run audio/gamepad/UART timing tests while fetching status and editing a preset | Medium/high. Wi-Fi placement should be chosen after measured coexistence and task-load trials |
| 4 | Cube Light local text command and guest workflow | Make the message builder preview through the real Cubina text renderer. Use a short bounded submission queue, accept/reject/pause controls, length and rate limits, and return to the prior mode after a message | Medium on local Wi-Fi. Remote event submissions need an internet path or later on-site sync |
| 5 | Cube Light portable game inputs and attract mode | Prototype a phone controller with one existing Snake or Breakout card. Keep Bluetooth gamepads through the existing normalized interface. Verify held/released state and recover when the phone disconnects | Medium. Controller support requires a measured device matrix |
| 6 | Apotheneum clean upstream level/pulse, Cube Light independent band floor/peak | Use the replay suite to test an alternate display-band envelope and gain robustness. Consider an optional pre-fader or trusted external cue input for controlled performances | Low/medium for offline A/B. Production DSP change only with improved results |
| 7 | Apotheneum modulation mapping and Voxelite's authoring workflow | Save a preset with a bounded modulation binding on one declared parameter. Import/export the preset and preview the exact target curve. Add contributor C++ examples and regression fixtures | Medium. Depends on the parameter schema and preview |
| 8 | Cubina's own unfinished depth path, informed by Voxelite sensor input testing | Feed synthetic moving occupancy then recorded depth into the existing contract. Next choose a camera and measure calibration, range, dark/bright scene performance and end-to-end latency | Medium/high. Camera choice and installation distance are independent investigations |
| 9 | Voxelite weighted saturation handling | A/B a normalized overlap option in one particle or field effect. Compare distinct color retention and ESP32 draw time against additive and strongest-whole-hue implementations | Low for one effect, higher if per-voxel multi-channel accumulators or extra buffers are needed |

[Cube Light review](CUBE-LIGHT.md) · [Apotheneum review](APOTHENEUM.md) · [Voxelite review](VOXELITE.md) · [Cubina baseline](CUBINA-BASELINE.md)

## How the console and simulator fit

**One settings format.** A preset stores an effect key, explicit parameters, palette selection, and an optional variant policy. A playlist stores preset references with dwell, ordering or weights. Runtime resolved variants are observable in the UI and replay. Separate hardware settings preserve topology/profile information. Seed these records from TestDemo so established deck behavior survives the transition. Version the format from the first export.

**Preview before live control.** A browser can consume voxel captures or frames from a local host runner before every effect can run as portable WebAssembly. Use recorded PCM and synthetic beats for repeatable sessions, then add live mic or system/tab capture where the platform supports it. Keep the capture/DSP path visible in the UI. Compare the same replay preset and seed on both 16³ and 10×10×16. Show front and oblique views first. Add bead size, projection and occlusion options after the logical output agrees.

**Phone app.** A phone-friendly web app or installable web app is the first deliverable. Native apps make sense later if a validated need remains, such as platform-specific controller integration or reliable device discovery. No full native consumer app was verified among the four. Cube Light provides owner/guest browser control, while Apotheneum and Voxelite provide desktop authoring.

**Ownership and timing.** Use a small versioned control interface in front of the existing CubeSystem/deck dispatch. Prototype local console hosting on a laptop or separate gateway to establish the interface with little interference. Compare that deployment against on-cube Wi-Fi under real audio and gamepad load. Compare a command-board placement alongside Bluepad32 and audio acquisition against a gateway placement. Include the render board only if measured LED output and frame deadlines permit it. Keep render-board output, packet deadlines and power limits bounded. The investigation found no need to replace the LED transport with DMX or DDP.

**Public messages and commissioning.** A guest-facing message designer can generate a bounded text/style record and preview fit before submitting. An owner interface owns queue, pacing and acceptance. Keep public operations separate from credentials, topology, power settings and firmware update actions. Preflight topology changes with coordinate markers, lane/gap checks and restoration of the known-good mapping. Cube Light's 192-layout solver is attractive for regular wiring, while Cubina needs its own lane, spacer and sacrificial LED constraints.

## Overall animation shortlist

Ranking combines visual distinction, likelihood of surviving sparse 3D sampling, clarity of audio cues, and ability to audition through existing helpers. Per-project reports include variants and overlaps.

| Rank | Candidate | Source | First audition and decision |
| --- | --- | --- | --- |
| 1 | Audio storm | Cube Light Cloud | Broad ceiling field and a single unmistakable branching hit bolt. Compare music, pause, and return using Cubina hit events. Judge if it looks like weather from two directions. |
| 2 | Beat-detonated fuses | Apotheneum Liftoff | A few rising fuses visibly prime, then detonate in sync on real attacks. Borrow existing fireworks. Compare existing bursts and Corner Burst on the same passage. |
| 3 | Musical wave surface | Cube Light Wavy Sheet | Use existing Sine Wave/Saddle geometry with one controllable beat bump or volume-to-amplitude profile. Test independently before combining bands. |
| 4 | Rail ride | Cube Light Rail Grind | Two clearly readable rails and a few audio-triggered kinks, in a narrow axial tunnel. Distinct motion has potential, but test if perspective reads around the cube. |
| 5 | Grain crest | Apotheneum ParticleWave | A single bright crest and soft grain wake. Use level for its size and sparse attack emphasis at the crest. Compare against Waverly before commissioning a separate scene. |
| 6 | Hilbert tracing | Apotheneum HilbertTracer | One ordered path and fading bright pulses at low recursion depth. Tests a different structure from Recursive Cube's mirrored closed walks. |
| 7 | Emblem/image projection | Cube Light Image 3D | Use one original 16-pixel-scale emblem and an optional beat throb. Compare flat faces vs repeated orientation. Useful also for messages and art presets. |
| 8 | Morphing lattice | Apotheneum Morphologies and Voxelite lead | Verify target Voxelite clip/source first. Compare coarse lattice pattern morphs with Soap/Waving Cell/Tartan. Prioritize large transitions over texture noise. |
| 9 | Traveling heat wake | Apotheneum Fireball | Heat retention and cooling should read as fire rather than a palette trail. Compare PS Fire, Lava Lamp and existing meteor behavior, including draw time. |
| 10 | Timbre-driven materials | SyNEThesia concept | Offline experiment with stable sound descriptors selecting material or geometry parameters. Requires audible, repeatable distinctions before a runtime change. |

**Two additions for existing cards.** Apotheneum's Origami suggests a hit-driven hinge sequence with a newly revealed color after each fold. Its Waterfall derives elongating streaks from release-time sampling and simulates only splash particles. I would audition these as variants of Hinge Dance and PS Waterfall before adding more deck cards. [Apotheneum effect details](APOTHENEUM.md)

Treat Audio Ripple, Rez Tunnel and Spectrum Discs as references for existing effects first. Freqwave, Corner Burst and Frequency Planes/Discs already cover their core spatial mechanisms. For games, Cube Light's strongest addition is autonomous play with phone takeover. A distinct volumetric chase can follow if input and occlusion work in the preview, with an original name, visuals and level design.

## Audio review after current tuning

Run the same unaltered PCM, source gain sweeps and labeled quiet/loud passages through current Cubina and a faithful Cube Light-inspired floor/peak variant. Keep separate outputs for calibrated band magnitude, relative transient strength and display normalization. Inspect saturation and recovery when an instrument enters or leaves. Score hit timing and BPM on the same reference events. A listening session should compare how often a change in the effect can be attributed to sound, alongside latency and resource measurements. Apotheneum motivates separating measured input from modulation bindings, especially when the live PA level changes. SyNEThesia offers an offline timbre direction and does not provide a comparison detector.

## Decisions still needed

- Which early presets and four reference scenes best represent the existing deck? My suggested first slice is one complex geometry effect, a volume effect, a frequency effect and an attack effect.
- Does the public message service need internet submissions, local playa Wi-Fi, or both? This determines queue placement and offline operation.
- Which visual cues are tied to Apotheneum performance footage and which Voxelite morph is worth chasing? Match a clip to source, a show project or author notes before porting.
- Which controlled environment should validate depth and controller compatibility? The four projects did not establish a tested camera or broader Bluetooth controller matrix.

The recommendation is an ordered set of research-backed candidates. No target-hardware performance, audio superiority or physical visual acceptance is claimed here. Reconcile the audio baseline with the working chat before committing to the A/B choices.
