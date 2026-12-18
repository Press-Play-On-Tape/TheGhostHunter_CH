#include "Game.h"

Game game;

View view = { Screen::ViewW, Screen::ViewH, Screen::Horizon, Constants::WallProjectionScale };
uint16_t zbuf[Screen::Width];
Point camera;

uint8_t chain;
uint8_t dyingAngle;
uint16_t dyingTurn;
uint8_t caughtBy;


// ----------------------------------------------------------------------------
//  The game in progress (the original's src/Game.h).
//
void Game::resetPositions() {

  this->player.x = 9 * 256 + 128;
  this->player.y = 15 * 256 + 128;

  // face down the longest open corridor from the start cell (never a wall);
  // ties go to west, then east, north, south. Direction d is angle d * 64.

  const uint8_t PREF[4] = { 2, 0, 3, 1 };
  uint8_t bestRun = 0;
  this->player.angle = 128;

  for (uint8_t k = 0; k < 4; k++) {

    uint8_t d = PREF[k];
    uint8_t run = 0;

    while (run < Constants::MazeWidth && this->maze.cellOpen(9 + DX[d] * (run + 1), 15 + DY[d] * (run + 1))) {
      run++;
    }

    if (run > bestRun) {
      bestRun = run;
      this->player.angle = d * 64;
    }

  }

  this->player.targetAngle = this->player.angle;
  this->player.waitingTurn = 0;

  uint16_t delay = 60 - (this->level > 5 ? 50 : this->level * 10);

  for (uint8_t i = 0; i < Constants::NumberGhosts; i++) {
    Ghost &g = this->ghosts[i];
    g.prog = 0;
    g.fright = 0;
    g.eaten = false;
    g.timer = (i) * (delay + 30);
    g.state = GhostStates::Wait;
  }

  this->ghosts[0].cx = 9;
  this->ghosts[0].cy = 7;
  this->ghosts[0].dir = 2;
  this->ghosts[0].state = GhostStates::Active;
  this->ghosts[1].cx = 9;
  this->ghosts[1].cy = 9;
  this->ghosts[1].dir = 3;
  this->ghosts[2].cx = 8;
  this->ghosts[2].cy = 9;
  this->ghosts[2].dir = 0;
  this->ghosts[3].cx = 10;
  this->ghosts[3].cy = 9;
  this->ghosts[3].dir = 2;
  this->powerTimer = 0;
  this->powerBurst = 0;
  this->modeTimer = 0;
  this->scatter = true;

}

uint16_t Game::powerDuration() const {

  return this->level > 7 ? 80 : 240 - (this->level - 1) * 25;

}

void Game::loadLevel() {

  this->wallStyle = this->level ? (this->level - 1) % 3 : STYLE_SMOOTH;   // smooth, brick, rock, repeat
  this->maze.load(this->level);

}

void Game::newGame() {

  this->score = 0;
  #if DEBUG_ONE_LIFE
    this->lives = 1;
  #else
    this->lives = 3;
  #endif
  this->level = 1;
  this->loadLevel();
  this->resetPositions();
  this->gameState = GameState::Ready;
  this->stateTimer = 60;

}


// ----------------------------------------------------------------------------
//  A frame (the original's loop()): update the state and draw the whole
//  screen.
//
void game_Loop() {

  // The title and the high scores use the whole screen; play has the map
  // and the HUD beside and below its view.

  bool fullScreen = game.gameState == GameState::Title || game.gameState == GameState::HighScore;
  view.w = fullScreen ? Screen::Width : Screen::ViewW;
  view.h = fullScreen ? Screen::Height : Screen::ViewH;
  view.horizon = view.h / 2;
  view.wallK = game.gameState == GameState::Title ? Constants::WallProjectionScale / 2 : Constants::WallProjectionScale;   // title: walls at half height

  switch (game.gameState) {

    case GameState::SplashScreen:
      splashScreen();
      break;

    case GameState::Title:
      title();
      break;

    case GameState::Ready:

      renderView();
      drawHud();
      readyBox();

      if (!--game.stateTimer) {
        game.gameState = GameState::Play;
      }
      break;

    case GameState::Play:

      #if DEBUG_CLEAR_LEVEL

        if (platform.pressed(A_BUTTON) && platform.justPressed(B_BUTTON)) {

          for (uint8_t y = 0; y < Constants::MazeHeight; y++) {
            for (uint8_t x = 0; x < Constants::MazeWidth; x++) {
              game.maze.cells[y][x] &= ~(Constants::CellPellet | Constants::CellPower);
            }
          }

          game.maze.pelletsLeft = 0;
          game.gameState = GameState::Clear;
          game.stateTimer = 75;
          break;

        }

      #endif

      #if DEBUG_END_GAME

        if (platform.justPressed(B_BUTTON)) {
          game.lives = 0;
          enterHighScores();
          break;
        }

      #endif

      updatePlay();
      renderView();

      if (gameSave.record.showArrows) {
        drawGhostWarnings();
      }

      if (game.powerBurst) {
        drawPowerBurst();
        game.powerBurst--;
      }

      // B held: the whole maze, over the view ..

      #if !DEBUG_END_GAME
        if (platform.pressed(B_BUTTON)) {
          drawFullMap();
        }
      #endif

      drawHud();
      break;

    case GameState::Dying:

      {
        // spin out, slowing down so the turn ends facing the ghost that caught you
        // ease out: progress p = 1 - (1 - e/N)^2, from Constants::DeathSpin (64 steps) so p = 64 lands exactly on the ghost
        uint8_t p = Constants::DeathSpin[Constants::DyingFramesCount - game.stateTimer];
        game.player.angle = dyingAngle + (uint8_t)((dyingTurn * p) >> 6);
      }

      renderView();
      drawHud();
      centerBox(view.horizon - 4, "CAUGHT!", Colour::Red);
      sfx(200 + game.stateTimer * 16, 1);

      if (!--game.stateTimer) {

        if (--game.lives == 0) {
          game.gameState = GameState::Over;
        }
        else {
          game.resetPositions();
          game.gameState = GameState::Ready;
          game.stateTimer = 45;
        }

      }
      break;

    case GameState::Clear:

      renderView();
      drawHud();

      if (platform.frameCount() & 4) {
        centerBox(view.horizon - 4, "ALL CLEAR!", Colour::Gold);
      }

      if ((game.stateTimer & 7) == 0) {
        sfx(400 + (75 - game.stateTimer) * 12, 3);
      }

      if (!--game.stateTimer) {
        game.level++;
        game.loadLevel();
        game.resetPositions();
        game.gameState = GameState::Ready;
        game.stateTimer = 45;
      }
      break;

    case GameState::Over:

      renderView();
      drawHud();
      drawRibbon(Images::GameOver, (Screen::Width - Images::width(Images::GameOver)) / 2, (Screen::ViewH - Images::height(Images::GameOver)) / 2,
                 Constants::GameOverLetterRows);       // PRESS A below stays white

      if (platform.justPressed(A_BUTTON)) {
        enterHighScores();
      }
      break;

    case GameState::HighScore:
      highScore();
      break;

  }

}


