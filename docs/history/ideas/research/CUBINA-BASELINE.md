# Cubina baseline

Reviewed local commit `730a6102fb4dead7c7303c45b42f6ebb87826f96`. The initial status included uncommitted documentation, IDE/cache output and audio design notes. No firmware changes were reported in that status. Recheck source after the audio cutover before implementing a proposal. [State](../STATE.md) · [Catalog](../ANIMATIONS.md)

| Capability | Present baseline | What comparison should measure |
| --- | --- | --- |
| Physical display | Desktop 10×10×16 canvas and full 16³ cube. Separate command and render ESP32s, logical voxel mapping and parallel physical outputs | Both canvas shapes, intensity/visibility from several viewpoints, and render-task timing with actual output |
| Animation lifecycle | Explicit curated ambient/audio decks, weighted shuffle, Hold, Next and variant choices. Games and depth are separate render apps | Stable keys, versioned settings, restart semantics, and how edits coexist with physical controls |
| Geometry | Shared SDF, coverage and rotation helpers, particles and texture/palette policy | Extend the existing functions and keep dark-palette eligibility and whole-hue overlap policies |
| Audio | 31,250 Hz, 512 sample window, 256 hop, 16 display bands. NEW is the reference at the inspected revision. Includes source calibration, loudness/level, grouped detections and tempo | Compare on identical source PCM and timestamps. Measure hit/beat timing, silence, gain changes, band response and CPU. Evaluate perceived causality separately |
| Replay | Actual command analysis and render effects replay on the host. Deterministic timing and frame metrics exist for audio | Expose logical RGB at the display boundary and document which audio path is live, replayed or synthesized |
| Input and controllers | Bluepad32 on command board, normalized gamepad snapshots on UART, existing Snake, Rubiks, Breakout, Tetris and Asteroids | Test existing controllers, then add a phone as another input to the same game abstraction. Measure direction loss, simultaneous events and disconnect recovery |
| Depth | UART v5 already has a 512-byte occupancy frame at 30 Hz, plus a render app. Command source adapter has a weak stub returning false | Validate orientation/quantization and dropout using recorded/synthetic depth before evaluating camera hardware |
| Wi-Fi/management | No comparable owner console or runtime preset editor found in the firmware paths reviewed | Maintain responsiveness of buttons, audio analysis, gamepads, UART and render while adding networking |

[System and hardware](../architecture/SYSTEM.md) · [Graphics](../architecture/GRAPHICS.md) · [Audio contract](../architecture/DATA_AND_AUDIO.md) · [Render replay](../../tools/render_replay/README.md) · [Game registry](../../render-board/src/CubeSystem.cpp) · [Depth adapter](../../command-board/src/SourceAdapters.cpp) · [Wire format](../../shared/SharedProtocol.h)

Use four separate checks for each candidate. First, determine whether a feature actually exists upstream. Second, compare against Cubina's existing routines, including deleted experiments. Third, test whether the resulting cue remains readable at 16³ and in the narrower desktop canvas. Fourth, measure CPU, memory and timing with the real firmware before broadening scope. A preview with aesthetic bloom can help share a result, while the engineering view should expose one-voxel detail, strand spacing and occlusion.
