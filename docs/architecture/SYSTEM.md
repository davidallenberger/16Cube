# Architecture and ownership

[Documentation index](../README.md) · [Data flow](DATA_AND_AUDIO.md)

## The two-board system

The command board is the input computer. The render board is the application
and display computer. They compile separate firmware and share the packet
definitions in [`shared/`](../../shared/). They communicate over UART2;
USB serial is a separate human-readable diagnostic/programming interface.

```mermaid
flowchart LR
    PCM[INMP441 microphone / PCM1808 line input] --> ACQ[Command: SignalAcquisition]
    BTN[Physical mode buttons] --> ACQ
    ACQ --> CS[CommandState snapshot]
    CS --> TX[UARTSender]
    TX -->|COBS / CRC / UART2| RX[Render: UARTReceiver]
    RX --> FC[CubeSystem frameCheckpoint]
    FC --> APP[Ambient / Audio / Games / Depth]
    APP --> GE[Geometry + Textures + Particles]
    GE --> CORE[CubeCore voxel mapping]
    PAGE[Touch pad web page] --> RX2[Render: WebRemote]
    RX2 --> APP
    CORE --> LED[FastLED I2S parallel output]
```

| Owner | Work | Important boundary |
| --- | --- | --- |
| Command acquisition task, Core 1 | Buttons, source setup, PCM reads/analysis, DFPlayer, publishing | Sole owner of acquisition |
| Command sender task, Core 0 | Snapshot copies, bounded packet scheduling, encoding, Serial2 writes | Never holds state mutex during UART transmission |
| Render receiver task, Core 0 | Serial2 setup/read, parser, packet validation, input caches and pending events | Never renders, selects apps, advances musical time, or exits an app |
| Render Arduino/animation task, Core 1 | Frame snapshots, application dispatch, effects, geometry, all FastLED calls | Sole owner of playback and shared scratch arena |

Task placement and stack sizes live in `BoardConfig.h`,
`SignalAcquisition.cpp`, `UARTSender.cpp`, and `UARTReceiver.cpp`. Declared
stack sizes include 16,384 bytes for acquisition and 6,144 each for the sender
and receiver; they are not a complete RAM budget. Neither board runs a
Bluetooth stack.

## Startup and applications

Render [`main.cpp`](../../render-board/src/main.cpp) initializes USB Serial,
`initCube()`, and an unconditional wiring check (rainbow hold and swept
X-plane). `CubeSystem::setup()` then starts remote input, allocates scratch
memory, and launches registry entry 0, Ambient Art. That is all `main.cpp`
does; the decks live in `TestDemo.cpp` and `TestDemoAudio.cpp`.

[`CubeSystem.cpp`](../../render-board/src/CubeSystem.cpp) owns the application
registry and three states: legacy-named boot diagnostics, menu, and running
app. The registry contains Ambient Art, the games (Tetris, Breakout and Snake in
3D and 2D, Rubiks, Frogger, Pacman, Shape Fun, Text Message, 15 Puzzle, 2048 and
Piano), Diagnostics, Audio, and Depth Occupancy. The game mode initially
highlights Breakout 2D. The menu exposes games and diagnostics;
audio sources are chosen on the command board, not by the menu.

Every call to `showCube()` first calls `CubeSystem::frameCheckpoint()`. The
launcher also checkpoints between app calls. This freezes the next input
snapshot and acts on a new command `(session, revision)` exactly once. A
heartbeat with the same pair does not restart the app. Another press of the
active Animation button means Next. Another press of the active audio-source
button advances the audio visual while keeping capture running. Switching
sources or rebooting the command board selects/restarts the current visual
rather than treating it as Next.

Applications run ordinary C++ loops. Mode changes throw `AppExit::ModeChanged`
on the render task when `teleportArmed` is set. `handleApp()` catches
the exception at the launcher boundary. This unwinds local objects. Do not
restore `setjmp/longjmp`: it bypasses the required C++ cleanup. The legacy
`teleportArmed` name remains; it is an exception guard, not a jump buffer.

Never hold a receiver mutex or invoke FastLED from another task when exiting
an app. A routine that stops calling `showCube()` also stops servicing these
frame checkpoints; long calculations must remain bounded.

## Playback is separate from drawing

