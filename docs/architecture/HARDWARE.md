# Desktop and Burning Man hardware

[Documentation index](../README.md) · [Build and upload](../DEVELOPMENT.md)

## Two independent choices

[`CubeCore.h`](../../render-board/src/CubeCore.h) selects wiring topology and
render canvas separately. The PlatformIO env chooses them; nothing is
hand-edited:

| Env | Defines | Upload target |
| --- | --- | --- |
| `esp32dev`, `wiring`, `nouart` | `HARDWARE_DESKTOP` (default) | CP2102 `10C4:EA60` in hub socket `0-1.3` |
| `burncube` | `HARDWARE_BURNCUBE` (16×16×16), UART receiver off | CH340 `1A86:7523` on any USB port |
| `burncube_remote` | `burncube` + phone web remote (`CUBINA_WEB_REMOTE`, Wi-Fi "Cubina", 3 MB app partition; needs the private `cube_secrets.ini`); see [WEB_REMOTE.md](../ideas/WEB_REMOTE.md) | Same as `burncube` |
| `esp32dev_remote` | `esp32dev` + the same remote and the HEALTH heap log | Same as `esp32dev` |

`HARDWARE_BURNCUBE` with `TARGET_2026_CUBOID` is a compile error. Flash
with `pio run -e burncube -t upload` from `render-board/`;
`-t check_upload_port` prints the resolved command without flashing. The
port resolver requires exactly one matching device and never guesses.

