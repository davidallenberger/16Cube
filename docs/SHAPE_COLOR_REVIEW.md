# Shape Color Review (2026-12-03)

**Result (owner, 2026-12-03):** Yellow / Fuchsia joins the five hand-made pairs. Nothing else passed: the other candidate pairs and all four-color Merkaba candidates were rejected. All six approved pairs are used on Merkaba, Cylinder, Hourglass (cone), Hemispheres and Octahedron (`PaletteUtils::shapeColorPairs()` in TextureEngine.h). The audition card was removed.

The **Shape Color Audition** card (now removed) played first in the audio deck. Every Next shows the next color pair on the Hourglass (cone): c1 on the top cone, c2 on the bottom. Nothing advances on its own; Previous steps back. The debug line reads like `Shape Color Audition [05/18] Pharaoh Split | Hourglass (cone)`, and its number is the # column below.

A pair reads the same on every shape (owner, 2026-12-03), so the cone stands for all of them:
- **Hemispheres:** both caps c1, body c2.
- **Cylinder:** both end caps c1, body c2.
- **Merkaba:** one tetrahedron c1, the other c2.
- **Octahedron:** one half c1, the other c2.

Pairs are sorted by c1's hue, then c2's, so similar pairs sit together. Approved (hand-made) and candidate pairs are mixed in. Candidates within about 15 degrees of another pair on both colors were merged into the brighter one (owner, 2026-12-03): Red / Indigo, Amber / Purple, Lime / Violet, Lime / Fuchsia, Cyan / Orange and Aquamarine / Crimson were dropped.

**Scoring:** mark `k` (keep), `x` (reject) or a 1-5 score. Kept pairs become `approved` in `PaletteUtils::shapeColorSets()` (TextureEngine.h). Random picks use approved pairs only.

## Pairs (Hourglass)

| # | Pair | Status | c1 | c2 | Score |
|---|---|---|---|---|---|
| 01 | Fire & Ice Split (Red / Green) | approved | `#FF0000` | `#008000` | |
| 02 | Toxic Split (Red / Blue) | approved | `#FF0000` | `#0000FF` | |
| 03 | Orange / Indigo | candidate | `#FF8000` | `#4000FF` | x |
| 04 | Amber / Azure | candidate | `#FFBF00` | `#0080FF` | x |
| 05 | Pharaoh Split (Gold / Blue) | approved | `#FFD700` | `#0000FF` | |
| 06 | Yellow / Violet | candidate | `#FFFF00` | `#8000FF` | x |
| 07 | Yellow / Fuchsia | candidate | `#FFFF00` | `#FF00BF` | k |
| 08 | Villain Split (Green / Purple) | approved | `#008000` | `#800080` | |
| 09 | Emerald / Azure | candidate | `#00FF40` | `#0080FF` | x |
| 10 | Spring / Indigo | candidate | `#00FF80` | `#4000FF` | x |
| 11 | Cyan / Amber | candidate | `#00FFFF` | `#FFBF00` | x |
| 12 | Cyan / Purple | candidate | `#00FFFF` | `#BF00FF` | x |
| 13 | Cyberpunk Split (Cyan / DeepPink) | approved | `#00FFFF` | `#FF1493` | |

## Merkaba four-color schemes (Merkaba)

| # | Scheme | Status | Colors | Score |
|---|---|---|---|---|
| 14 | Red / Green / Blue / Dark Violet | approved | `#FF0000` `#008000` `#0000FF` `#9400D3` | |
| 15 | Orange / Green / Azure / Magenta | candidate | `#FF8000` `#00FF00` `#0080FF` `#FF00FF` | x |
| 16 | Yellow / Spring / Blue / Rose | candidate | `#FFFF00` `#00FF80` `#0000FF` `#FF0080` | x |
| 17 | Vermilion / Leaf / Sky / Purple | candidate | `#FF4000` `#40FF00` `#00BFFF` `#BF00FF` | x |
| 18 | Red / Yellow / Cyan / Blue | candidate | `#FF0000` `#FFFF00` `#00FFFF` `#0000FF` | x |

13 pairs + 5 schemes = 18 presses.

## How the candidates were generated

They were modeled on the hand-made splits, whose main colors are 113-174 degrees apart in hue. Candidates use 24 full-value hues, with the main colors 110-180 degrees apart and c1 the lighter one. Each sits well away from every existing set, and they were picked greedily for the widest spread. (Each also had an accent color, c3, for the hemispheres' old body; that slot is unused now.) The Merkaba schemes are three squares and one rectangle on the hue wheel.
