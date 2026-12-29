# Credits

[Documentation index](README.md)

## Cube Light, by Peter Organisciak

[Cube Light](https://github.com/organisciak/cube-light) is a 10x10x10 LED cube
with a pattern library, a simulator and a phone console. These routines are
Peter's, adapted to this cube, and use Cube Light's code:

| Our card | Cube Light pattern |
| --- | --- |
| Static Cartoons | tv-static, "static cartoons" preset |
| Audio Rain | rain, driving our own Rain |
| Rotating Planes | rotating-planes |
| Music Sheet Lurch Smooth Calm | wavy-sheet, "Wavy base" preset |

The bass-onset beat and band levels those cards use (`CubeLightAudio` in
`AudioTrials.cpp`) also come from Cube Light, and drive our Vector Arms Audio.

Copyright (c) 2026 Peter Organisciak, [MIT License](licenses/CUBE-LIGHT-MIT.txt).

## WLED

Many routines here were inspired by [WLED](https://github.com/wled/WLED) and
the people who wrote its effects. We saw an effect we liked, learned how it
worked, and made a 3D version for the cube.

| Our card or texture | Inspired by WLED's | By |
| --- | --- | --- |
| PS Fire, PS Volcano, PS Waterfall, PS Box, PS Impact, PS Attractor, PS Galaxy, PS Ghost Rider, PS GEQ | the PS (particle system) effects | DedeHai (Damian Schneider) |
| Drift Rose | Drift Rose | Stepko, blazoncek |
| Pretzel | Chunchun | Aircoookie |
| Comets | Frizzles | Stepko, Andrew Tuline |
| Plasma Arms | Plasma Ball | Stepko, Andrew Tuline |
| Black Hole | Black Hole | Stepko, Andrew Tuline |
| Tartan | Tartan | Elliott Kember, Andrew Tuline |
| Breathing | Bpm | |
| Julia 3D, Julia Volume | Julia | Andrew Tuline |
| Hiphotic | Hiphotic | ldirko, Andrew Tuline |
| Soap | Soap | Stepko, blazoncek |
| Waving Cell | Waving Cell | Stepko, blazoncek |
| Waverly | Waverly | Stepko, Andrew Tuline |
| Puddles, Puddle Peak, Puddle Beat | Puddles, Puddlepeak | Andrew Tuline, DedeHai |
| Freqwave | Freqwave | Andreas Pleschung |
| Funky Plank | Funky Plank | adapted for WLED by Will Tatam |

These stay closer to the original and keep some of its formulas, so the code
says "adapted from":

| Our card or texture | Adapted from WLED's | By |
| --- | --- | --- |
| Distortion Waves | Distortion Waves | ldirko, blazoncek |
| Color Twinkles | Colortwinkles | after Mark Kriegsman |
| Bouncing Balls | Bouncing Balls | |
| Birds | Chunchun | Aircoookie |
| Vector Arms | Colored Bursts | ldirko, Andrew Tuline |
| Plasmoid Depth Mirror | Plasmoid | Andrew Tuline |

The 44 curated palettes and the fire palette are WLED's data: copyright (c)
2016-present Christian Schwinne and contributors,
[EUPL-1.2](licenses/WLED-EUPL-1.2.txt). `CuratedPalettes.cpp` names the
original source of each gradient.

## Ideas only

[Sources](ideas/SOURCES.md) lists the other projects we studied for ideas.
