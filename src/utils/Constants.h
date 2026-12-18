#pragma once

#include <stdint.h>


// ----------------------------------------------------------------------------
//  Testing flags: set them all to 0 for a release.
//
#define DEBUG_CLEAR_LEVEL 0     // hold A and press B during play to complete the level
#define DEBUG_END_GAME 0        // B during play ends the game and goes to the high scores (replaces the B map)
#define DEBUG_ONE_LIFE 0        // start each game with 1 life instead of 3


enum class GameState : uint8_t {
    SplashScreen,
    Title,
    Ready,
    Play,
    Dying,
    Clear,
    Over,
    HighScore
};

enum : uint8_t {
    STYLE_SMOOTH,
    STYLE_BRICK,
    STYLE_ROCK
};


// ----------------------------------------------------------------------------
//  The screen.
//
//  The Arduboy's 96 x 64 view grows to 96 x 112 here: the same focal length,
//  so nothing is bigger, there is just more of it to see (the walls close by
//  are no longer cut off at the top and bottom, and the floor shows). The
//  map beside it is as tall as the view, and the score, the lives, the
//  ghosts and the power pill's gauge are in a HUD along the bottom.
//
//      x 0 .. 95    the 3D view                y 0 .. 111
//      x 96         a divider, black either side (x 95 and 97)
//      x 98 .. 127  the map, 3 pixels a cell   y 0 .. 110
//      y 112        a divider, black either side (y 111 and 113)
//      y 113 .. 127 the HUD
//
namespace Screen {

    constexpr int16_t Width = 128;
    constexpr int16_t Height = 128;

    constexpr int16_t ViewW = 96;                           // the 3D view in play
    constexpr int16_t ViewH = 112;
    constexpr int16_t Horizon = ViewH / 2;                  // 56: the eye's height

    constexpr int16_t MapX = ViewW + 2;                     // 98: the map, right of the divider and its black line
    constexpr int16_t MapW = Width - MapX;                  // 30
    constexpr int16_t MapH = ViewH;                         // 112
    constexpr uint8_t MapCell = 3;                          // pixels a cell (the original's)

    constexpr uint8_t FullMapCell = 5;                      // B held: the whole maze over the view, 95 x 105

    constexpr int16_t HudY = ViewH;                         // 112: the divider, then the HUD
    constexpr int16_t HudIconY = HudY + 4;                  // the ghosts (10 x 10) and the gauge
    constexpr int16_t HudGhostX = 3;                        // the four ghosts, 12 pixels apart
    constexpr int16_t HudGhostStep = 12;
    constexpr int16_t HudScoreX = 53;                       // SC: and five digits, 36 pixels
    constexpr int16_t HudTextY = HudY + 5;                  // the font's rows start a pixel down
    constexpr int16_t HudLivesX = 118;                      // the rightmost life; the others to its left
    constexpr int16_t HudLivesStep = 9;
    constexpr int16_t HudLivesY = HudY + 6;                 // 7 x 7
    constexpr int16_t GaugeX = 53;                          // the power gauge: over the score and the lives
    constexpr int16_t GaugeW = 72;
    constexpr int16_t GaugeH = 10;

}


namespace Constants {

    constexpr uint8_t  FrameRate = 30;              // the original's: its timings count frames
    constexpr uint8_t  GameOverLetterRows = 22;     // art/GameOver.png: GAME OVER above, PRESS A below

    constexpr uint8_t  TurnSpeed = 8;               // angle turned per frame towards the next quarter turn (must divide 64)
    constexpr uint8_t  GhostWarning_Range = 4;      // cells: a ghost this close, but out of sight, shows a warning arrow ..
    constexpr uint8_t  GhostWarning_Solid = 2;      // .. which blinks, until it's this close

    constexpr uint8_t  MazeWidth = 19;              // cells
    constexpr uint8_t  MazeHeight = 21;             // cells


    // Maze cell flags (Maze::cells) ..

    constexpr uint8_t  CellWall = 1;
    constexpr uint8_t  CellPellet = 2;
    constexpr uint8_t  CellPower = 4;
    constexpr uint8_t  Temp_CellMark = 16;          // level generation only: room already joined to the tree
    constexpr uint8_t  Temp_CellSeen = 32;          // level generation only: room reached by Maze::allJoined()


    // Pellets and power pills: their diameter, in pixels, at a distance.

    constexpr uint8_t  PelletMax = 9;               // the original's sprites went to 8
    constexpr uint8_t  PowerMax = 20;               // .. and 16
    constexpr uint8_t  PowerBurstFrames = 12;       // eating a power pill: 2 frames of flash, then 10 of a ring bursting out

    constexpr uint8_t  DyingFramesCount = 50;
    const uint8_t DeathSpin[DyingFramesCount] = {
        3, 5, 7, 10, 12, 14, 17, 19, 21, 23,
        25, 27, 29, 31, 33, 34, 36, 38, 39, 41,
        42, 44, 45, 47, 48, 49, 50, 52, 53, 54,
        55, 56, 57, 57, 58, 59, 60, 60, 61, 61,
        62, 62, 63, 63, 63, 64, 64, 64, 64, 64,
    };

    constexpr uint8_t  NumberHighScores = 3;        // Entries in the high score table
    constexpr uint8_t  NumberGhosts = 4;

    constexpr uint8_t  FocalLength = 72;            // Projection distance in pixels (~66 degree FOV)
    constexpr uint16_t WallProjectionScale = FocalLength * 256;   // wall height on screen = this / distance

    // The high score screen: a big ghost on the left, the table on the right.
    constexpr uint8_t  HighScore_GhostSize = 76;    // projected size handed to drawGhost()
    constexpr int16_t  HighScore_GhostX = 38;
    constexpr int8_t   HighScore_GhostY = 16;       // below the horizon (64)
    constexpr uint8_t  HighScore_GhostSway = 10;
    constexpr int16_t  HighScore_TitleY = 58;
    constexpr int16_t  HighScore_TableX = 78;
    constexpr int16_t  HighScore_TableY = 74;
    constexpr uint8_t  HighScore_RowHeight = 12;

    // smooth 0..13 noise used to roughen rock walls
    const uint8_t RockWall_Noise[16] = { 3, 9, 5, 12, 7, 2, 10, 6, 13, 4, 8, 11, 1, 6, 9, 4 };

}
