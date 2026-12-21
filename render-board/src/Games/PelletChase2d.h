#pragma once
#include "TextureEngine.h"

// Pacman (owner's name, 2026-12-21): eat every pellet in a small blue maze,
// with four chasers about. A new maze each level.
class PelletChase2d {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};
