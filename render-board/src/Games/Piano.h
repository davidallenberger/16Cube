#pragma once
#include "TextureEngine.h"

// Piano: play the keys on the tablet; each note sends a
// bar of light up all four sides. The tablet makes the sound for now;
// it moves to the command board with its audio output board (GAMES.md).
class Piano {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
};
