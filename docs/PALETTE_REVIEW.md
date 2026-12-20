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

## What "X of Y" means on the phone page (2026-12-20)

Y is how many palettes this shader may use on this card; X is the palette's
place in that shortened list, so the same palette gets a different X under each
shader. "Box" is the Box card, the only one whose arrows include the nine dark
palettes; "Other" is every other card with arrows. A dash means never used.
Filled planes and moving boxes have no arrows but may also roll the dark ones,
so their pools match Box. Not numbered: Hiphotic (own colors), Uniform Cycle on
shapes and Sine Wave (always Rainbow), Waving Cell (1 Party, 2 Rainbow) and
Solid (7 named colors on the page; normal rolls use any of 256 hues).

Scatter blocks Rainbow Bands, Autumn and April Night (owner, 2026-12-20, from
the BurnCube). Generated from the lists in TextureEngine.h and WledPalettes.cpp
on that date; redo it when either changes.

| Catalog # | ID | Palette | Dark | Box: Linear Flow | Box: Scatter | Box: Noise/Distance | Box: Distortion | Box: Soap | Other: Linear Flow | Other: Scatter | Other: Noise/Distance | Other: Distortion | Other: Soap |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 6 | Party | | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |
| 2 | 8 | Lava | | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 |
| 3 | 9 | Ocean | | 3 | 3 | 3 | – | – | 3 | 3 | 3 | – | – |
| 4 | 10 | Forest | | 4 | 4 | – | – | – | 4 | 4 | – | – | – |
| 5 | 11 | Rainbow | | 5 | 5 | 4 | 3 | 3 | 5 | 5 | 4 | 3 | 3 |
| 6 | 12 | Rainbow Bands | dark | 6 | – | – | – | – | – | – | – | – | – |
| 7 | 13 | Sunset | | 7 | 6 | 5 | 4 | 4 | 6 | 6 | 5 | 4 | 4 |
| 8 | 16 | Red & Blue | | 8 | 7 | 6 | 5 | 5 | 7 | 7 | 6 | 5 | 5 |
| 9 | 17 | Yellowout | | 9 | 8 | 7 | – | – | 8 | 8 | 7 | – | – |
| 10 | 18 | Analogous | | 10 | 9 | 8 | 6 | 6 | 9 | 9 | 8 | 6 | 6 |
| 11 | 19 | Splash | | 11 | 10 | 9 | 7 | 7 | 10 | 10 | 9 | 7 | 7 |
| 12 | 25 | Landscape | | 12 | 11 | 10 | 8 | 8 | 11 | 11 | 10 | 8 | 8 |
| 13 | 27 | Sherbet | | 13 | 12 | 11 | 9 | 9 | 12 | 12 | 11 | 9 | 9 |
| 14 | 28 | Hult | | 14 | 13 | 12 | 10 | – | 13 | 13 | 12 | 10 | – |
| 15 | 29 | Hult 64 | | 15 | 14 | 13 | 11 | – | 14 | 14 | 13 | 11 | – |
| 16 | 30 | Drywet | | 16 | 15 | 14 | 12 | 10 | 15 | 15 | 14 | 12 | 10 |
| 17 | 31 | Jul | | 17 | 16 | 15 | 13 | 11 | 16 | 16 | 15 | 13 | 11 |
| 18 | 32 | Grintage | dark | 18 | 17 | 16 | 14 | – | – | – | – | – | – |
| 19 | 34 | Tertiary | | 19 | 18 | 17 | 15 | 12 | 17 | 17 | 16 | 14 | 12 |
| 20 | 38 | Light Pink | | 20 | 19 | – | – | – | 18 | 18 | – | – | – |
| 21 | 39 | Autumn | dark | 21 | – | 18 | – | – | – | – | – | – | – |
| 22 | 40 | Magenta | | 22 | 20 | 19 | 16 | – | 19 | 19 | 17 | 15 | – |
| 23 | 41 | Magred | | 23 | 21 | 20 | 17 | 13 | 20 | 20 | 18 | 16 | 13 |
| 24 | 42 | Yelmag | | 24 | 22 | 21 | 18 | – | 21 | 21 | 19 | 17 | – |
| 25 | 43 | Yelblu | | 25 | 23 | 22 | 19 | 14 | 22 | 22 | 20 | 18 | 14 |
| 26 | 44 | Orange & Teal | | 26 | 24 | 23 | 20 | – | 23 | 23 | 21 | 19 | – |
| 27 | 45 | Tiamat | dark | 27 | 25 | – | – | – | – | – | – | – | – |
| 28 | 46 | April Night | dark | 28 | – | – | – | – | – | – | – | – | – |
| 29 | 47 | Orangery | | 29 | 26 | – | – | – | 24 | 24 | – | – | – |
| 30 | 48 | C9 | | 30 | 27 | 24 | – | – | 25 | 25 | 22 | – | – |
| 31 | 49 | Sakura | | 31 | 28 | – | – | – | 26 | 26 | – | – | – |
| 32 | 50 | Aurora | dark | 32 | 29 | – | – | – | – | – | – | – | – |
| 33 | 51 | Atlantica | | 33 | 30 | 25 | 21 | – | 27 | 27 | 23 | 20 | – |
| 34 | 52 | C9 2 | | 34 | 31 | 26 | 22 | – | 28 | 28 | 24 | 21 | – |
| 35 | 54 | Temperature | | 35 | 32 | 27 | 23 | 15 | 29 | 29 | 25 | 22 | 15 |
| 36 | 55 | Aurora 2 | | 36 | 33 | 28 | 24 | – | 30 | 30 | 26 | 23 | – |
| 37 | 56 | Retro Clown | | 37 | 34 | 29 | 25 | 16 | 31 | 31 | 27 | 24 | 16 |
| 38 | 57 | Candy | | 38 | 35 | 30 | 26 | 17 | 32 | 32 | 28 | 25 | 17 |
| 39 | 58 | Toxy Reaf | | 39 | 36 | 31 | 27 | 18 | 33 | 33 | 29 | 26 | 18 |
| 40 | 59 | Fairy Reaf | | 40 | 37 | – | – | – | 34 | 34 | – | – | – |
| 41 | 61 | Pink Candy | | 41 | 38 | 32 | 28 | – | 35 | 35 | 30 | 27 | – |
| 42 | 62 | Red Reaf | | 42 | 39 | 33 | 29 | 19 | 36 | 36 | 31 | 28 | 19 |
| 43 | 63 | Aqua Flash | dark | 43 | 40 | 34 | 30 | 20 | – | – | – | – | – |
| 44 | 64 | Yelblu Hot | | 44 | 41 | 35 | 31 | 21 | 37 | 37 | 32 | 29 | 20 |
| 45 | 66 | Red Flash | dark | 45 | 42 | – | – | – | – | – | – | – | – |
| 46 | 67 | Blink Red | dark | 46 | 43 | – | – | – | – | – | – | – | – |
| 47 | 68 | Red Shift | | 47 | 44 | 36 | 32 | 22 | 38 | 38 | 33 | 30 | 21 |
| 48 | 69 | Red Tide | | 48 | 45 | 37 | 33 | – | 39 | 39 | 34 | 31 | – |
| 49 | 71 | Traffic Light | | 49 | 46 | 38 | 34 | 23 | 40 | 40 | 35 | 32 | 22 |
