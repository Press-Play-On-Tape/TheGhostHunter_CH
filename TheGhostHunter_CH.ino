// The Ghost Hunter, for CHGame.
//
// A first person Pac-Man: run the maze, eat the pellets, and keep away from
// Blinky, Pinky, Inky and Clyde, until a power pill turns the tables. The
// original is an Arduboy game (its files are kept in original/).
//
// The Arduboy's 96 x 64 view is 96 x 112 here (the same scale, just more to
// see), with the map beside it as tall as the view, and a HUD along the
// bottom: the four ghosts, the score, the lives and the power pill's gauge.
//
// The art is in art/*.png, at the size it is drawn: edit those, then run
// python3 scripts/make_art.py to rebuild src/images/Sprites.*.

// Arduino finds libraries from the sketch's own includes, so both are named here.
#include <CHGame.h>
#include <CHGfx.h>

#include "src/Game.h"

void setup() {

  chgame.boot();
  dbg::begin("TGH 1.0");
  gfx_begin(GFX_DIV2, GFX_12BPP);
  pal::init(Palettes::Splash);          // the splash's own colours; the game's come in after it
  pal::setCycling(false);               // 14 is the game's violet, not FX_A/FX_B
  chgame.setFrameRate(Constants::FrameRate);   // the original's rate: its timings count frames

  gameSave.load();
  Sound::begin(gameSave.record.soundOn);

  game.loadLevel();                     // the title's maze
  game.resetPositions();

}

void loop() {

  dbg::poll();
  if (!chgame.nextFrame()) return;
  chgame.pollButtons();

  pal::tick();
  audio::update();
  gfx_wait();                           // the last frame has gone: draw this one
  gameSave.flush();                     // a changed save is written here, clear of the flush
  pal::commit();

  game_Loop();                          // each state updates and draws the whole frame

  gfx_flushAsync();

}
