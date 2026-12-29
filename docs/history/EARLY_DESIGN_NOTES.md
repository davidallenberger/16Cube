# Early design notes

Notes from the test code that `render-board/src/main.cpp` held before the deck
existed. The old calls are in git (commit `67aab65`).

## Shapes

Every shape needs motion: a moving texture, or expand/collapse, tumble or spin.
Not every combination is interesting. Solid and shell always make sense;
wireframe only suits some shapes.

| Shape | What worked | What did not |
| --- | --- | --- |
| Box | Textures on a still solid box; expand/collapse; spring | Tumbling, spinning |
| Sphere | Expand/collapse; a rolling ball with Noise Field, Scatter or Hiphotic | Tumbling, spinning, wireframe |
| Ovoid | Tumbling solid; stretched expand/collapse | Still with a texture; spinning; wireframe |
| Torus | Tumbling, spinning | Still with a texture; expand/collapse; stretching |
| Tetrahedron | Tumbling, expand/collapse, spring | Still wireframe with a texture |
| Octahedron | Tumbling, expand/collapse, spinning | Spring |
| Merkaba | Expand/collapse, tumbling, spring | |
| Cylinder | Tumbling solid | Expand/collapse with random colors |
| Hemispheres | Tumbling solid | Expand/collapse with Hiphotic |

## Textures

| Texture | What it does |
| --- | --- |
| Uniform Cycle | One color over the whole shape, moving through the palette. Rainbow is the interesting palette. |
| Spatial Gradient | A still spread of the palette across the shape. Pair it with motion. |
| Linear Flow | The palette spread across the shape and moving through it as diagonal walls. |
| Noise Field | Boiling clouds of the palette; like Distance Field but more energetic. |
| Distance Field | Glowing balls moving inside the shape. |
| Scatter | A random palette color per light, like TV static. Dull with a solid color. |
| Hiphotic | Makes its own colors and ignores the palette. |

## Legible text and icons

With the background dimmed about 70%:

1. Bright on busy: white, yellow or cyan over Hiphotic, Rainbow or random.
2. Cool on warm: cyan or deep sky blue over Lava.
3. Warm on cool: gold or orange red over Ocean. Warm colors come forward and
   cool ones recede.
4. The missing color: magenta or hot pink over Ocean or Forest, which have
   almost no red.
5. Two textures: a warm palette for the text over a cool one behind it.
