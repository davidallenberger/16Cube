# Palette review: ugly-palette quarantine

Owner, 2026-12-03. Random WLED palettes are safe for Linear Flow but risk ugly or illegible results on Distance Field, Noise Field, Distortion Waves and Soap. Mark each cell, then the marks become per-shader quarantine lists in code.

**How to review:** the audio deck opens with **Palette Audition**: a full box, holding until Next. Each Next steps Distance Field → Noise Field → Distortion Waves → Soap, then moves to the next palette (196 steps); Previous steps back. The debug line names the position, ID, palette and shader, e.g. `Palette Audition [03/49] ID 09 Ocean | Noise Field (2/4)`. The card remembers its step if playback leaves it.

**Result (owner, 2026-12-03):** `x` = blocked for that shader. The busier the shader, the less legible some palettes become; the shaders are ordered by perceived busyness and each block list contains the one before. In code: `PaletteUtils::paletteBlockedFor` in `render-board/src/TextureEngine.h`, applied to random picks in addition to the dark list. The "In Distance list" column records the earlier scored list, now replaced by these blocks.

**Existing curation (for reference):**

- *Dark* (`isDarkPalette`, 2026-11-17, owner-picked): 9 palettes kept out of the default random pool; only filled boxes and flat planes may use them. Palettes rejected in that audition were removed from the catalog then, leaving 44 WLED keepers + 5 FastLED classics = 49.
- *Distance list*: the 11 palettes Music Box: Distance Field currently draws from (scored 2026-12-03: contrast, darkness, brightness; Lava and Orangery dropped by eye).

| # | ID | Palette | Dark | In Distance list | Distance Field | Noise Field | Distortion Waves | Soap | Notes |
|---|---|---|---|---|---|---|---|---|---|
| 1 | 6 | Party |  | yes |  |  |  |  |  |
| 2 | 8 | Lava |  |  |  |  |  |  |  |
| 3 | 9 | Ocean |  | yes |  |  | x | x |  |
| 4 | 10 | Forest |  |  | x | x | x | x |  |
| 5 | 11 | Rainbow |  | yes |  |  |  |  |  |
| 6 | 12 | Rainbow Bands | dark |  | x | x | x | x |  |
| 7 | 13 | Sunset |  |  |  |  |  |  |  |
| 8 | 16 | Red & Blue |  |  |  |  |  |  |  |
| 9 | 17 | Yellowout |  |  |  |  | x | x |  |
| 10 | 18 | Analogous |  |  |  |  |  |  |  |
| 11 | 19 | Splash |  |  |  |  |  |  |  |
| 12 | 25 | Landscape |  |  |  |  |  |  |  |
| 13 | 27 | Sherbet |  |  |  |  |  |  |  |
| 14 | 28 | Hult |  |  |  |  |  | x |  |
| 15 | 29 | Hult 64 |  |  |  |  |  | x |  |
| 16 | 30 | Drywet |  | yes |  |  |  |  |  |
| 17 | 31 | Jul |  |  |  |  |  |  |  |
| 18 | 32 | Grintage | dark |  |  |  |  | x |  |
| 19 | 34 | Tertiary |  | yes |  |  |  |  |  |
| 20 | 38 | Light Pink |  |  | x | x | x | x |  |
| 21 | 39 | Autumn | dark |  |  |  | x | x |  |
| 22 | 40 | Magenta |  |  |  |  |  | x |  |
| 23 | 41 | Magred |  |  |  |  |  |  |  |
| 24 | 42 | Yelmag |  |  |  |  |  | x |  |
| 25 | 43 | Yelblu |  | yes |  |  |  |  |  |
| 26 | 44 | Orange & Teal |  |  |  |  |  | x |  |
| 27 | 45 | Tiamat | dark |  | x | x | x | x |  |
| 28 | 46 | April Night | dark |  | x | x | x | x |  |
| 29 | 47 | Orangery |  |  | x | x | x | x |  |
| 30 | 48 | C9 |  |  |  |  | x | x |  |
| 31 | 49 | Sakura |  |  | x | x | x | x |  |
| 32 | 50 | Aurora | dark |  | x | x | x | x |  |
| 33 | 51 | Atlantica |  |  |  |  |  | x |  |
| 34 | 52 | C9 2 |  |  |  |  |  | x |  |
| 35 | 54 | Temperature |  | yes |  |  |  |  |  |
| 36 | 55 | Aurora 2 |  | yes |  |  |  | x |  |
| 37 | 56 | Retro Clown |  |  |  |  |  |  |  |
| 38 | 57 | Candy |  |  |  |  |  |  |  |
| 39 | 58 | Toxy Reaf |  |  |  |  |  |  |  |
| 40 | 59 | Fairy Reaf |  | yes | x | x | x | x |  |
| 41 | 61 | Pink Candy |  | yes |  |  |  | x |  |
| 42 | 62 | Red Reaf |  |  |  |  |  |  |  |
| 43 | 63 | Aqua Flash | dark |  |  |  |  |  |  |
| 44 | 64 | Yelblu Hot |  |  |  |  |  |  |  |
| 45 | 66 | Red Flash | dark |  | x | x | x | x |  |
| 46 | 67 | Blink Red | dark |  | x | x | x | x |  |
| 47 | 68 | Red Shift |  |  |  |  |  |  |  |
| 48 | 69 | Red Tide |  | yes |  |  |  | x |  |
| 49 | 71 | Traffic Light |  |  |  |  |  |  |  |
