# Box Scatter Review

**Card:** Box Scatter Review (owner request, 2026-12-17). It plays right after Box in descending order and is code in `render-board/src/ScatterReview.h`.

It shows all 49 palettes that Box: Scatter may pick, on the Scatter shader, as a full box. Each palette is shown for 4 s, brightest first, and the whole run lasts 196 s. Times are counted from the start of the card. A dim white blink opens palettes 11, 21, 31 and 41 to help you count.

The aim is to note where it gets "too dark". That cut-off becomes Scatter's palette pool.

**Average** is the mean, over the palette's ramp, of each color's highest channel, with WLED gamma included. **Below 25%** is the share of the ramp under a quarter of full value, which shows up as dark bulbs. Dark-listed palettes are already kept out of every pick except Box.

| # | Time | ID | Palette | Average | Below 25% | Note |
|---|---|---|---|---|---|---|
| 1 | 0:00 | 27 | Sherbet | 99% | 0% |  |
| 2 | 0:04 | 43 | Yelblu | 98% | 0% |  |
| 3 | 0:08 | 18 | Analogous | 84% | 0% |  |
| 4 | 0:12 | 49 | Sakura | 83% | 0% |  |
| 5 | 0:16 | 61 | Pink Candy | 79% | 0% |  |
| 6 | 0:20 | 11 | Rainbow | 77% | 0% |  |
| 7 | 0:24 | 69 | Red Tide | 76% | 1% |  |
| 8 | 0:28 | 47 | Orangery | 76% | 0% |  |
| 9 | 0:32 | 71 | Traffic Light | 76% | 18% |  |
| 10 | 0:36 | 40 | Magenta | 75% | 19% |  |
| 11 | 0:40 | 28 | Hult | 75% | 0% |  |
| 12 | 0:44 | 42 | Yelmag | 75% | 19% |  |
| 13 | 0:48 | 6 | Party | 75% | 0% |  |
| 14 | 0:52 | 59 | Fairy Reaf | 72% | 0% |  |
| 15 | 0:56 | 19 | Splash | 72% | 0% |  |
| 16 | 1:00 | 56 | Retro Clown | 71% | 0% |  |
| 17 | 1:04 | 54 | Temperature | 69% | 2% |  |
| 18 | 1:08 | 9 | Ocean | 68% | 0% |  |
| 19 | 1:12 | 41 | Magred | 64% | 28% |  |
| 20 | 1:16 | 10 | Forest | 62% | 0% |  |
| 21 | 1:20 | 8 | Lava | 61% | 12% |  |
| 22 | 1:24 | 34 | Tertiary | 61% | 2% |  |
| 23 | 1:28 | 55 | Aurora 2 | 60% | 2% |  |
| 24 | 1:32 | 30 | Drywet | 60% | 15% |  |
| 25 | 1:36 | 25 | Landscape | 59% | 23% |  |
| 26 | 1:40 | 13 | Sunset | 59% | 0% |  |
| 27 | 1:44 | 63 | Aqua Flash | 58% | 33% | dark-listed |
| 28 | 1:48 | 58 | Toxy Reaf | 55% | 0% |  |
| 29 | 1:52 | 38 | Light Pink | 54% | 22% |  |
| 30 | 1:56 | 62 | Red Reaf | 53% | 19% |  |
| 31 | 2:00 | 44 | Orange & Teal | 51% | 18% |  |
| 32 | 2:04 | 45 | Tiamat | 48% | 37% | dark-listed |
| 33 | 2:08 | 51 | Atlantica | 45% | 19% |  |
| 34 | 2:12 | 50 | Aurora | 45% | 41% | dark-listed |
| 35 | 2:16 | 17 | Yellowout | 43% | 17% |  |
| 36 | 2:20 | 68 | Red Shift | 42% | 41% |  |
| 37 | 2:24 | 57 | Candy | 42% | 16% |  |
| 38 | 2:28 | 64 | Yelblu Hot | 40% | 52% |  |
| 39 | 2:32 | 66 | Red Flash | 40% | 47% | dark-listed |
| 40 | 2:36 | 12 | Rainbow Bands | 40% | 30% | dark-listed |
| 41 | 2:40 | 67 | Blink Red | 38% | 46% | dark-listed |
| 42 | 2:44 | 52 | C9 2 | 37% | 39% |  |
| 43 | 2:48 | 31 | Jul | 34% | 24% |  |
| 44 | 2:52 | 29 | Hult 64 | 34% | 10% |  |
| 45 | 2:56 | 39 | Autumn | 30% | 45% | dark-listed |
| 46 | 3:00 | 32 | Grintage | 28% | 46% | dark-listed |
| 47 | 3:04 | 16 | Red & Blue | 25% | 60% |  |
| 48 | 3:08 | 48 | C9 | 24% | 52% |  |
| 49 | 3:12 | 46 | April Night | 9% | 100% | dark-listed |
