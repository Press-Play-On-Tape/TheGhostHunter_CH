#pragma once

// ----------------------------------------------------------------------------
//  The Ghost Hunter on CHGame: the game's state and its functions, as the
//  Arduboy original's .ino files had them, now src/*.cpp. Their names are
//  the original's.
//

#include <CHGame.h>
#include <string.h>

#include "entities/Ghost.h"
#include "entities/HighScore.h"
#include "entities/Maze.h"
#include "entities/Player.h"
#include "images/Images.h"
#include "utils/Constants.h"
#include "utils/Font4x6.h"
#include "utils/GameSave.h"
#include "utils/Maths.h"
#include "utils/Palettes.h"
#include "utils/Platform.h"
#include "utils/Sound.h"


// The game in progress: score, lives and level. The high scores and the
// settings are gameSave's.

class Game {

  public:

    uint16_t score;
    uint8_t lives;
    uint8_t level;
    uint8_t wallStyle;

    Ghost ghosts[Constants::NumberGhosts];
    Player player;
    GameState gameState = GameState::SplashScreen;
    Maze maze;

    uint16_t stateTimer;    // frames left in the current timed state (Ready, Dying, Clear ..)
    uint16_t powerTimer;    // frames of fright left after a power pill
    uint8_t powerBurst;     // frames left of the power pill burst: a flash, then a ring bursting out
    uint16_t modeTimer;     // frames into the current scatter / chase phase
    bool scatter;           // ghosts head for their corners rather than chasing

    void resetPositions();
    uint16_t powerDuration() const;     // how long a power pill's fright lasts on this level, in frames
    void loadLevel();
    void newGame();

};

extern Game game;


// The view being drawn: the 3D view in play (Screen::ViewW x ViewH), or the
// whole screen on the title and the high scores.

struct View {
    int16_t w;              // columns
    int16_t h;              // rows
    int16_t horizon;        // the eye's height: the walls are centred on it
    uint16_t wallK;         // wall projection scale: smaller on the title, so the scenery sits further back
};

extern View view;
extern uint16_t zbuf[Screen::Width];        // each column's distance to its wall
extern Point camera;                        // camera direction: a unit vector in Q8

extern uint8_t chain;
extern uint8_t dyingAngle;                  // facing when caught
extern uint16_t dyingTurn;                  // how far to spin while dying: over a full turn, ending facing the ghost
extern uint8_t caughtBy;                    // the ghost that caught you: it turns to face you while you spin


// The whole game, a frame: update and draw the state (the original's loop()).
void game_Loop();

// The original's SplashScreen.ino
void splashScreen();

// The original's Title.ino
void title();

// The original's main .ino: the player, the ghosts and what happens when they meet.
void updatePlay();

// The original's Utils.ino
void sfx(uint16_t hz, uint8_t frames);
void updateGhosts();
uint8_t chooseDir(uint8_t i);

// The original's Render.ino
void renderView();
void drawGhost(uint8_t i, int16_t renderXPos, uint16_t depth, int16_t size, bool away = false, int8_t yOff = 0);
void drawMap(int16_t wx, int16_t wy, int16_t ww, int16_t wh, int16_t offX, int16_t offY, uint8_t cell);
void drawFullMap();
void drawHud();
void drawPowerBurst();
void drawGhostWarnings();
void centerBox(int16_t y, const char *s, uint8_t colour);
void readyBox();
// A sprite's letters in white, a band of colour passing through them (the
// title's banner, GAME OVER). Rows from ribbonRows down are drawn as they are.
void drawRibbon(const uint8_t *packed, int16_t x, int16_t y, uint8_t ribbonRows = 255);

// The original's HighScore.ino
void enterHighScores();
void highScore();
