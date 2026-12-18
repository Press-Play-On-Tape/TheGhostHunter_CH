#pragma once

// The game's pictures. The sprites themselves are made from art/*.png by
// scripts/make_art.py (Sprites.h), packed to fit the flash; these unpack and
// draw them.

#include <CHGame.h>
#include "Sprites.h"

namespace Images {

    // A packed sprite as sprite4() takes it: in RAM, until the next is unpacked.
    const uint8_t *unpack(const uint8_t *packed);

    // A packed sprite's size.
    inline uint8_t width(const uint8_t *packed)     { return packed[1]; }
    inline uint8_t height(const uint8_t *packed)    { return packed[2]; }

    // Draws a packed sprite; its colours changed with remap (16 entries).
    inline void draw(const uint8_t *packed, int x, int y, const uint8_t *remap = nullptr) {
        sprite4(unpack(packed), x, y, remap);
    }

    // Draws a packed sprite with one colour changed to another (the HUD's
    // ghosts are painted red, the warning arrows white).
    void drawRecoloured(const uint8_t *packed, int x, int y, uint8_t from, uint8_t to);

}
