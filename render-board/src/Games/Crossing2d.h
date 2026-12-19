#pragma once
#include "TextureEngine.h"

// Hop from the floor to the far bank: dodge traffic, ride the logs.
class Crossing2d {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};
