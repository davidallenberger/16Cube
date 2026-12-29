#pragma once
#include <stddef.h>
#include <stdint.h>
#include "TextureEngine.h"

// Message: someone writes a message on the tablet, with pictures, a text color
// and a moving background; it is on the cube as they type. Start over sends it
// back to its beginning. The cube sends it around the cube until they stop it,
// exit, or nobody has touched the tablet for a minute. Rules in MessageLogic.h.
class Message {
  public:
    static void run();
    static bool showing();  // a message is up now
    static void renderIcon(TextureState &tex);
    // The picture art, font, picture colors and palettes, for the page's
    // preview: served at /art5.bin straight from flash.
    static size_t artSize();
    static size_t art(uint8_t *buffer, size_t room, size_t from);
};
