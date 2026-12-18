#include "Game.h"

// ----------------------------------------------------------------------------
//  Around the 3D view: the map on the right, the HUD along the bottom, and
//  the messages over the view (the original's drawMap(), drawHud() and
//  textBox()).
//
//  The map is the original's, 3 pixels a cell, but as tall as the view: the
//  whole maze top to bottom (63 pixels; it sits in the middle), 10 cells
//  across, following the player and stopping at the maze's sides so none of
//  the panel is wasted. Held, B shows the whole maze over the view, 5 pixels
//  a cell.
//
//  The HUD: the four ghosts, each in its colour while it hunts, white while
//  it runs from you, hollow once eaten (until it is out of the den again);
//  then the score and the lives. After a power pill a gauge takes the
//  score's and the lives' place, emptying as the fright wears off.
//

namespace {

  // The tiny ghost on the map, at 3 pixels a cell: a domed top, a body, a ragged hem ..

  const int8_t TinyGhost[6][2] = { { 0, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 1, 1 } };

  // .. and at 5: 1 body, 2 an eye.

  const uint8_t SmallGhost[5][5] = {
    { 0, 1, 1, 1, 0 },
    { 1, 1, 1, 1, 1 },
    { 1, 2, 1, 2, 1 },
    { 1, 1, 1, 1, 1 },
    { 1, 0, 1, 0, 1 },
  };

  struct Window {
    int16_t x, y, w, h;

    void pixel(int16_t px, int16_t py, uint8_t c) const {
      if (px >= 0 && py >= 0 && px < w && py < h) gfx_pixel(x + px, y + py, c);
    }
  };

  uint8_t ghostColour(uint8_t i) {

    const Ghost &g = game.ghosts[i];

    if (g.fright) {
      bool flash = game.powerTimer < 60 && (platform.frameCount() & 4);
      return flash ? Colour::White : Colour::Frightened;
    }

    return Colour::Ghost[i];

  }

}


// Draw the maze, cell pixels a cell, into a window. The offset is the map
// pixel at the window's top-left corner. Walls are outlines, lit only on the
// pixels that face an open neighbour (the original's 3 pixel scheme, at any
// size) ..

