#pragma once
#include "CubeCore.h"

// Planes that fade toward the middle of the cube (Tartan Fade and Hollow,
// Passing Planes Fade; owner, 2026-12-18). The cube is treated as nested boxes.
// On each box a face shows only the planes that cross it: planes parallel to
// the face would light all of it at once. Edges and corners average the faces
// they belong to, so the pattern wraps without a seam.
struct ShellFade {
    uint8_t alongX, alongY, alongZ; // Share of each axis's planes to draw here.
    uint8_t light;                  // 100, 50, 25, 12, 6 % by layer, then 0.

    ShellFade(int x, int y, int z, int layers = 5) {
        const int inX = min(x, RNDR_X - 1 - x), inY = min(y, RNDR_Y - 1 - y), inZ = min(z, RNDR_Z - 1 - z);
        const int layer = min(inX, min(inY, inZ));
        const int faces = (inX == layer) + (inY == layer) + (inZ == layer); // Always 1 to 3.
        const uint8_t shared = 255 * (faces - 1) / faces;
        alongX = inX == layer ? shared : 255;
        alongY = inY == layer ? shared : 255;
        alongZ = inZ == layer ? shared : 255;
        light = layer < layers ? 255 >> layer : 0;
    }
};
