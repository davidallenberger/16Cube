#pragma once
#include <stddef.h>
#include <stdint.h>
#include "TextureEngine.h"

// Message (owner, 2026-12-20): someone writes a message on the tablet, with
// pictures, a text color and a moving background; it is on the
// cube as they type (2026-12-21). Start over sends it back to its beginning. The cube
// sends it around the cube until they stop
// it, exit, or nobody has touched the tablet for a minute (owner, 2026-12-21). Rules in MessageLogic.h.
class Message {
  public:
    static void run();
    static bool showing();  // a message is up now
    static void renderIcon(TextureState &tex);
    // The picture art, font, picture colors and palettes, for the page's
    // preview: served at /art4.bin straight from flash.
    static size_t artSize();
    static size_t art(uint8_t *buffer, size_t room, size_t from);
};