void drawMap(int16_t wx, int16_t wy, int16_t ww, int16_t wh, int16_t offX, int16_t offY, uint8_t cell) {

  Window win = { wx, wy, ww, wh };
  bool blink = platform.frameCount() & 8;
  int8_t mid = cell / 2;

  for (int8_t cy = 0; cy < Constants::MazeHeight; cy++) {

    int16_t py = cy * cell - offY;
    if (py + cell <= 0 || py >= wh) continue;

    for (int8_t cx = 0; cx < Constants::MazeWidth; cx++) {

      int16_t px = cx * cell - offX;
      if (px + cell <= 0 || px >= ww) continue;

      uint8_t c = game.maze.cells[cy][cx];

      if (c & Constants::CellWall) {

        bool l = game.maze.cellOpen(cx - 1, cy);
        bool r = game.maze.cellOpen(cx + 1, cy);
        bool u = game.maze.cellOpen(cx, cy - 1);
        bool d = game.maze.cellOpen(cx, cy + 1);
        bool ul = game.maze.cellOpen(cx - 1, cy - 1);       // diagonals close inside corners
        bool ur = game.maze.cellOpen(cx + 1, cy - 1);
        bool dl = game.maze.cellOpen(cx - 1, cy + 1);
        bool dr = game.maze.cellOpen(cx + 1, cy + 1);

        if (!(l || r || u || d || ul || ur || dl || dr)) continue;

        for (uint8_t j = 0; j < cell; j++) {

          bool top = j == 0, bottom = j == cell - 1;

          for (uint8_t i = 0; i < cell; i++) {

            bool left = i == 0, right = i == cell - 1;
            bool on = (left && l) || (right && r) || (top && u) || (bottom && d) ||
                      (left && top && ul) || (right && top && ur) || (left && bottom && dl) || (right && bottom && dr);

            if (on) win.pixel(px + i, py + j, Colour::MapWall);

          }

        }

      }
      else if (c & Constants::CellPellet) {

        win.pixel(px + mid, py + mid, Colour::Gold);

      }
      else if (c & Constants::CellPower) {

        win.pixel(px + mid, py + mid, Colour::Gold);

        if (cell >= 5) {                                    // a bigger pill, then the glow round it
          win.pixel(px + mid - 1, py + mid, Colour::Gold);
          win.pixel(px + mid + 1, py + mid, Colour::Gold);
          win.pixel(px + mid, py + mid - 1, Colour::Gold);
          win.pixel(px + mid, py + mid + 1, Colour::Gold);
        }

        if (blink) {
          int8_t e = cell >= 5 ? 2 : 1;
          win.pixel(px + mid - e, py + mid, Colour::Violet);
          win.pixel(px + mid + e, py + mid, Colour::Violet);
          win.pixel(px + mid, py + mid - e, Colour::Violet);
          win.pixel(px + mid, py + mid + e, Colour::Violet);
        }

      }

    }

  }

  // The ghosts, in their colours ..

  for (uint8_t i = 0; i < Constants::NumberGhosts; i++) {

    Point pos = game.ghosts[i].position();   // no wrap: a ghost across the side tunnel isn't shown on the near side
    int16_t gx = (((int32_t)pos.x * cell) >> 8) - offX;
    int16_t gy = (((int32_t)pos.y * cell) >> 8) - offY;
    uint8_t colour = ghostColour(i);

    if (cell < 5) {
      for (const int8_t *p : TinyGhost) win.pixel(gx + p[0], gy + p[1], colour);
    }
    else {
      for (uint8_t y = 0; y < 5; y++) {
        for (uint8_t x = 0; x < 5; x++) {
          if (SmallGhost[y][x]) win.pixel(gx - 2 + x, gy - 2 + y, SmallGhost[y][x] == 2 ? Colour::White : colour);
        }
      }
    }

  }

  // .. and the player: an arrow pointing the way you're facing.

  int16_t playerX = (((int32_t)game.player.x * cell) >> 8) - offX;
  int16_t playerY = (((int32_t)game.player.y * cell) >> 8) - offY;
  uint8_t frame = (uint8_t)(game.player.angle + 16) >> 5;

  if (playerX >= 0 && playerX < ww && playerY >= 0 && playerY < wh) {
    Images::draw(Images::Arrows[frame], wx + playerX - 2, wy + playerY - 2);
  }

}


// B held: the whole maze over the view.

void drawFullMap() {

  constexpr int16_t w = Constants::MazeWidth * Screen::FullMapCell;
  constexpr int16_t h = Constants::MazeHeight * Screen::FullMapCell;

  gfx_fillRect(0, 0, Screen::ViewW, Screen::ViewH, Colour::Black);
  drawMap((Screen::ViewW - w) / 2, (Screen::ViewH - h) / 2, w, h, 0, 0, Screen::FullMapCell);

}


