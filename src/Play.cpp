#include "Game.h"

// ----------------------------------------------------------------------------
//  Play: the player, the ghosts and what happens when they meet (the
//  original's main .ino and its Utils.ino).
//

namespace {

  const uint8_t CORNER_X[4] = { 1, 17, 1, 17 };
  const uint8_t CORNER_Y[4] = { 1, 1, 19, 19 };


  // The player's collision box is almost the full corridor width (a cell is
  // 256 units), so you always stay centred in the tunnel and can't drift into
  // corners when moving at an angle.

  constexpr int16_t PLAYER_R = 127;     // max: a cell is 256 wide, so 127 leaves no room to drift off-centre

  bool blocked(int16_t x, int16_t y) {
    return game.maze.wallAt(x - PLAYER_R, y - PLAYER_R) || game.maze.wallAt(x + PLAYER_R, y - PLAYER_R) ||
           game.maze.wallAt(x - PLAYER_R, y + PLAYER_R) || game.maze.wallAt(x + PLAYER_R, y + PLAYER_R);
  }


  // Cornering assist: a move along one axis hit a wall. If the cell in that
  // direction (from the cell we're in) is open, slide along the other axis
  // toward the cell centre so we line up with the side passage.
  // 'across' is the coordinate we nudge.

  void cornerAssist(int16_t &across, int8_t dirX, int8_t dirY, int16_t amount) {

    int8_t cx = game.player.x >> 8;
    int8_t cy = game.player.y >> 8;

    if (!game.maze.cellOpen(cx + dirX, cy + dirY)) {
      return;
    }

    int16_t d = (int16_t)((dirX ? cy : cx) * 256 + 128) - across;
    amount = abs(amount);

    if (d > amount) {
      d = amount;
    }
    else if (d < -amount) {
      d = -amount;
    }

    int16_t old = across;
    across += d;

    if (blocked(game.player.x, game.player.y)) {
      across = old;
    }

  }


  // Move along one axis; if blocked and 'assist' is set, line up with an
  // opening ahead and retry. If still blocked, slide right up to the wall so
  // the player ends exactly centred and can turn the corner.

  void moveAxis(bool isX, int16_t m, bool assist) {

    if (!m) {
      return;
    }

    int16_t &p = isX ? game.player.x : game.player.y;
    int8_t s = m > 0 ? 1 : -1;

    if (!blocked(game.player.x + (isX ? m : 0), game.player.y + (isX ? 0 : m))) {
      p += m;
      return;
    }

    if (assist) {

      cornerAssist(isX ? game.player.y : game.player.x, isX ? s : 0, isX ? 0 : s, m);

      if (!blocked(game.player.x + (isX ? m : 0), game.player.y + (isX ? 0 : m))) {
        p += m;
        return;
      }

    }

    while (m != 0 && blocked(game.player.x + (isX ? m : 0), game.player.y + (isX ? 0 : m))) {
      m -= s;
    }

    p += m;

  }


  // Move along the axis we're mostly heading first (with cornering assist),
  // then the minor axis without it, so the two never fight at junctions ..

  void tryMove(int16_t mx, int16_t my) {

    if (abs(mx) >= abs(my)) {
      moveAxis(true, mx, true);
      moveAxis(false, my, false);
    }
    else {
      moveAxis(false, my, true);
      moveAxis(true, mx, false);
    }

    // Test to see if the world has wrapped (ie we have moved X from one side to another) ..

    game.player.wrap();

  }

