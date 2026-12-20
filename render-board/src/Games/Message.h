#pragma once
#include <stddef.h>
#include <stdint.h>
#include "TextureEngine.h"

// Message (owner, 2026-12-20): someone writes a message on the tablet, with
// pictures, a text color and a moving background; the cube counts 3-2-1 and
// scrolls it twice so they can film it. Rules in MessageLogic.h.
class Message {
  public:
    static void run();
    static void renderIcon(TextureState &tex);
    // The picture art, font, picture colors and palettes, for the page's
    // preview: served at /art1.bin straight from flash.
    static size_t artSize();
    static size_t art(uint8_t *buffer, size_t room, size_t from);
};
