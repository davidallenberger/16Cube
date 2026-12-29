# 16Cube / Cubina

An ESP32 volumetric LED system with ambient animations, audio-reactive art,
marquee graphics, and games. A command board listens to the music and reads the buttons;
a separate render board runs the graphics engine and drives the LEDs.

The desktop prototype renders 16×16×16 voxels. A separate Dig-Octa/Burning Man
wiring map and a 10×10×16 render canvas support the larger installation.
Wiring topology and render dimensions are independent configuration choices.

## Documentation

Start with the [system documentation index](docs/README.md). It links the
architecture, data flow, hardware variants, graphics and particle engines,
palette policy, complete deck catalog, development workflow, and current state.

- [Architecture and ownership](docs/architecture/SYSTEM.md)
- [Data flow and audio contract](docs/architecture/DATA_AND_AUDIO.md)
- [Desktop and Burning Man hardware](docs/architecture/HARDWARE.md)
- [Graphics engine](docs/architecture/GRAPHICS.md)
- [Palettes and shaders](docs/architecture/PALETTES.md)
- [Animation play order and catalog](docs/ANIMATIONS.md)
- [Audio routines and the audio data they use](docs/AUDIO.md)
- [Build, flash, monitor, and test](docs/DEVELOPMENT.md)
- [Current state and open work](docs/STATE.md)
- [Backlog of ideas](docs/ideas/BACKLOG.md)

## Quick start

Run from the repository root with PlatformIO installed:

```sh
~/.platformio/penv/bin/platformio run -d render-board
~/.platformio/penv/bin/platformio run -d command-board
PYTHONDONTWRITEBYTECODE=1 bash tests/check.sh
```

The checked-in configuration selects desktop wiring, the full 16³ canvas,
the expanded palettes, and the board-to-board UART receiver. Boot runs the
wiring diagnostic, then Ambient Art. Ambient playback currently holds each
card until Next; audio has its own descending deck and 30-second timer.
See the development guide before uploading to a different board or hub socket.

## Status

Aurora remains a full-size-cube audition: confirm that thin curtains and faint
vertical wisps read clearly through depth at ordinary viewing angles. PS GEQ
remains experimental. See [the state page](docs/STATE.md) for other limitations.

## Licensing

The project license is [MIT](LICENSE). Several routines come from or
were inspired by other people's work, and the palettes and Cube Light routines
keep their own licenses: see the [credits](docs/CREDITS.md).
