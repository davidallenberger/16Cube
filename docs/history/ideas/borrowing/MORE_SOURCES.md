# More sources for animations: second research pass

Researched 2026-11-26. This adds to [BORROWING_INVENTORY.md](BORROWING_INVENTORY.md)
from this thread; it is separate from the other AI's work in `docs/research/`.
The same rules apply: read only, nothing run, nothing installed.

Evidence marks: **[code]** read in source, **[site]** read on a site,
**[inferred]** my reasoning.

## Short answers

1. **Synesthesia's own scenes:** probably readable, but only after you install it.
   Scenes are folders of GLSL with a settings file and a small script
   ([example scene][syn-ex]), and the developers say the shaders stay editable
   in the app ([blog][syn-blog]). I can't install software or accept its terms.
   If you install the free version and tell me where its scene folders are, I
   can audit every built-in scene. Expect most to be flat screen effects, with
   only the 3D-shape ones adapting well, and ideas only (proprietary license).
2. **Voxelite:** no further public code exists, confirmed. Its animations are the
   artists' own TouchDesigner work. One contributor mentions a volumetric
   thunderstorm piece, "Rain" ([profile][vx-contrib]). The routes are asking
   Tyler Soon yourself, or describing his Instagram videos to me.
3. **Other code:** checked below. The best finds are a wave-physics "pond", a
   song choreography idea, and a 3D tile maze. No big hidden trove: most hobby
   cubes are 8x8x8 with simple effects Cubina already has.

## Sources checked

| Source | Commit or date | License | What is in it |
|---|---|---|---|
| [Pixelblaze community library][pb] | read 2026-11-26 through its public search | Per pattern; site says "licensed for use with Pixelblaze" | 33 patterns with 3D support, 24 sound-reactive [code] |
| [zranger1/PixelblazePatterns][zr] | `3d27645` | MIT per file (54 files say so) | About 120 patterns, nearly all 2D [code] |
| [zranger1/SDF-LED][sdf] | `50daa5d` | [MIT][sdf-lic] | Two 2D shape-distance tools [code] |
| [Vidvox/ISF-Files][isf] | `395072d` | [MIT][isf-lic] repo; many files adapted from others | 114 generators and transitions, 7 audio; all 2D [code] |
| [enjrolas/L3D-Software][l3d] (L3D cube) | `efae1c0` | **None found**: concept only | 8x8x8 demos: audio, snow globe, matrix [code] |
| [enjrolas/beta-cube-library][l3db] | `84521ba` | [LGPL-3.0][l3db-lic] (not MIT as a listing said) | Drawing library plus fireworks, lines [code] |
| [simmsb/cube-thing][ct] | `6d930ea` | **None found**: concept only | 8x8x8 in Rust: waves, bounce, lines [code] |
| [redchenjs/bluetooth_visual_speaker_esp32][bvs] (music_light_cube firmware) | `876b6b9` | **None found for its own code**: concept only | ESP32 8x8x8 effects incl. a music fountain [code] |

Not checked: the full Pixelblaze library beyond the 3D and sound searches;
Shadertoy (huge, mostly 2D, mostly noncommercial license by default).

## What is new for Cubina (ranked)

Checked against Cubina's catalog and source: none of these exist there.

1. **Pond** (audio, M). A 16x16 water surface run by the wave equation: each
   strong hit drops a stone where its band lives, rings spread, interfere and
   bounce off the walls, and loudness sets the damping. Ideas from cube-thing's
   [waves][ct-waves] and zranger1's [ripple tank][zr-ripple] (MIT). *Why:* real
   physics makes every hit visible and lets several hits combine, which the
   analytic Music Sheet cannot do. Cost: two 16x16 float grids, about 2 KB.
   Idle: a slow occasional drip. *Audition:* next to **Waverly**, then compare
   with Music Sheet; keep one.
2. **Song choreography on the cube** (system, M). Jeff Vyduna's [Music
   Sequencer][pb-seq] (MIT; he is also a 2026 Apotheneum artist [site]) queues
   looks by beat count: "play this for 8 beats", "hold dark until a beat
   arrives", "switch when it gets loud". *Why:* it is the on-board version of
   Apotheneum's composed shows the owner wanted, needing no computer or song
   clock. Fits the console's playlists: add "wait for the drop" and "switch on
   the beat" to entries. Code is JavaScript for another device, so the idea is what carries over.
3. **3D Truchet maze** (ambient, S-M). Each 4x4x4 cell holds one of a few tile
   shapes made of quarter-circle tubes; random orientations join into endless
   pipes. ISF has the [2D version][isf-tru]. *Why:* a new texture family, crisp
   at this resolution; a beat could rotate one tile at a time so paths reroute.
   *Audition:* next to **Pipes**.
4. **Ridged noise tumble** (ambient, S). Pixelblaze's [Coral Plasma][pb-coral]:
   ridged 3D noise squared, in a slowly tumbling frame, lit only on its ridges.
   Thin glowing veins rather than Cubina's soft noise clouds. *Audition:* as a
   new brush in the **Box** rotation.
