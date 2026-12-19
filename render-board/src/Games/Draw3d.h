#pragma once
#include "TextureEngine.h"

// A shared 3D drawing: finger strokes from the tablet page /draw.
class Draw3d {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};