void drawHud() {

  // The map: 3 pixels a cell, following the player across and stopping at
  // the maze's sides; up and down the whole maze fits, so it sits in the middle.

  constexpr int16_t mazeW = Constants::MazeWidth * Screen::MapCell;
  constexpr int16_t mazeH = Constants::MazeHeight * Screen::MapCell;

  int16_t offX = (((int32_t)game.player.x * Screen::MapCell) >> 8) - Screen::MapW / 2;
  if (offX > mazeW - Screen::MapW) offX = mazeW - Screen::MapW;
  if (offX < 0) offX = 0;

  int16_t offY;

  if (mazeH <= Screen::MapH) {
    offY = -(Screen::MapH - mazeH) / 2;
  }
  else {
    offY = (((int32_t)game.player.y * Screen::MapCell) >> 8) - Screen::MapH / 2;
    if (offY > mazeH - Screen::MapH) offY = mazeH - Screen::MapH;
    if (offY < 0) offY = 0;
  }

  gfx_fillRect(Screen::MapX, 0, Screen::MapW, Screen::MapH, Colour::Black);
  drawMap(Screen::MapX, 0, Screen::MapW, Screen::MapH, offX, offY, Screen::MapCell);


  // The HUD ..

  gfx_fillRect(0, Screen::HudY, Screen::Width, Screen::Height - Screen::HudY, Colour::Black);


  // The dividers, each with a black line either side: down between the view
  // and the map, and across above the HUD, the one meeting the other. Drawn
  // after the map (the player's arrow can reach them) and over the view's
  // last column and row.

  gfx_vline(Screen::ViewW - 1, 0, Screen::ViewH, Colour::Black);
  gfx_vline(Screen::ViewW + 1, 0, Screen::ViewH, Colour::Black);
  gfx_hline(0, Screen::HudY - 1, Screen::Width, Colour::Black);
  gfx_hline(0, Screen::HudY + 1, Screen::Width, Colour::Black);
  gfx_vline(Screen::ViewW, 0, Screen::HudY, Colour::Divider);
  gfx_hline(0, Screen::HudY, Screen::Width, Colour::Divider);


  // The ghosts: hunting in their colours, running away white (flashing back
  // to their colours as the fright wears off), hollow once eaten ..

  bool ending = game.powerTimer < 60 && (platform.frameCount() & 4);

  for (uint8_t i = 0; i < Constants::NumberGhosts; i++) {

    const Ghost &g = game.ghosts[i];
    int16_t x = Screen::HudGhostX + i * Screen::HudGhostStep;

    if (g.eaten) {
      Images::drawRecoloured(Images::HUD_GhostDead, x, Screen::HudIconY, Colour::Red, Colour::Ghost[i]);
    }
    else if (g.fright && !ending) {
      Images::drawRecoloured(Images::HUD_GhostScared, x, Screen::HudIconY, Colour::Red, Colour::Ghost[i]);
    }
    else {
      Images::drawRecoloured(Images::HUD_Ghost, x, Screen::HudIconY, Colour::Red, Colour::Ghost[i]);
    }

  }


  // After a power pill: how long the fright has left, over the score and the
  // lives. It blinks with the ghosts when they're about to recover ..

  if (game.powerTimer) {

    constexpr int16_t x = Screen::GaugeX, y = Screen::HudIconY, w = Screen::GaugeW, h = Screen::GaugeH;

    gfx_rect(x, y, w, h, Colour::Violet);

    uint16_t fill = (uint32_t)game.powerTimer * (w - 4) / game.powerDuration();
    if (fill < 1) fill = 1;
    if (fill > w - 4) fill = w - 4;

    if (!ending) {
      gfx_fillRect(x + 2, y + 2, fill, h - 4, Colour::Gold);
    }

    return;

  }


  // .. otherwise the score, and the lives, right to left.

  font4x6.setTextColor(Colour::White);
  font4x6.setCursor(Screen::HudScoreX, Screen::HudTextY);
  font4x6.print("SC:");
  font4x6.printNumber(game.score, 5);

  uint8_t n = game.lives < 4 ? game.lives : 4;

  for (uint8_t k = 0; k < n; k++) {
    Images::draw(Images::HUD_Life, Screen::HudLivesX - k * Screen::HudLivesStep, Screen::HudLivesY);
  }

}


// ---------------------------------------------------------------- text

// Text on a black box with 3 clear pixels on every side, a border and a
// black line round that
// (Font4x6 glyphs occupy y+1 .. y+6).

namespace {

  void textBox(int16_t x, int16_t y, const char *s, uint8_t colour) {

    int16_t w = Font4x6::textWidth(s) + 2 * 3;
    gfx_fillRect(x - 3, y + 1 - 3, w, 6 + 2 * 3, Colour::Black);
    gfx_rect(x - 4, y + 1 - 4, w + 2, 6 + 2 * 3 + 2, Colour::Divider);
    gfx_rect(x - 5, y + 1 - 5, w + 4, 6 + 2 * 3 + 4, Colour::Black);
    font4x6.setTextColor(colour);
    font4x6.setCursor(x, y);
    font4x6.print(s);

  }

}

void centerBox(int16_t y, const char *s, uint8_t colour) {

  textBox((view.w - Font4x6::textWidth(s)) / 2, y, s, colour);

}

