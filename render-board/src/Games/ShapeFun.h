#pragma once
#include "TextureEngine.h"

// Shape Fun (owner, 2026-12-20): pick one of our shapes on the tablet and it
// lands on the cube at a random place and size, in a random color or
// palette, and fades away over 3 seconds. Replaces Draw 3D.
class ShapeFun {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};