| Choice | Desktop | Burning Man (`burncube`) |
| --- | --- | --- |
| Wiring | Eight-output desktop serpentine with unused spacer pixels | Eight Dig-Octa lines, 512 LEDs each (`kBurnLines`) |
| Logical canvas | 16×16×16 = 4,096 voxels | Same 16×16×16 |
| Render centers | 7.5, 7.5, 7.5 | Same |
| Perimeter positions | 60 | Same |
| LED color order | GRB | RGB |
| FastLED brightness | 32/255, approximately 12.5% | 64/255, approximately 25%; `burncube_half` env 32/255 |
| Typical ambient speed scaling | Base rates | Rates halved, move times doubled; some cards have their own number ([Speed](GRAPHICS.md#speed)) |

`TARGET_2026_CUBOID` (10×10×16, centers 4.5/4.5/7.5, perimeter 36) is the
earlier BurnCube canvas. Host tests still run it with the desktop wiring;
the BurnCube line table refuses it.

Animation code uses `RNDR_X/Y/Z`, `RNDR_CX/CY/CZ`, and `RNDR_PERIMETER`.
`CUBE_SIZE` stays 16 and is also relevant to legacy/protocol assumptions. The
depth transport is always a 16³ occupancy bit grid; it is not resized by the
render-canvas switch. Do not globally replace every 16 with a render extent.

## Coordinates and physical mapping

Z is height; X and Y form the floor. Render coordinates are voxel centers,
0…extent−1. Clockwise/top-view descriptions in effects refer to logical axes;
a physical viewing orientation still depends on the built cube.

`setVoxel()` and `getVoxel()` in
[`CubeCore.cpp`](../../render-board/src/CubeCore.cpp) map coordinates directly
to physical CRGB output arrays. There is no obligatory separate 4,096-entry
logical framebuffer. Effects must use the voxel API so physical wiring details
stay out of their geometry. `getPerimeterCoords()`
supports face wrapping.

### Desktop

| Output | GPIO | Physical array length |
| --- | --- | --- |
| 0 | 23 | 544 |
| 1 | 19 | 544 |
| 2 | 22 | 544 |
| 3 | 21 | 544 |
| 4 | 4 | 544 |
| 5 | 5 | 544 |
| 6 | 2 | 550 |
| 7 | 18 | 547 |

These arrays total 4,361 positions for 4,096 visible voxels. The 265 remaining
positions reflect the actual wiring. Most strands have a stride of 17 for 16
visible LEDs; the final pair of outputs also accounts for three extra wiring
pixels per plane. The map incorporates serpentine reversals and these gaps.
They are not spare visible voxels available to animations.

`CUBINA_CHECK_SPACERS=1` enables diagnostic scanning of unmapped positions.
It reports scene context and findings; it does not repair animation writes.
The normal flag is 0. `tests/spacer_check_test.cpp` checks the real mapping
with stubs, including exactly these 265 positions.

### BurnCube / Dig-Octa

The mapping is a table in `CubeCore.cpp` (`kBurnLines`): each Brainboard
output ("line") drives a run of whole poles, center first, snaking outward.
Poles are numbered 1–16 left to right and are code X 0–15. Every strand is
packed toward the operative side (y = 15) and fed from the top. Since
2026-12-12 the BurnCube is 16×16×16, the desktop canvas: four Diff-Adv boxes
(1–4 left to right), two lines each, 512 LEDs per line. Strands not hung yet
stay dark.

| Output | GPIO | Box, line | Poles | LEDs |
| --- | --- | --- | --- | --- |
| LED4 | 3 | 1, 2 | 2 → 1 | 512 |
| LED3 | 2 | 1, 1 | 4 → 3 | 512 |
| LED2 | 1 | 2, 2 | 6 → 5 | 512 |
| LED1 | 0 | 2, 1 | 8 → 7 | 512 |
| LED5 | 4 | 3, 1 | 9 → 10 | 512 |
| LED6 | 5 | 3, 2 | 11 → 12 | 512 |
| LED7 | 12 | 4, 1 | 13 → 14 | 512 |
| LED8 | 13 | 4, 2 | 15 → 16 | 512 |

Earlier stages (10×10×16 on poles 4–13) are in git history (`db5c838`,
`b1fb465`).

Strand order flips on every other pole of a run; index 0 of each strand is
Z = 15. Read the table comments in `CubeCore.cpp` before rewiring. GPIO 1
(LED2) is also the USB serial TX pin, so boot text briefly lights a few
LEDs on that run.

The BurnCube controller is a QuinLED Dig-Octa Brainboard32-8L v2 (ESP32,
16 MB flash, CH340 USB). `tests/burncube_mapping_test.cpp` (run by
`tests/check.sh`) checks the 16×16×16 line table against poles 1–16.

With the UART receiver enabled, BurnCube compilation deliberately requires explicit `UART_RX_PIN` and
`UART_TX_PIN` definitions in `CubeCore.h` or build flags; desktop defaults
must not silently collide with LED outputs. Confirm against the actual PCB.
A transmit pin of −1 is allowed for receive-only render wiring.

## Command-board connections

Current definitions are in
[`BoardConfig.h`](../../command-board/src/BoardConfig.h) (UART and buttons),
[`I2SInput.h`](../../command-board/src/I2SInput.h) (shared audio clocks),
[`Pcm1808.h`](../../command-board/src/Pcm1808.h),
[`Inmp441.h`](../../command-board/src/Inmp441.h) and
[`LevelMeter.cpp`](../../command-board/src/LevelMeter.cpp).

| Function | Command GPIO / setting |
| --- | --- |
| UART2 TX / RX | 27 / 14 |
| Animation / Mic / ADC / Game buttons | 18 / 19 / 32 / 25 |
| Depth-labelled button | 33; currently playback Hold |
| DFPlayer commands (TX2 → player RX) | 17 |
| INMP441 data | 21 |
| PCM1808 data | 5 |
| Shared I2S WS / BCK | 23 / 22 |
| ADC SCKI clock | GPIO 4 via LEDC at 8 MHz |
| Diagnostic LED strip | GPIO 12, 15 LEDs |

Desktop render UART RX/TX defaults are 27/14 on the **other board**. Wire
command TX27 → render RX27 and share ground; pin numbers repeat because
these are separate ESP32s. If using a return connection, render TX14 goes to
command RX14. The return connection carries
[`RenderReport.h`](../../shared/RenderReport.h): what the render board is doing
(Tetris, an audio animation, or neither), and the sound input chosen on the
owner's page until the command board confirms it, repeated four times a second. The
command board plays the DFPlayer during Tetris (trial, 2026-12-25), and starts
listening when an audio animation is picked on the page (2026-12-29). Serial `link` shows its state. UART2 runs 921,600 baud; USB diagnostics run 115,200.

The ADC uses standard I2S (`PCM1808_LEFT_JUSTIFIED=false`), 31,250 Hz frames,
2 MHz BCK, and the separate 8 MHz SCKI clock. “Bluetooth” in wire audio mode
means an external audio receiver feeding PCM1808, not Bluetooth audio decoded
by this firmware.

## USB identity and hub sockets

Both CP2102 adapters report VID:PID `10C4:EA60` and may report the same serial
`0001`. macOS names such as `/dev/cu.usbserial-0001` and `…-3` can swap. They
are not reliable board roles.

The checked-in assignments are render `LOCATION=0-1.3`, command `0-1.4`.
[`tools/select_upload_port.py`](../../tools/select_upload_port.py) resolves
that location immediately when the uploader command expands, requires exactly
one matching CP2102, and fails rather than guessing. Monitor configuration uses
matching `hwgrep://` location expressions. These identify hub topology/socket,
not a unique ESP32. Moving a cable to another socket or changing upstream USB
topology can invalidate the assignment. Verify the role via its USB boot log.

## Brightness and commissioning boundary

An effect's RGB value, antialiasing coverage, and global FastLED brightness
are separate multipliers. The current desktop ceiling is 32, not 64. No
automatic power-budget calculation is established by these constants. The
firmware settings are not a certification of connector, wiring, or supply
capacity. Change brightness with the physical installation in mind and record
it as a hardware configuration change.

### BurnCube electrical protection (2026-12-12)

`BRIGHTNESS` and `POWER_CAP_AMPS` sit together at the top of the BurnCube
block in `CubeCore.cpp`, with the arithmetic in the comments. The
brightness ceiling (64) and the cap protect the supplies and the circuit;
`BRIGHTNESS` itself is the viewing level, tuned by eye at or under the ceiling.

| Limit | Value | Basis |
| --- | --- | --- |
| Brightness ceiling | 64/255 | Full white = 4,096 × 60 mA × 64/255 = 61.7 A DC |
| Power cap (FastLED limiter) | 46 A lit LEDs (+ ~4 A dark chips ≈ 50 A) | 15 A circuit × 80% = 12 A AC → ~53.6 A DC at 94% efficiency, PF 0.95; margin |

The cap dims a frame only when it would exceed the limit. A replay of both
decks at 16³ (`tools/render_replay/ambient_power`, `render_replay`,
`power.py`) found the worst frame at 44.8 A lit (Box card); full white is
dimmed to brightness 46. `tests/burncube_mapping_test.cpp` checks both values.