  void updatePlayer() {

    const int16_t SPD = 22;
    bool strafe = platform.pressed(A_BUTTON);

    // move along the way being turned to, so a turn into a side corridor takes at once ..

    int16_t fx = (icos(game.player.targetAngle) * SPD) >> 8;
    int16_t fy = (isin(game.player.targetAngle) * SPD) >> 8;

    if (strafe) {

      if (platform.pressed(LEFT_BUTTON)) {
        tryMove(fy, -fx);
      }

      if (platform.pressed(RIGHT_BUTTON)) {
        tryMove(-fy, fx);
      }

    }
    else {

      // each press turns a quarter turn. Running forward, the turn waits (while the
      // button is held) until there's an opening to turn into ..

      if (platform.justPressed(LEFT_BUTTON)) {
        game.player.waitingTurn = -64;
      }

      if (platform.justPressed(RIGHT_BUTTON)) {
        game.player.waitingTurn = 64;
      }

      if (game.player.waitingTurn) {

        bool held = platform.pressed(game.player.waitingTurn < 0 ? LEFT_BUTTON : RIGHT_BUTTON);
        uint8_t newDir = (uint8_t)(game.player.targetAngle + game.player.waitingTurn) >> 6;
        int8_t cx = game.player.x >> 8;
        int8_t cy = game.player.y >> 8;

        if (!held) {
          game.player.waitingTurn = 0;
        }
        else if (!platform.pressed(UP_BUTTON) || game.maze.cellOpen(cx + DX[newDir], cy + DY[newDir])) {
          game.player.targetAngle += game.player.waitingTurn;
          game.player.waitingTurn = 0;
        }

      }

    }

    // .. which the view swings round to over a few frames

    int8_t turnLeft = game.player.targetAngle - game.player.angle;

    if (turnLeft > 0) {
      game.player.angle += Constants::TurnSpeed;
    }
    else if (turnLeft < 0) {
      game.player.angle -= Constants::TurnSpeed;
    }

    if (platform.pressed(UP_BUTTON)) {
      tryMove(fx, fy);
    }

    if (platform.pressed(DOWN_BUTTON)) {
      tryMove(-fx / 2, -fy / 2);
    }

    uint8_t cx = game.player.x >> 8;
    uint8_t cy = game.player.y >> 8;
    uint8_t &cell = game.maze.cells[cy][cx];

    if (cell & Constants::CellPellet) {

      cell &= ~Constants::CellPellet;
      game.score += 1;
      game.maze.pelletsLeft--;
      sfx((game.maze.pelletsLeft & 1) ? 660 : 880, 1);

    }
    else if (cell & Constants::CellPower) {

      cell &= ~Constants::CellPower;
      game.score += 5;
      game.maze.pelletsLeft--;
      game.powerTimer = game.powerDuration();
      game.powerBurst = Constants::PowerBurstFrames;
      chain = 0;

      for (uint8_t i = 0; i < Constants::NumberGhosts; i++) {

        Ghost &g = game.ghosts[i];

        if (g.state != GhostStates::Wait) {

          if (!g.fright && g.state == GhostStates::Active) {
            g.reverse();
          }

          g.fright = 1;

        }

      }

      sfx(220, 6);

    }

  }

  void checkCollisions() {

    for (uint8_t i = 0; i < Constants::NumberGhosts; i++) {

      Ghost &g = game.ghosts[i];
      Point pos = g.position();
      int16_t dx = Maze::wrapDX(pos.x - game.player.x);
      int16_t dy = pos.y - game.player.y;

      if (abs(dx) < 150 && abs(dy) < 150) {

        if (g.fright) {
          game.score += 20 << chain;
          if (chain < 3) {
            chain++;
          }
          g.cx = 9;
          g.cy = 9;
          g.dir = 3;
          g.prog = 0;
          g.state = GhostStates::Wait;
          g.timer = 75;
          g.fright = 0;
          g.eaten = true;
          sfx(1400, 5);
        }
        else if (g.state != GhostStates::Wait) {
          game.gameState = GameState::Dying;
          game.stateTimer = Constants::DyingFramesCount;
          dyingAngle = game.player.angle;
          caughtBy = i;
          dyingTurn = 256 + (uint8_t)(angleTo(dx, dy) - dyingAngle);   // one full turn plus whatever's left to face it
          return;
        }

      }

    }

  }

}

