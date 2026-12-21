#pragma once
#include "TextureEngine.h"

// Two games of sixteen 4 x 4 light tiles (owner, 2026-12-21). The tablet
// shows the same board with real numbers. Rules in TileLogic.h.

// The 15 puzzle, as dots (row color, 1 to 4 white dots) or a cut-up picture.
class Fifteen2d {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};

// 2048: a color for each value, and dots that count up with it.
class Merge2d {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};