// LEVEL n and READY!, centred in the view.

void readyBox() {

  int16_t y = view.horizon - 14;

  gfx_fillRect(22, y, 52, 22, Colour::Black);
  gfx_rect(21, y - 1, 54, 24, Colour::Divider);
  gfx_rect(20, y - 2, 56, 26, Colour::Black);

  font4x6.setTextColor(Colour::White);
  font4x6.setCursor(game.level < 10 ? 32 : 30, y + 3);
  font4x6.print("LEVEL ");
  font4x6.print((uint16_t)game.level);

  font4x6.setTextColor(Colour::Gold);
  font4x6.setCursor(33, y + 12);
  font4x6.print("READY!");

}


// ---------------------------------------------------------------- banner

// The title's banner (GHOST HUNTER) and GAME OVER in white, with a band of colour sweeping through it
// on a slant, left to right, then a pause before the next. art/Banner.png
// and art/GameOver.png paint the letters white and their shadows (the thin lines down and to
// the right of each) Wall1: in the band, a shadow takes a darker colour
// than its letter. Outside the band both are white. Black stays black.
//
// The palette has no spare entries, so each colour's darker partner is the
// nearest darker colour already in it. Red is left out of the band: there
// is nothing darker that is still red.

namespace {

  struct WaveColour { uint8_t face, shadow; };

  constexpr WaveColour WaveColours[] = {
    { Colour::Gold,   Colour::Orange },
    { Colour::Orange, Colour::Red },
    { Colour::Pink,   Colour::Violet },
    { Colour::Violet, Colour::Frightened },
    { Colour::Cyan,   Colour::Wall1 },
  };
  constexpr int16_t WaveStep = 7;                 // pixels of each colour
  constexpr int16_t WaveWidth = sizeof(WaveColours) / sizeof(WaveColours[0]) * WaveStep;
  constexpr int16_t WaveSlant = 2;                // the band leans: a pixel across every 2 rows
  constexpr int16_t WaveSpeed = 3;                // pixels a frame
  constexpr int16_t WavePeriod = 270;             // a pass is 128 + 20 + 35 pixels; the rest is a pause

  // The colour of a face (or shadow) pixel: the band's (row counted up from
  // the banner's foot, so the band leans forwards), or white.

  uint8_t waveColour(int16_t x, int16_t rise, int16_t head, bool shadow) {

    int16_t d = head - (x + rise / WaveSlant);
    if (d < 0 || d >= WaveWidth) return Colour::White;

    const WaveColour &c = WaveColours[d / WaveStep];
    return shadow ? c.shadow : c.face;

  }

}

void drawRibbon(const uint8_t *packed, int16_t left, int16_t y, uint8_t ribbonRows) {

  const uint8_t *spr = Images::unpack(packed);
  uint8_t h = spr[1];
  const uint8_t *p = spr + 2;
  int16_t head = (int16_t)(platform.frameCount() * WaveSpeed % WavePeriod);

  if (ribbonRows > h) ribbonRows = h;

  for (uint8_t row = 0; row < h; row++) {

    uint8_t n = *p++;
    int16_t x = 0;
    int16_t rise = ribbonRows - row;          // the band leans forwards from the letters' foot

    for (uint8_t k = 0; k < n; k++) {

      uint8_t run = *p++;
      uint8_t len = (run >> 4) + 1;
      uint8_t colour = run & 15;

      if (colour == Colour::Clear) {

        // see-through

      }
      else if (colour == Colour::Black || row >= ribbonRows) {

        gfx_hline(left + x, y + row, len, colour);     // outlines, and anything below the letters, as drawn

      }
      else {

        // The letters (or their shadows): white or the band, in spans of
        // one colour.

        bool shadow = colour != Colour::White;
        int16_t x0 = x, x1 = x + len;

        while (x0 < x1) {
          uint8_t c = waveColour(x0, rise, head, shadow);
          int16_t e = x0 + 1;
          while (e < x1 && waveColour(e, rise, head, shadow) == c) e++;
          gfx_hline(left + x0, y + row, e - x0, c);
          x0 = e;
        }

      }

      x += len;

    }

  }

}
