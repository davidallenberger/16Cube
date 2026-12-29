# Cube Light side-by-side (Music Sheet)

The Music Sheet card compared here left the deck and the code on 2026-12-28 (it
is in git at `67aab65`); Music Sheet Lurch Smooth Calm uses the same waves.

Compares our Music Sheet card (`Audio::wavyBase`, a port of Cube Light's
wavy-sheet's "Wavy base" preset) with Cube Light's own wavy-sheet code on the same song.
Built 2026-11-30. Cube Light is MIT (Peter Organisciak); clone it separately,
it is not vendored here.

1. Clone `https://github.com/organisciak/cube-light` (tested at `d813f07`).
2. Build the runner, which hears a song the way the browser simulator hears a
   tab (1024-point FFT at 48 kHz, `audio.js` band/level analysis, firmware
   `BeatDetector`, 60 frames per second):
   `clang++ -std=c++17 -O2 -I$CL/firmware/lib/core $CL/firmware/lib/core/*.cpp cl_run.cpp -o cl_run`
3. Resample a song: `ffmpeg -i song.wav -ac 1 -ar 48000 -f f32le song.raw`
4. Run Wavy base (zsh: keep the settings as separate arguments):
   `./cl_run song.raw song_clwb.bin song_clwb.csv axis=z baseZ=4 amp=0.7 speed=0.6 wavelength=8 thickness=1.4 levelGain=0.5 bassGain=0.5 midGain=0.5 trebleGain=0.6 beatGain=1.5 rotateSpeed=0.01 rotateAudio=true rotateLevelGain=1.5 rotateBeatGain=2 palette=none`
   With no settings it runs the default sheet (what `#wavy-sheet` shows).
   `INPUTS=file.csv` replaces its inputs (level,b0..b7,beat per frame).
5. Ours: `render_replay song.csv "Music Sheet" song_ours.csv --frames song_ours.bin`
6. `compare.py DIR TAG [REF]` (REF = the Cube Light run's tag, default `clwb`) prints wave height spread, motion, voxel flips, lit
   share and the inputs for both; `video.py song start seconds out.mp4` draws
   a 2x2 video (default sheet, Wavy base, two of ours) with the song.

Result (four songs): with Cube Light's inputs our card matches Wavy base
(height spread 0.087-0.097 both; motion within ~15%). With our plain inputs
it moved ~35% less. Cube Light's default sheet moves ~3x more than Wavy base.
The browser also speeds its camera orbit on each beat and adds glow, which a
physical cube cannot.

Default settings check (2026-11-30, tag `cldef`): run with Cube Light's
default settings (amp 1.2, level 2, bass 2.5, rotate 0.02), our card matched
its height spread (0.213-0.240 vs 0.219-0.239) and motion within 6%. The card
stays on Wavy base; the owner's #wavy-sheet page shows Wavy base.

Sensitivity lever (2026-11-30): `Audio::Controls::musicSheetSensitivity`
multiplies every sound term. At 1.5 (four songs, thickness fixed at 1.4):
height spread 0.116-0.132 (1.0: 0.087-0.097; Cube Light default sheet
0.219-0.239), motion 2.5-3.2/s (1.0: 1.5-1.9; default 4.0-5.3), surface at
the top or bottom 1.3-1.9% of lit columns (default 6.8-9.8%).

Jagged hits (2026-11-30): switching terms off one at a time in replay showed
the treble ripple caused it. Scaled to 16 lights it is a 3.2-light ripple
~0.4 lights tall (with the lever), multiplied again by the beat kick; on
Cube Light's 10^3 it is a 2-light checkerboard ~0.2 tall. Kept at 0.7 x
trebleGain x treble lights, outside the kick and lever: roughness 0.48/0.53
lights per column (Levels/Sandstorm) vs 0.73/0.82 before, Cube Light 0.42/0.48.