// ----------------------------------------------------------------------------
//  The Press Play On Tape splash, as The Curse of AstaroK has it
//  (art/Splash_*.png), in its own palette (Palettes::Splash, loaded in
//  setup()). The game's palette comes in when it is left. The original's
//  1.6 s loop: a quarter is 12 frames at 30 fps.
//
namespace {

  constexpr uint8_t ppotFrames = 48;
  uint8_t splashDelay = 16;           // so a press left over from the menu does not skip it

}

void splashScreen() {

  if (splashDelay > 0) {
    splashDelay--;
  }
  else if (platform.justPressedButtons() > 0) {

    platform.seed(micros());          // the original's initRandomSeed(): when the player pressed
    pal::init(Palettes::Game);
    game.gameState = GameState::Title;
    gfx_clear(Colour::Black);
    return;

  }

  constexpr int16_t CentreY = 32;

  gfx_clear(Colour::Black);
  Images::draw(Images::Splash_PPOT, 32, CentreY + 17);

  uint8_t y = 17;

  switch (platform.getFrameCount(ppotFrames)) {

    case (ppotFrames * 1 / 4) ... (ppotFrames * 2 / 4) - 1:
      y = 30;
      [[fallthrough]];

    case 0 ... (ppotFrames * 1 / 4) - 1:
      Images::draw(Images::Splash_Arrow, 91, CentreY + 25);
      break;

    case (ppotFrames * 2 / 4) ... (ppotFrames * 3 / 4) - 1:
      y = 31;
      break;

    default:
      y = 32;
      break;

  }

  // At y = 17 the dot sits on the tape's border, so it is not drawn.

  if (y != 17) gfx_pixel(52, CentreY + y, Palettes::SplashColour::White);

  if (y % 2 == 0) {
    Images::draw(Images::Splash_Spindle, 45, CentreY + 28);
  }

}


// ----------------------------------------------------------------------------
//  The title: a slow spin through the maze behind the banner, on the whole
//  screen. A starts; B steps through the settings (sound and the warning
//  arrows). START held goes back to the menu (the library's).
//
void title() {

  // Slow spin demo behind the title, from the junction at (4,13) ..

  game.player.x = 4 * 256 + 128;
  game.player.y = 13 * 256 + 128;
  game.player.angle = platform.frameCount();

  renderView();

  drawRibbon(Images::Banner, 0, (Screen::Height - Images::height(Images::Banner)) / 2);

  // The settings icon, frames in order: sound on + arrows, sound on, arrows, neither ..

  uint8_t setting = !Sound::isOn() * 2 + !gameSave.record.showArrows;
  Images::draw(Images::Sounds[setting], Screen::Width - 29, Screen::Height - 12);

  if (platform.justPressed(A_BUTTON)) {
    game.newGame();
  }

  // B steps on to the next setting ..

  if (platform.justPressed(B_BUTTON)) {

    // Sound on / off, then arrows flip each time the sound comes back on:
    // sound + arrows, arrows, sound, neither, and round again.

    Sound::setOn(!Sound::isOn());
    gameSave.record.soundOn = Sound::isOn();

    if (Sound::isOn()) {
      gameSave.record.showArrows = !gameSave.record.showArrows;
    }

    gameSave.changed();
    sfx(880, 3);

  }

}
