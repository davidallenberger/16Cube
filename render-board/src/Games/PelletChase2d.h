#pragma once
#include "TextureEngine.h"

// Eat every pellet in a small blue maze, with four chasers about.
class PelletChase2d {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};
