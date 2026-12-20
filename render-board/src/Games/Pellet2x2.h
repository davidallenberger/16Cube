#pragma once
#include "TextureEngine.h"

// Pellet Chase 2x2 (owner, 2026-12-20): Pellet Chase with a 2x2 player and
// chasers in two-light corridors. Rules in Pellet2x2Logic.h.
class Pellet2x2 {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};