5. **Bitwise lattice** (ambient, S). Pixelblaze's [xorcery][pb-xor]: XOR of the
   three coordinates makes nested, self-similar blocks. Very cheap; looks
   architectural at 16 voxels [inferred]. *Audition:* a Box brush.
6. **Volumetric spectrogram** (audio, S). The L3D [audio demo][l3d-audio]
   writes each spectrum frame as a spiral slice at the floor and pushes older
   slices upward, so the whole volume is the last second of music. Near
   Funky Plank, which scrolls on the faces only. *Audition:* next to **Funky
   Plank**; drop if it reads as mush.
7. **Snow globe** (interactive, M; later). The L3D [snow globe][l3d-snow] lets
   flakes slide with a tilt sensor and drift back home. Cubina has no tilt
   sensor, but gamepads report motion; tilt a controller, the snow falls that
   way. Fits the controller work in the inventory.
8. **Scene transitions** (system, M). ISF's transitions (burn, luma, doorway,
   wipe) suggest 3D versions: dissolve the old scene through a moving noise
   threshold, or wipe with a plane. Supports the inventory's transition item.

**Skipped as covered or weak:** plasmas, sine pulses, spectrum bars, fireworks,
bouncing balls, metaballs, rotating surfaces, "magic carpet", random sparkles.

## Audio ideas worth testing

1. **Refractory that scales with tempo** (for the parent session's hit work).
   The Music Sequencer lets each instrument retrigger only after a set share of
   a beat, 0.2 of a quarter note by default ([code][pb-seq]). Cubina's fixed
   100 ms could become "a fraction of the current beat" once tempo is locked.
   [code; benefit inferred]
2. **Separate hi-hat and clap detectors** from fixed high bins. Cubina's treble
   group already covers this; nothing to take.
3. **Automatic gain by a PI controller** (several Pixelblaze patterns). Cubina's
   AGC is already better documented and tested; skip.

## Licenses in short

- Copy allowed (MIT): zranger1's patterns, SDF-LED, Music Sequencer, ISF files
  that are original to the repo.
- Copy with care: ISF files adapted from other projects carry their own terms;
  beta-cube-library is LGPL.
- Ideas only: Pixelblaze library patterns without their own license line, L3D
  demos, cube-thing, the ESP32 music cube, Synesthesia.

[pb]: https://patterns.electromage.com/
[pb-seq]: https://patterns.electromage.com/pattern/7MuJmcy4FZbs9jGbB
[pb-coral]: https://patterns.electromage.com/pattern/TnnAcAX9a5Xze4YqF
[pb-xor]: https://patterns.electromage.com/pattern/bPNT39LCkskbosCH7
[zr]: https://github.com/zranger1/PixelblazePatterns/tree/3d276450f59b40a187e9b427ac9682b3fa80e895
[zr-ripple]: https://github.com/zranger1/PixelblazePatterns/blob/3d276450f59b40a187e9b427ac9682b3fa80e895/2D_and_3D/rippletank-stargate-2D.js
[sdf]: https://github.com/zranger1/SDF-LED/tree/50daa5d3646d17b5dd72b2ba6782c511d7b2c44c
[sdf-lic]: https://github.com/zranger1/SDF-LED/blob/50daa5d3646d17b5dd72b2ba6782c511d7b2c44c/LICENSE
[isf]: https://github.com/Vidvox/ISF-Files/tree/395072d48b3ce7351ccb20a5fda54470591324df
[isf-lic]: https://github.com/Vidvox/ISF-Files/blob/395072d48b3ce7351ccb20a5fda54470591324df/LICENSE
[isf-tru]: https://github.com/Vidvox/ISF-Files/blob/395072d48b3ce7351ccb20a5fda54470591324df/ISF/Truchet%20Tile.fs
[l3d]: https://github.com/enjrolas/L3D-Software/tree/efae1c05c07efe277f0abe5c6a6ceebdc6d09e99
[l3d-audio]: https://github.com/enjrolas/L3D-Software/blob/efae1c05c07efe277f0abe5c6a6ceebdc6d09e99/Native/Audio/audio.cpp#L119
[l3d-snow]: https://github.com/enjrolas/L3D-Software/blob/efae1c05c07efe277f0abe5c6a6ceebdc6d09e99/Native/SnowGlobe/snow.cpp
[l3db]: https://github.com/enjrolas/beta-cube-library/tree/84521bacfd4aca893a2683cdd51a1717f1bf4591
[l3db-lic]: https://github.com/enjrolas/beta-cube-library/blob/84521bacfd4aca893a2683cdd51a1717f1bf4591/LICENSE
[ct]: https://github.com/simmsb/cube-thing/tree/6d930ea6a98c5223c728bae44f4e8fec4829460e
[ct-waves]: https://github.com/simmsb/cube-thing/blob/6d930ea6a98c5223c728bae44f4e8fec4829460e/src/animations/waves.rs
[bvs]: https://github.com/redchenjs/bluetooth_visual_speaker_esp32/tree/876b6b9335f91ad171ae7398c926d492a74b0624
[syn-ex]: https://redirect.github.com/frank-weindel/holey.synScene
[syn-blog]: https://victor-shepardson.github.io/blog/posts/synthesthesia
[vx-contrib]: https://forum.derivative.ca/u/gborreson
