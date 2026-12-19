#pragma once
#include "TextureEngine.h"

// Eat every light on an open face with no walls, with three chasers about.
class PelletChase2d {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};
