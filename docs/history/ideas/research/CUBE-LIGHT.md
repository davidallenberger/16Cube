# Cube Light

Reviewed revision `d813f07297574226d81430f5bfce7a387b0dde6b`. Peter Organisciak's single-board 10³ project is the closest physical and operational reference. Its C++ core owns voxel patterns, color, input and parameter schemas. Firmware supplies microphone, persistence, networking and physical output. The browser uses an Emscripten bridge to the same core. [Project and demonstrations](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/README.md) · [Simulator implementation](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/simulator/README.md)

## Management and preview

| Area | What exists | Cubina opportunity |
| --- | --- | --- |
| Pattern catalog | Pattern registry and typed parameter specs drive the console and simulator | Export stable effect keys and parameter metadata from Cubina. Treat existing numeric deck positions and random variants as playback details. |
| Presets | Pattern, parameters and palette with priority, dwell and music-reactive metadata. Save/load/export/import | Start from curated TestDemo cards, including the 50/50 variant rules. Add named variations with concrete settings. Include schema version and validation. |
| Playlists | Ordered/weighted selection, shuffle, Next/Previous, physical step and named saved sets | Preserve existing ambient/audio navigation and shuffle rules. Build a serializable representation before exposing remote edits. |
| Wi-Fi and roles | Phone UI, hotspot and station setup, connection testing, owner settings and scoped guest behavior. ESP32 handles HTTP, NVS and LittleFS | Borrow page structure and controls as an MIT-licensed starting point, then adapt to Cubina's modes and dual-board ownership. A responsive web app is sufficient for the first mobile release. |
| Topology | Fit known LED/coordinate correspondences to 192 regular wiring variants, with separate dead-pixel compensation | Use guided validation of Cubina's existing mappings. Its parallel lanes, sacrificial pixels and gaps require Cubina-specific constraints before automatic remapping. |
| Public input | Text and image endpoints plus MQTT discovery for Home Assistant | The text renderer and phone UX are useful precedents. A public submission queue and staff controls are separate features to design. |
| Games | Phone direction pad and keyboard/browser controls. 3D Snake and pellet-chase game with autonomous play | Borrow input semantics, idle attraction and takeover behavior. Keep existing Bluepad32 support. Develop an original voxel chase if there's demand. |
| Simulation | WebAssembly yields logical RGB values. Web audio offers mic/tab/synthetic sources. Recording and adjustable optical treatments | Begin with Cubina's host replay and deterministic frames. Export the same settings to preview and hardware. Later compile portable effects to WASM and use browser audio or recorded signals. |

[Pattern specs](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/cube_param_specs.h) · [Embedded UI](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/src/web_ui.h) · [Firmware routes and playback](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/src/main.cpp) · [Presets](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/src/cube_presets.cpp) · [Calibration](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/cube_calibration.cpp) · [WASM bridge](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/simulator/wasm/bridge.cpp)

The published browser assets loaded in a local Node WebAssembly smoke test. All 28 patterns could be selected and stepped at default settings. The audio ripple stayed dark without input, as expected from its spawn rules. This exercised the engine's RGB buffer, not the browser renderer, phone UI, or ESP32. Browser mic band analysis is a JavaScript counterpart, while the beat detector and pattern engine are compiled C++. Input and transport parity remain separate checks. [Browser audio](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/simulator/web/audio.js)

A second WASM check rendered four seconds per pattern with silence, then with fixed nonzero bands, level 0.65, and a pulse every half second. These are peak nonblack voxels out of 1,000 in that run. Stochastic patterns and one fixture do not establish physical brightness or response quality.

| Pattern | Silence | Synthetic drive |
| --- | ---: | ---: |
| Audio Ripple | 0 | 864 |
| Wavy Sheet | 200 | 174 |
| Cloud | 448 | 460 |
| Rail Grind | 91 | 90 |
| Rez Tunnel | 39 | 57 |
| Spectrum Discs | 40 | 848 |

