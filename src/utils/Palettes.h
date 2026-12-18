#pragma once

#include <stdint.h>

// ----------------------------------------------------------------------------
//  The palettes, RGB444. Game is PAL_444 in scripts/make_art.py: change the
//  two together (and run make_art.py, then make_swatches.py for the swatch
//  files in art/palette/). Colour 15 is never drawn: span4 sprites keep it
//  for "clear".
//
namespace Palettes {

    static const uint16_t Game[16] = {
        0x000,      //  0 black
        0xFFF,      //  1 white
        0x5AF,      //  2 wall, nearest (the brightest)
        0x38F,      //  3 wall
        0x26D,      //  4 wall
        0x14B,      //  5 wall
        0x139,      //  6 wall
        0x026,      //  7 wall, furthest (the darkest)
        0xF22,      //  8 red: Blinky
        0xFAE,      //  9 pink: Pinky
        0x2EF,      // 10 cyan: Inky
        0xF82,      // 11 orange: Clyde
        0xFD2,      // 12 gold: the pellets, the power pills, the lives
        0x32F,      // 13 blue: a frightened ghost
        0xB4F,      // 14 violet: the power pills' glow
        0xF0F,      // 15 clear: never drawn
    };

    // The Press Play On Tape splash's own colours (The Curse of AstaroK's).
    static const uint16_t Splash[16] = {
        0x000,      //  0 black
        0xFFF,      //  1 white
        0x00F,      //  2 blue
        0x29F,      //  3 light blue
        0xF04,      //  4 red
        0xF91,      //  5 orange
        0xFF1,      //  6 yellow
        0x174,      //  7 dark green
        0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
        0xF0F,      // 15 clear: never drawn
    };

    namespace SplashColour {
        constexpr uint8_t White = 1;
    }

}

namespace Colour {

    constexpr uint8_t Black = 0;
    constexpr uint8_t White = 1;
    constexpr uint8_t Wall1 = 2;            // nearest
    constexpr uint8_t Wall2 = 3;
    constexpr uint8_t Wall3 = 4;
    constexpr uint8_t Wall4 = 5;
    constexpr uint8_t Wall5 = 6;
    constexpr uint8_t Wall6 = 7;            // furthest
    constexpr uint8_t Red = 8;
    constexpr uint8_t Pink = 9;
    constexpr uint8_t Cyan = 10;
    constexpr uint8_t Orange = 11;
    constexpr uint8_t Gold = 12;
    constexpr uint8_t Frightened = 13;
    constexpr uint8_t Violet = 14;
    constexpr uint8_t Clear = 15;

    constexpr uint8_t Divider = Wall3;      // the lines round the view, the map and the HUD
    constexpr uint8_t MapWall = Wall2;

    // The walls' shades, darkest first: black, then Wall6 up to Wall1.
    constexpr uint8_t ShadeCount = 7;
    static const uint8_t Shade[ShadeCount] = { Black, Wall6, Wall5, Wall4, Wall3, Wall2, Wall1 };

    // Ghost i's own colour: Blinky, Pinky, Inky and Clyde.
    static const uint8_t Ghost[4] = { Red, Pink, Cyan, Orange };

}
