# System documentation

This is the current-state guide to 16Cube/Cubina for maintainers, artists, and
AI coding agents. The architecture pages were reviewed against the source on 2026-11-19; the
audio, state and ideas pages were brought current on 2026-11-29. These pages
are not a claim that every available hardware combination has been
commissioned. Update the relevant page when
changing a contract, default, deck membership, or wiring configuration.

## Read in this order

| Document | Purpose |
| --- | --- |
| [Architecture](architecture/SYSTEM.md) | Board responsibilities, tasks, application lifecycle, memory, and source map |
| [Data and audio](architecture/DATA_AND_AUDIO.md) | UART contract, freshness/events, PCM analysis, and the animation input API |
| [Hardware variants](architecture/HARDWARE.md) | Desktop versus Burning Man wiring, canvas, output, and USB identity |
| [Graphics](architecture/GRAPHICS.md) | Geometry, textures, rotation, antialiasing, particles, and brightness |
| [Palettes](architecture/PALETTES.md) | Central pickers, shader restrictions, dark palettes, and diagnostics |
| [Animation catalog](ANIMATIONS.md) | Actual ambient/audio play order, combined cards, disabled experiments |
| [Audio routines](AUDIO.md) | What audio data routines can use; each audio routine's aim, history, verdict and current state; the numbered design rules for all cards |
| [Development](DEVELOPMENT.md) | Build/monitor commands, validation, commissioning, and change discipline |
| [Tools](TOOLS.md) | Inventory of every build, test, audio, visual, power and recovery tool |
| [State and open work](STATE.md) | What is on the cube now and what is unfinished |
| [Backlog](ideas/BACKLOG.md) | What to build next, what was already tried |
| [Sources](ideas/SOURCES.md) | Outside projects studied for ideas, and what may be reused |
| [Credits](CREDITS.md) | Whose work this project uses or was inspired by |
| [Games](ideas/GAMES.md) | Game ideas (not started) |

[history/](history/README.md) holds the journals, research rounds and the
dated state log. They record how decisions evolved and contain superseded
settings; use the pages above for current answers.

## Authority and boundaries

The checked-in source and each board's `platformio.ini` determine behavior.
This guide links to those files rather than treating old chat descriptions,
commented demonstration calls, or an upstream WLED GIF as executable policy.
WLED-inspired effects have intentionally diverged in several places to work
in a sparse physical 3D display. “PS” identifies their lineage; it does not
mean this repository embeds WLED's entire particle engine or UI.

Documentation paths are repository-relative so the guide survives cloning to
another machine. Runtime serial device names are discovered, not permanent
board identities. Physical power capacity, final PCB pin assignments, and
large-cube visual acceptance require hardware evidence.