Ripple and discs show clear occupancy changes. Rail Grind illustrates why a fill count cannot substitute for observing path changes. Use a frame difference and side-by-side video for that class of effect.

## Effect inventory

| Priority | Pattern | Cubina comparison and audition |
| --- | --- | --- |
| High | Rail Grind | Procedural rail with camera-following perspective and beat-triggered bends ahead of the viewer. Distinct from a rotating helix or Fibonacci sweep. Trial as an axial tunnel with recognizable rails and a few hit-driven kinks. Check three viewpoints because the original assumes a front. |
| High | Cloud | A spatial field with a ceiling bias and zigzag lightning from beat edges or an idle clock. Existing fire, textures and particles cover pieces, but a readable storm with bright branching bolts could earn a card. Keep it to a few bolts with a dark sky gap. |
| High as a variant | Wavy Sheet | Loudness and beat affect amplitude, bands affect the wave and rotation, and the center bumps on a beat. Add an optional control profile to Cubina's existing wave. In an A/B audition assign one cue to one geometric change first, then add other bands only if the cause remains clear. |
| Medium | Image 3D | Imported image faces with beat throb. Familiar raster mapped to the cube is distinct from the current text/icon marquee. Try a low-resolution emblem on four sides and audition duplicated faces before adding live album art. |
| Medium | 3D chase / idle Snake | Volumetric pursuit and idle-to-player handoff. Snake exists in Cubina. The BFS approach and phone input are the additions worth testing. |
| Medium-low | Rez Tunnel | Perspective launch from a horizon with audio-driven speed and spawning. Overlaps Freqwave's timed expanding shapes. Trial only if near/far perspective creates a distinct cue. |
| Low as a new card | Audio Ripple | Expanding spheres spawned by beat edge or loudness rise, with band-balance color, age fade and optional level speed. Freqwave and Corner Burst already cover much of this. Compare event trigger or velocity on an existing card. |
| Low | Spectrum Discs, Bar EQ | Existing Frequency Planes/Discs and GEQ cover their central idea. The blended band interpolation and release are tuning options. |
| Low | Rotating Planes, Rain, Comet, Spiral, Spin Cube, Bounce, Orbit, Double Helix, Fireworks, Text 3D | Direct or near overlap with planes, falling particles, Comets, spiral/helix shapes, tumbling boxes, bouncing balls, Atomic Orbits, bursts and marquees. |
| Utility / low | Solid, Scan, Index Walk, Lit Pixel, Build Map, Snake Cal, TV Static, Wander | The mapping-focused patterns are useful during commissioning. Diagnostics and Wild Mouse/twinkle effects cover much of the ambient value. |

[Registry](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/cube_patterns.cpp) · [Rail Grind](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_rail_grind.cpp) · [Cloud](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_cloud.cpp) · [Wavy Sheet](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_wavy_sheet.cpp) · [Image renderer](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_image3d.cpp) · [Rez Tunnel](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_rez_tunnel.cpp) · [Audio Ripple](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_audio_ripple.cpp) · [Chase solver](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/pat_pacman3d.cpp)

## Audio and adoption

A 512-sample Hamming FFT at 22,050 Hz gives roughly 43 Hz bins. Eight octave-like bands use independent moving floors and peaks, with attack/release smoothing and a soft RMS gate. A bass detector estimates tempo from event intervals and publishes a beat envelope. This is a useful A/B reference, especially for weak treble and changing source gain. Independent peak normalization can also make a consistently quiet band look busy and obscure spectral balance. Cubina already has more explicit timing, grouped hits, calibrated signal paths and offline scoring. Replay a faithful normalization variant on the same PCM before proposing production changes. [Capture](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/src/audio_capture.cpp) · [Beat detector](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/firmware/lib/core/cube_audio.cpp)

MIT reuse is viable with required notices and asset/dependency review. The portable engine and console architecture are more valuable than duplicating a 28-effect catalog. [License](https://github.com/organisciak/cube-light/blob/d813f07297574226d81430f5bfce7a387b0dde6b/LICENSE)