[`TestDemo.cpp`](../../render-board/src/TestDemo.cpp) owns ambient concept IDs,
names, enabled rules, weights, ordered list, motion/render permissions, and
dispatch. [`TestDemoAudio.cpp`](../../render-board/src/TestDemoAudio.cpp) owns
the independent audio list and remembered selection. Effects belong in their
family files, not in a second playlist hidden inside an effect.

The ambient default is descending ordered playback, with development
`animationHoldUntilNext() = true`. Holding a card keeps animation running.
The audio default is descending, 30 seconds per card; duration 0 means manual
Next only. The command Depth button currently toggles a separate playback-Hold
latch for both playlists. Hold suppresses automatic completion; it does not
freeze motion, input, or manual navigation. Source/mode changes preserve deck
selection while cancelling the old active timer.

Ordered ambient Next is valid both inside a scene and between app calls.
The latter path was fixed at this checkpoint: requiring an active drawing
flag there could restart the same slot with a new palette. Box has deliberate
intra-card texture steps; those must survive changes to cursor handling.

## Memory and pacing

[`AppMemory.h`](../../render-board/src/AppMemory.h) defines a fixed 8,192-byte
scratch arena, allocated once by `initAppMemory()`. Apps reuse it sequentially.
Allocation failure aborts startup. Canvas changes do not enlarge it. There is
a compile-time bound for one-byte-per-voxel scratch maps.

Particle pools are typed views into this arena; capacity is
`8192 / sizeof(record)`, clamped by the requested population. Do not allocate
two independent live pools over the same memory or retain a view after a
scene returns. Stack locals, static buffers, LED arrays, task stacks, DMA,
and Bluetooth memory are additional allocations outside this arena.

`showCube()` caps transmission starts at approximately 60 Hz (16,667 µs).
Drawing, LED transfer, task scheduling, and effect-local intervals can lower
the achieved rate. Audio analysis, packet transmission, particle simulation,
and display frames run on distinct clocks. “60 Hz” is a ceiling, not a promise
of 60 fully rendered frames per second.

## Source map

| Layer | Files |
| --- | --- |
| Command task, modes and buttons | `command-board/src/SignalAcquisition.*`, `CommandState.*`, `ModeButton.h`, `RenderLink.*` |
| Audio sources | `AudioSource.*`, `I2SInput.*`, `Pcm1808.h`, `Inmp441.h`, `MusicPlayer.*`, `DfPlayer.h` |
| Audio analysis | `AudioProcessor.*`, `AudioTuning.*`, `KickBand.h`, `AudioAnalysis.h`, `HitDetector.h`, `BeatTracker.h`, `StrongBeatTracker.h`, `PhraseTracker.h`, `VoiceTracker.h`, `AudioFeatures.h` |
| Calibration and diagnostics | `Calibration.*`, `SerialCommands.*`, `AudioDebug.*`, `LevelMeter.*` |
| Depth camera hook | `DepthCamera.*` |
| Transport | `shared/SharedProtocol.h`, `shared/RenderReport.h`, `UARTSender.*`, render `UARTReceiver.*` |
| Application lifecycle | Render `main.cpp`, `CubeSystem.*`, `AppMemory.*` |
| Playback | Render `TestDemo.*`, `TestDemoAudio.cpp` |
| Graphics infrastructure | `CubeCore.*`, `GeometryEngine.h`, `TextureEngine.h`, `CuratedPalettes.*`, `ParticleEngine.h`, `ParticleEffectSupport.h` |
| Effects | `Shapes.h`, `Planes.h`, `Surfaces.h`, `Streamers.h`, `Swirls.h`, `Explosions.h`, `Boxes.h`, `Balls.h`, `Patterns.h`, `Flows.h`, `EyeOfSauron.h` |
| Audio renderers | `Audio.*`, `AudioShapes.cpp`, and by card family (listed in `AudioCards.h`): `AudioDivisions.cpp`, `AudioMusicBox.cpp`, `AudioCubeLight.cpp`, `AudioForms.cpp`, `AudioPhysics.cpp`, `AudioVoice.cpp`; `AudioFrame*`, `MidrangeBoost.h`, `BpmRenderer.h`, `JuliaRenderer.h`, `ParticleEffects.*` |
| Text / icons / games | `Letters.*`, `Icons.*`, `Hebrew.h`, `Games/` |

File paths without a directory in this table are relative to the stated board's
`src/`. Source links and the catalog identify the active entry points.
