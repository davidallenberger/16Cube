# Tools inventory (2026-12-12)

Every tool in this repository, grouped by what you would use it for. Paths are
from the repo root. Details live in each tool's header comment or README.

## Build, flash, monitor

| Tool | Use it to | Notes |
| --- | --- | --- |
| `pio run -e <env> [-t upload]` (in `render-board/` or `command-board/`) | Build and flash a board | `pio` is `~/.platformio/penv/bin/pio`. See [DEVELOPMENT.md](DEVELOPMENT.md) |
| Render env `esp32dev` | Desktop cube, normal firmware | |
| Render env `burncube` | Burning Man cube (Brainboard, 16³, receiver off) | See [HARDWARE.md](architecture/HARDWARE.md) |
| Render env `wiring` | Endless slow wiring check instead of the show: X/Y/Z sweeps, solid R/G/B, raw outputs | Desktop wiring only; no BurnCube variant yet (steps 1–6 already support BurnCube) |
| Render env `nouart` | Desktop firmware with the command-board receiver compiled out | Isolates UART from LED faults |
| Command env `esp32dev` | Command board (audio, buttons, gamepad) | |
| `tools/select_upload_port.py` | Picks the upload port by USB chip (and hub socket on the desktop) | Runs automatically on upload; stops unless exactly one board matches |
| `tools/fastled_i2s_iram.py` | Keeps FastLED's LED refill code and the shared drawing code (`setVoxel`, 3D noise, palette lookup) in IRAM, and fails the build if it isn't | Runs automatically; guards against the 2026-12-02 corruption and the 2026-12-26 slow Clouds (5.6 frames a second in one build) |

## Tests (run before flashing)

| Tool | Checks |
| --- | --- |
| `tests/check.sh` | The main suite: protocol, receiver, state, buttons, audio analysis, beat/phrase tracking, desktop and BurnCube LED mapping (incl. brightness and power cap), spacers |
| `tests/render_regression_test.py`, `tests/vertical_streamer_test.py` | Selected renderer regressions |
| Other `tests/*_test.py` | One effect each (Julia, fractal, kaleidoscope, rings, morph, reform, spring sculpture, tetrahedra, ambient motion) |

## Audio: calibrate, measure, regress (command board)

| Tool | Use it to |
| --- | --- |
| `tools/audio_replay/audio_replay` (`build.sh`) | Replay a WAV through the real command-board audio code on the Mac; writes a per-hop CSV |
| `tools/audio_replay/calibrate.py` | Calibrate the audio input in one run through the real listening chain |
| `tools/audio_replay/calibrate_chain.py` | Solve the chain gain from a capture |
| `tools/audio_replay/tone_steps.py` | Measure the analog chain's frequency response with test tones |
| `tools/audio_replay/capture_serial.py` | Record the command board's serial log with Mac timestamps |
| `tools/cube_log.py` | Read the desktop cube's log (frames a second, memory) over USB **without restarting it**; `--save FILE` keeps a copy |
| `tools/cube_survey.py` | Play every animation on the desktop cube and time its frames, over USB (about 23 min) |
| `tools/audio_replay/reference.py` (+ `setup_ref_env.sh`) | Reference beats/downbeats for a song (beat_this or librosa) |
| `tools/audio_replay/rhythm_suite.py`, `score_rhythm.py` | Tempo/beat regression over the song list, scored against references (slow) |
| `tools/audio_replay/survey.py` | Screen candidate songs for the suite |
| `tools/live/live.py`, `analyze_live.py` | Play songs into the real cube, log both boards, compare with replay |
| Command-board serial `CAL …` commands | `ping`, `mode adc/mic/anim`, `get`, `set`, `measure`, `profile`, `save`, `load`… (list in `SignalAcquisition.cpp`) |

## Visuals and power (render side, on the Mac)

| Tool | Use it to |
| --- | --- |
| `tools/render_replay/render_replay` (`build.sh`) | Run the real audio routines on a replay CSV; per-frame CSV incl. mean R/G/B |
| `tools/render_replay/report.py` | Per-routine behavior report from those CSVs |
| `tools/render_replay/run_all.sh` | End-to-end report. **Broken:** still passes the removed `--path` option |
| `tools/render_replay/ambient_power` (`build_ambient.sh`, `BURNCUBE=1`) | Run the real ambient deck on the Mac and log each frame's color per card |
| `tools/render_replay/power.py` | Current estimate (A DC) per routine or card, three LED models |
| `tools/cube_light_compare/` | Compare our cube with Cube Light's wavy-sheet pattern; side-by-side video |

## Recovery

| Item | Where |
| --- | --- |
| Original Brainboard firmware (first 4 MB) | `~/Projects/16Cube-backups/burncube-2026-12-12/` with `RESTORE.md` |
| Earlier BurnCube stages | Commits `db5c838` (10×10) and `b1fb465` (four boxes) on `burncube` |
