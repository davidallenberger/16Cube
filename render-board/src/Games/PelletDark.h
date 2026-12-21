#pragma once
#include "TextureEngine.h"

// Pellet Chase Dark (owner, 2026-12-20): Pellet Chase with thick hollow
// walls, so the maze has dark space between its lines. Replaces Pellet Chase
// 2x2. Drawn and played in PelletChase2d.cpp.
class PelletDark {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};