void updatePlay() {

  updatePlayer();

  // alternate between scattering to corners and hunting

  game.modeTimer++;

  if (game.scatter && game.modeTimer > 210) {
    game.scatter = false;
    game.modeTimer = 0;
  }
  else if (!game.scatter && game.modeTimer > 600) {
    game.scatter = true;
    game.modeTimer = 0;
  }

  if (game.powerTimer) {
    game.powerTimer--;
    if (!game.powerTimer) {
      for (uint8_t i = 0; i < Constants::NumberGhosts; i++) {
        game.ghosts[i].fright = 0;
      }
    }
  }

  checkCollisions();
  if (game.gameState != GameState::Play) {
    return;
  }

  updateGhosts();

  checkCollisions();
  if (game.gameState != GameState::Play) {
    return;
  }

  if (game.maze.pelletsLeft == 0) {
    game.gameState = GameState::Clear;
    game.stateTimer = 75;
  }

}


// ----------------------------------------------------------------------------
//  The original's Utils.ino.
//
void sfx(uint16_t hz, uint8_t frames) {

  Sound::tone(hz, frames);

}

void updateGhosts() {

  for (uint8_t i = 0; i < Constants::NumberGhosts; i++) {

    Ghost &g = game.ghosts[i];

    if (g.state == GhostStates::Wait) {

      if (g.timer) {
        g.timer--;
      }
      else {
        g.state = GhostStates::Leave;
        g.prog = 0;
        g.dir = chooseDir(i);
      }

      continue;

    }

    g.prog += g.speed(game.level);

    while (g.prog >= 256) {

      g.prog -= 256;
      g.cx = Maze::wrapCX(g.cx + DX[g.dir]);
      g.cy += DY[g.dir];

      if (g.state == GhostStates::Leave && g.cy <= 7) {
        g.state = GhostStates::Active;
        g.eaten = false;
      }

      g.dir = chooseDir(i);

    }

  }

}


// Pick the next direction at a cell centre: never reverse unless forced ..

uint8_t chooseDir(uint8_t i) {

  Ghost &g = game.ghosts[i];
  uint8_t rev = (g.dir + 2) & 3;
  int8_t tx;
  int8_t ty;
  bool randomPick = g.fright || (i == 3 && g.state == GhostStates::Active && !game.scatter);

  if (g.state == GhostStates::Leave) {

    tx = 9;
    ty = 7;

  }
  else if (game.scatter) {

    tx = CORNER_X[i];
    ty = CORNER_Y[i];

  }
  else {

    int8_t pcx = game.player.x >> 8;
    int8_t pcy = game.player.y >> 8;
    uint8_t pd = ((uint8_t)(game.player.angle + 32) >> 6) & 3;

    switch (i) {

      case 0: // hunter
        tx = pcx;
        ty = pcy;
        break;

      case 1: // cutter
        tx = pcx + 4 * DX[pd];
        ty = pcy + 4 * DY[pd];
        break;

      case 2: // shy
        {
          int16_t ddx = pcx - g.cx;
          int16_t ddy = pcy - g.cy;
          if (ddx * ddx + ddy * ddy > 36) {
            tx = pcx;
            ty = pcy;
          }
          else {
            tx = CORNER_X[2];
            ty = CORNER_Y[2];
          }
        }
        break;

      default: // wanderer
        tx = pcx;
        ty = pcy;
        break;

    }

  }

  uint8_t best = 255;
  int16_t bestScore = 32767;

  for (uint8_t d = 0; d < 4; d++) {

    if (d == rev) {
      continue;
    }

    int8_t nx = g.cx + DX[d];
    int8_t ny = g.cy + DY[d];

    if (!game.maze.cellOpen(nx, ny)) {
      continue;
    }

    // don't wander back into the den from outside

    if (g.state == GhostStates::Active && nx == 9 && ny == 8 && d == 1) {
      continue;
    }

    int16_t s;

    if (randomPick) {
      s = platform.random(1000);
    }
    else {
      int16_t ex = tx - nx;
      int16_t ey = ty - ny;
      s = ex * ex + ey * ey;
    }

    if (s < bestScore) {
      bestScore = s;
      best = d;
    }

  }

  return best == 255 ? rev : best;

}
