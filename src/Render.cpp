#include "Game.h"

// ----------------------------------------------------------------------------
//  The 3D view (the original's Render.ino), in colour.
//
//  The original drew in white on black, shading the walls with a dither by
//  distance. Here the same levels (0 .. 16, wallLevel()) pick a colour from
//  the walls' six blues and black (Colour::Shade), dithered 2 x 2 between
//  neighbouring shades: the nearest walls are the brightest blue, fading to
//  the darkest and then black down a corridor. A wall's top and bottom edges
//  are drawn two shades brighter, a neon outline; the brick and rock joints
//  are darker on near walls and lighter on far ones, as the original's were.
//
//  The view is view.w x view.h at the top left of the screen: 96 x 112 in
//  play (the original's 96 x 64, taller), the whole screen on the title.
//

namespace {

  uint8_t fkey[Screen::Width];


  // ---------------------------------------------------------------- pixels

  // A pixel straight into the framebuffer: no checks.

  inline void plot(int16_t x, int16_t y, uint8_t c) {
    uint8_t &b = gfx_fb[y * GFX_FB_STRIDE + (x >> 1)];
    b = (x & 1) ? (uint8_t)((b & 0x0F) | (c << 4)) : (uint8_t)((b & 0xF0) | c);
  }

  // A pixel, if it is in the view.

  inline void viewPixel(int16_t x, int16_t y, uint8_t c) {
    if ((uint16_t)x < (uint16_t)view.w && (uint16_t)y < (uint16_t)view.h) plot(x, y, c);
  }

  // A vertical span of the view (inclusive), clipped ..

  void span(int16_t x, int16_t y0, int16_t y1, uint8_t c) {

    if (x < 0 || x >= view.w) return;
    if (y0 < 0) y0 = 0;
    if (y1 > view.h - 1) y1 = view.h - 1;

    for (int16_t y = y0; y <= y1; y++) plot(x, y, c);

  }

  // .. or one in two colours, alternating down the rows: cEven on the even ones.

  void span2(int16_t x, int16_t y0, int16_t y1, uint8_t cEven, uint8_t cOdd) {

    if (x < 0 || x >= view.w) return;
    if (y0 < 0) y0 = 0;
    if (y1 > view.h - 1) y1 = view.h - 1;

    for (int16_t y = y0; y <= y1; y++) plot(x, y, (y & 1) ? cOdd : cEven);

  }

  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c) {

    for (int16_t i = 0; i < w; i++) span(x + i, y, y + h - 1, c);

  }

  // A disc of radius r (as the original's fillCircle()), clipped to the view.

  void fillCircle(int16_t cx, int16_t cy, int16_t r, uint8_t c) {

    int16_t rr = r * r + r;

    for (int16_t dy = -r; dy <= r; dy++) {
      for (int16_t dx = -r; dx <= r; dx++) {
        if (dx * dx + dy * dy <= rr) viewPixel(cx + dx, cy + dy, c);
      }
    }

  }

  // A disc d pixels across, centred as the original's pellet sprites were
  // (its top left d / 2 up and left of cx, cy), drawn only in the columns
  // where nothing nearer than depth is in front.

  void disc(int16_t cx, int16_t cy, uint8_t d, uint8_t c, uint16_t depth) {

    int16_t x0 = cx - d / 2;
    int16_t y0 = cy - d / 2;
    int16_t lim = d * d - d;

    for (int16_t i = 0; i < d; i++) {

      int16_t x = x0 + i;
      if (x < 0 || x >= view.w || zbuf[x] <= depth) continue;

      int16_t a = 2 * i + 1 - d;

      for (int16_t j = 0; j < d; j++) {
        int16_t b = 2 * j + 1 - d;
        if (a * a + b * b <= lim) viewPixel(x, y0 + j, c);
      }

    }

  }


  // ---------------------------------------------------------------- shades

  // A shade between two of Colour::Shade: the darker, s, and how many of
  // four pixels (0 .. 3) are the next one up, in a 2 x 2 ordered dither.

  struct Tone {
    uint8_t s;
    uint8_t f;
  };

  const uint8_t Bayer2[2][2] = { { 0, 2 }, { 3, 1 } };

  // Wall level 0..16 (wallLevel()) to a tone: 0 is black, 16 the brightest blue.

  inline Tone toneOf(uint8_t lv) {
    uint8_t q = lv * 3 / 2;                     // 0 .. 24: quarters of the 6 steps
    return Tone { (uint8_t)(q >> 2), (uint8_t)(q & 3) };
  }

  inline uint8_t toneColour(Tone t, int16_t x, int16_t y) {
    uint8_t s = (Bayer2[y & 1][x & 1] < t.f) ? t.s + 1 : t.s;
    return Colour::Shade[s];
  }

  // The wall's top and bottom edges: two shades brighter.

  inline uint8_t edgeColour(Tone t) {
    uint8_t s = t.s + 2;
    return Colour::Shade[s < Colour::ShadeCount ? s : Colour::ShadeCount - 1];
  }

  // Joints and the corners between faces: dark on bright walls, light on dim ones.

  inline uint8_t jointColour(Tone t, bool dark) {
    if (dark) return Colour::Shade[t.s >= 3 ? t.s - 3 : 0];
    uint8_t s = t.s + 2;
    return Colour::Shade[s < Colour::ShadeCount ? s : Colour::ShadeCount - 1];
  }


  // Wall brightness 0..16 from projected height (h = wallK / perp, so this
  // needs no extra divide). ~solid within 1.3 cells, fading out by ~8 cells.
  // Y-facing walls are darker so the two orientations read differently.

  inline uint8_t wallLevel(uint16_t h, bool side) {

    int16_t lv = (int16_t)(h / 3) - 3;

    if (lv < 0)   { lv = 0; }
    if (lv > 16)  { lv = 16; }
    if (side)     { lv = lv * 5 / 8; }

    return lv;

  }

  uint8_t noise(uint8_t i) {
    return Constants::RockWall_Noise[i & 15];
  }


  // A wall's face down one column: the dithered fill, then the edges.

  void wallSpan(uint8_t col, int16_t y0, int16_t y1, Tone t) {

    span2(col, y0, y1, toneColour(t, col, 0), toneColour(t, col, 1));
    uint8_t e = edgeColour(t);
    span(col, y0, y0, e);
    span(col, y1, y1, e);

  }


  // Brick: 4 courses (2 when far away) with staggered vertical joints.
  // u is the position across the wall face (0..255 per cell).

  void brickCol(uint8_t col, int16_t y0, int16_t y1, uint16_t h, uint8_t u, uint16_t perp, Tone t, uint8_t joint) {

    wallSpan(col, y0, y1, t);

    if (h < 12) {
      return;
    }

    uint8_t shift = h >= 28 ? 2 : 1;
    uint8_t courses = 1 << shift;
    uint8_t jw = (perp >> 6) + 2;             // about one pixel of texture at this distance
    int16_t prev = y0;

    for (uint8_t k = 0; k < courses; k++) {

      int16_t yb = y0 + (int16_t)((h * (k + 1)) >> shift);

      if (k < courses - 1) {
        span(col, yb, yb, joint);             // bed joint
      }

      uint8_t off = (k & 1) ? 64 : 0;         // stagger

      if (((u + off) & 127) < jw) {
        span(col, prev, yb, joint);           // head joint
      }

      prev = yb;

    }

  }


  // Rock: jagged ceiling/floor edges plus irregular cracks splitting the face
  // into uneven stone blocks. 'hs' seeds the noise so neighbouring cells join up ..

  void rockCol(uint8_t col, int16_t y0, int16_t y1, uint16_t h, uint8_t u, uint16_t perp, Tone t, uint8_t joint, uint8_t hs) {

    uint8_t i = (u >> 5) + hs;
    uint8_t f = u & 31;
    uint8_t top = (noise(i) * (32 - f) + noise(i + 1) * f) >> 5;
    uint8_t bot = (noise(i + 5) * (32 - f) + noise(i + 6) * f) >> 5;
    int16_t tY = y0 + (int16_t)((h * top) >> 6);
    int16_t bY = y1 - (int16_t)((h * bot) >> 6);

    wallSpan(col, tY, bY, t);

    if (h < 12) {
      return;
    }

    uint8_t seg = u >> 6;                                   // 4 blocks across a cell
    int16_t cy = tY + (int16_t)(((bY - tY) * (noise(seg * 3 + hs) + 2)) >> 4);
    span(col, cy, cy, joint);                               // horizontal crack
    uint8_t jw = (perp >> 6) + 2;

    if ((u & 63) < jw) {                                    // vertical crack between blocks

      if (seg & 1) {
        span(col, cy, bY, joint);
      }
      else {
        span(col, tY, cy, joint);
      }

    }

  }


  // The view's background: black above the horizon, and a floor below it,
  // the darkest blues, dithered in from the horizon to the bottom.

  void drawFloor() {

    constexpr uint8_t FloorQ = 6;               // the floor's tone at the bottom, in quarters (toneOf())

    for (int16_t y = 0; y < view.h; y++) {

      uint8_t byte0 = 0, byte1 = 0;             // even and odd framebuffer bytes are the same: two pixels each

      if (y > view.horizon) {

        uint8_t q = (uint16_t)(y - view.horizon) * FloorQ / (view.h - view.horizon);
        Tone t = { (uint8_t)(q >> 2), (uint8_t)(q & 3) };
        byte0 = toneColour(t, 0, y) | (toneColour(t, 1, y) << 4);
        byte1 = byte0;

      }

      uint8_t *row = gfx_fb + y * GFX_FB_STRIDE;
      for (int16_t i = 0; i < view.w / 2; i++) row[i] = (i & 1) ? byte1 : byte0;

    }

  }


  void castWalls() {

    camera.x = icos(game.player.angle);
    camera.y = isin(game.player.angle);

    int16_t plX = (int16_t)((-(int32_t)camera.y * 169) >> 8);
    int16_t plY = (int16_t)(((int32_t)camera.x * 169) >> 8);
    int8_t mx0 = game.player.x >> 8;
    int8_t my0 = game.player.y >> 8;
    uint8_t fx = game.player.x & 255;
    uint8_t fy = game.player.y & 255;

    // ray dir = dir + plane * (2*col - (view.w-1)) / 96, stepped incrementally in Q8.
    // The per-column step is fixed (matches Constants::FocalLength), so a wider view just sees more.

    int32_t stepX = (int32_t)plX * 16 / 3;
    int32_t stepY = (int32_t)plY * 16 / 3;
    int16_t half = (view.w - 1) * 8;
    int32_t accX = ((int32_t)camera.x * 256) - (int32_t)plX * half / 3;
    int32_t accY = ((int32_t)camera.y * 256) - (int32_t)plY * half / 3;

    for (uint8_t col = 0; col < view.w; col++, accX += stepX, accY += stepY) {

      int16_t rX = accX >> 8;
      int16_t rY = accY >> 8;
      uint16_t aX = abs(rX);
      uint16_t aY = abs(rY);
      uint16_t ddX = aX > 255 ? LookupTables::Reciprocal[aX >> 1] >> 1 : LookupTables::Reciprocal[aX];
      uint16_t ddY = aY > 255 ? LookupTables::Reciprocal[aY >> 1] >> 1 : LookupTables::Reciprocal[aY];
      int8_t sX;
      int8_t sY;
      uint16_t sdX;
      uint16_t sdY;

      if (rX < 0) {
        sX = -1;
        sdX = ((uint32_t)fx * ddX) >> 8;
      }
      else {
        sX = 1;
        sdX = ((uint32_t)(256 - fx) * ddX) >> 8;
      }

      if (rY < 0) {
        sY = -1;
        sdY = ((uint32_t)fy * ddY) >> 8;
      }
      else {
        sY = 1;
        sdY = ((uint32_t)(256 - fy) * ddY) >> 8;
      }

      int8_t mx = mx0;
      int8_t my = my0;
      uint8_t side = 0;

      for (uint8_t i = 0; i < 48; i++) {

        if (sdX < sdY) {
          sdX += ddX;
          mx += sX;
          side = 0;
        }
        else {
          sdY += ddY;
          my += sY;
          side = 1;
        }

        if (mx < 0) {
          mx += Constants::MazeWidth;
        }
        else if (mx >= Constants::MazeWidth) {
          mx -= Constants::MazeWidth;
        }

        if (my < 0 || my >= Constants::MazeHeight || (game.maze.cells[my][mx] & Constants::CellWall)) {
          break;
        }

      }

      uint16_t perp = side == 0 ? sdX - ddX : sdY - ddY;
      if (perp < 16) perp = 16;

      zbuf[col] = perp;
      fkey[col] = side ? (0x80 | (sY > 0 ? 0x40 : 0) | my) : ((sX > 0 ? 0x40 : 0) | mx);

      uint16_t h = view.wallK / perp;
      if (h > 240) h = 240;

      int16_t y0 = view.horizon - (int16_t)(h >> 1);
      int16_t y1 = view.horizon + (int16_t)(h >> 1);

      uint8_t lv = wallLevel(h, side);
      Tone t = toneOf(lv);

      if (game.wallStyle == STYLE_SMOOTH) {
        wallSpan(col, y0, y1, t);
      }
      else {

        // where along the wall face the ray hit (0..255 across one cell)

        uint8_t u = side == 0 ? (uint8_t)(game.player.y + (((int32_t)perp * rY) >> 8))
                              : (uint8_t)(game.player.x + (((int32_t)perp * rX) >> 8));
        uint8_t joint = jointColour(t, lv >= 8);

        if (game.wallStyle == STYLE_BRICK) {
          brickCol(col, y0, y1, h, u, perp, t, joint);
        }
        else {
          rockCol(col, y0, y1, h, u, perp, t, joint, side ? mx * 8 + my * 5 : my * 8 + mx * 5);
        }

      }

    }

    // Vertical edges wherever the visible wall face changes ..

    for (uint8_t col = 1; col < view.w; col++) {

      if (fkey[col] != fkey[col - 1]) {

        uint8_t c = zbuf[col] < zbuf[col - 1] ? col : col - 1;
        uint16_t h = view.wallK / zbuf[c];

        if (h > 240) {
          h = 240;
        }

        // dark line on bright walls, light line on dim ones

        uint8_t lv = wallLevel(h, fkey[c] & 0x80);
        int16_t inset = game.wallStyle == STYLE_ROCK ? h / 5 : 0;   // stay inside jagged rock edges
        span(c, view.horizon - (int16_t)(h >> 1) + inset, view.horizon + (int16_t)(h >> 1) - inset, jointColour(toneOf(lv), lv >= 8));

      }

    }

  }


  // Project a world point into the view. Returns false if behind / too far ..

  bool project(Point world, int16_t &sx, uint16_t &depth, int16_t &size) {

    int16_t dx = Maze::wrapDX(world.x - game.player.x);
    int16_t dy = world.y - game.player.y;
    int32_t d = ((int32_t)dx * camera.x + (int32_t)dy * camera.y) >> 8;

    if (d < 40 || d > 9 * 256) return false;

    int16_t lat = ((int32_t)dy * camera.x - (int32_t)dx * camera.y) >> 8;

    // Off-screen if well outside the field of view (with margin for sprite width) ..

    if (abs(lat) * 3 > (int16_t)d * 3 + 128) return false;

    uint16_t q = ((uint16_t)(abs(lat) >> 2) * Constants::FocalLength) / ((uint16_t)d >> 2);   // fits in 16 bits
    int16_t mid = view.w / 2;

    sx = lat < 0 ? mid - (int16_t)q : mid + (int16_t)q;
    depth = d;
    size = view.wallK / (uint16_t)d;

    return true;

  }


  void drawGhostsBeyond(uint16_t depth);

  // The pellets, gold, and the power pills: gold, with a pulsing violet glow
  // round them and a white glint.

  void drawPellets() {

    // walk cells far-to-near so nearer pellets overlap farther ones

    int8_t pcx = game.player.x >> 8;
    int8_t pcy = game.player.y >> 8;
    int8_t stepX = camera.x > 0 ? -1 : 1;
    int8_t stepY = camera.y > 0 ? -1 : 1;
    bool pulse = platform.frameCount() & 8;

    for (int8_t j = -5; j <= 5; j++) {

      int8_t y = pcy - 5 * stepY + (j + 5) * stepY;

      if (y < 0 || y >= Constants::MazeHeight) {
        continue;
      }

      for (int8_t i = -5; i <= 5; i++) {

        int8_t x = pcx - 5 * stepX + (i + 5) * stepX;   // may run past the edge: wraps
        uint8_t c = game.maze.at(x, y);

        if (!(c & (Constants::CellPellet | Constants::CellPower))) {
          continue;
        }

        int16_t sx;
        int16_t size;
        uint16_t depth;

        if (!project(Point(x * 256 + 128, y * 256 + 128), sx, depth, size)) { continue; }
        if (sx < -12 || sx >= view.w + 12)                                    { continue; }

        drawGhostsBeyond(depth);

        int16_t sy = view.horizon + size / 5;

        if (c & Constants::CellPower) {

          int16_t f = size / 9 - 1 + (pulse ? 1 : 0);        // the original's frames: diameter 2 .. 16, step 2
          if (f < 0) f = 0;
          if (f > Constants::PowerMax / 2 - 1) f = Constants::PowerMax / 2 - 1;
          uint8_t d = (f + 1) * 2;

          disc(sx, sy, d + (pulse && d >= 6 ? 4 : 2), Colour::Violet, depth);
          disc(sx, sy, d, Colour::Gold, depth);

          if (d >= 6) {
            int16_t gx = sx - d / 4 - 1, gy = sy - d / 4 - 1;   // the glint, up and left
            if (gx >= 0 && gx < view.w && zbuf[gx] > depth) {
              viewPixel(gx, gy, Colour::White);
              if (d >= 12) { viewPixel(gx + 1, gy, Colour::White); viewPixel(gx, gy + 1, Colour::White); }
            }
          }

        }
        else {

          int16_t d = size / 11;                            // diameter ~ size/11
          if (d < 1) d = 1;
          if (d > Constants::PelletMax) d = Constants::PelletMax;

          disc(sx, sy, d + 2, Colour::Black, depth);        // a black edge, so they show against the walls
          disc(sx, sy, d, Colour::Gold, depth);

          if (d >= 5) {
            int16_t gx = sx - d / 4;
            if (gx >= 0 && gx < view.w && zbuf[gx] > depth) viewPixel(gx, sy - d / 4, Colour::White);
          }

        }

      }

    }

  }


  // Half-height of a circle of radius r at horizontal offset a, updated
  // incrementally from the previous value h (columns are walked in order, so
  // this is amortised O(1) per column instead of O(r)). -1 = outside.

  int16_t halfH(int16_t r2, int16_t a, int16_t h) {

    int16_t rr = r2 - a * a;   // r2 = r*r + r: the +r rounds off the 1px tip

    if (rr < 0)   { return -1; }
    if (h < 0)    { h = 0; }

    while ((h + 1) * (h + 1) <= rr) {
      h++;
    }

    while (h * h > rr) {
      h--;
    }

    return h;

  }

  void drawVisiblePixel(int16_t x, int16_t y, uint16_t depth, uint8_t colour) {

    if (x < 0 || x >= view.w || zbuf[x] <= depth) {
      return;
    }

    viewPixel(x, y, colour);

  }


  // The ghosts in view, sorted far to near. They are drawn in with the
  // pellets (drawGhostsBeyond()), so a pellet nearer than a ghost is in
  // front of it and one further off behind it.

  struct Sprite { int16_t sx, size; uint16_t depth; bool away; };
  Sprite ghostSprites[Constants::NumberGhosts];
  uint8_t ghostOrder[Constants::NumberGhosts];
  uint8_t ghostCount, ghostNext;

  void prepareGhosts() {

    ghostCount = ghostNext = 0;

    // Build an array of ghosts that need to be rendered ..

    for (uint8_t i = 0; i < Constants::NumberGhosts; i++) {

      Sprite &s = ghostSprites[i];

      if (project(game.ghosts[i].position(), s.sx, s.depth, s.size)) {

        // moving away from the player (its heading points along the line of sight)

        Ghost &g = game.ghosts[i];
        Point pos = g.position();
        int16_t dx = Maze::wrapDX(pos.x - game.player.x);
        int16_t dy = pos.y - game.player.y;
        s.away = DX[g.dir] * dx + DY[g.dir] * dy > 0;

        if (game.gameState == GameState::Dying && i == caughtBy) {
          s.away = false;   // the ghost that caught you turns to look at you
        }

        ghostOrder[ghostCount++] = i;

      }

    }

    // Sort the array from furthest to closest ..

    for (uint8_t a = 0; a < ghostCount; a++) {
      for (uint8_t b = a + 1; b < ghostCount; b++) {
        if (ghostSprites[ghostOrder[b]].depth > ghostSprites[ghostOrder[a]].depth) {
          uint8_t t = ghostOrder[a];
          ghostOrder[a] = ghostOrder[b];
          ghostOrder[b] = t;
        }
      }
    }

  }

  // Draw the ghosts not yet drawn that are further off than depth: far to
  // near, so forward ones overlap background ones ..

  void drawGhostsBeyond(uint16_t depth) {

    while (ghostNext < ghostCount && ghostSprites[ghostOrder[ghostNext]].depth > depth) {
      uint8_t i = ghostOrder[ghostNext++];
      const Sprite &s = ghostSprites[i];
      drawGhost(i, s.sx, s.depth, s.size, s.away);
    }

  }

}


// ----------------------------------------------------------------------------
//  A ghost: its body in its own colour (Colour::Ghost: Blinky red, Pinky
//  pink, Inky cyan and Clyde orange) with a black rim, white eyes and black
//  pupils looking the way it is going. Frightened, it is blue, with small
//  eyes and a wobbly mouth, flashing white as the fright wears off.
//
void drawGhost(uint8_t i, int16_t renderXPos, uint16_t depth, int16_t size, bool away, int8_t yOff) {

  Ghost &g = game.ghosts[i];
  int16_t r = size * 3 / 10;

  if (r < 1)    { r = 1; }
  if (r > 150)  { r = 150; }

  uint8_t frame = platform.frameCount();
  int16_t cy = view.horizon + yOff - r / 3 + ((isin(frame * 8 + i * 64) * (size >> 3)) >> 8);
  bool fright = g.fright;
  bool flash = fright && game.powerTimer < 60 && (frame & 4);
  uint8_t body = fright ? (flash ? Colour::White : Colour::Frightened) : Colour::Ghost[i];
  uint8_t features = flash ? Colour::Red : Colour::White;      // a frightened ghost's eyes and mouth
  int16_t amp = r / 5 + 1;
  int16_t hemBase = cy + r;
  int16_t prevBot = -1;
  int16_t r2 = r * r + r;
  int16_t h = 0;
  int16_t hn = 0;
  int16_t c0 = -r;

  if (renderXPos + c0 < 0)  { c0 = -renderXPos; }   // skip columns left of the screen
  if (c0 > r)               { return; }


  // Rippling hem: three scallops across the width, drifting over time ..

  int32_t angStep = 98304L / r;       // (384 / r) in Q8
  int32_t angAcc = c0 * angStep + ((int32_t)((frame << 3) + i * 40) << 8);

  for (int16_t c = c0; c <= r; c++, angAcc += angStep) {

    int16_t x = renderXPos + c;

    if (x >= view.w) {
      break;
    }

    int16_t a = abs(c);
    h = halfH(r2, a, h);
    hn = halfH(r2, a + 1, hn);
    int16_t top = cy - h;
    int16_t bot = hemBase + ((isin((uint8_t)(angAcc >> 8)) * amp) >> 8);

    if (zbuf[x] <= depth) {
      prevBot = bot;
      continue;
    }

    span(x, top, bot, body);

    // a black rim, so it stands out against the walls

    if (hn < 0)   { span(x, top, bot, Colour::Black); }                // side edge
    else          { span(x, top, cy - hn, Colour::Black); }            // dome rim

    int16_t pb = prevBot < 0 ? bot : prevBot;

    if (pb > bot) {
      pb = bot;   // keep the hem rim inside the sheet
    }

    span(x, pb, bot, Colour::Black);   // hem rim
    prevBot = bot;

  }

  if (r < 3 || away) {
    return;
  }


  // The eyes. They look the way the ghost is going, across the view: its
  // heading's sideways part (the original's project(), on a direction).

  int16_t lat = DY[g.dir] * camera.x - DX[g.dir] * camera.y;
  int8_t look = lat > 128 ? 1 : lat < -128 ? -1 : 0;

  if (game.gameState != GameState::Play) {
    look = 0;   // the high scores' ghost, and the one that caught you: looking at you
  }

  int16_t er = r / 6;

  if (er < 1) {
    er = 1;
  }

  for (int8_t s = -1; s <= 1; s += 2) {

    int16_t ex = renderXPos + s * (r * 2 / 5);
    int16_t ey = cy - r / 5;

    if (ex < 0 || ex >= view.w || zbuf[ex] <= depth) {
      continue;
    }

    if (fright) {

      fillCircle(ex, ey, er / 2, features);

    }
    else if (er < 2) {

      // Small/distant ghosts: scale the eyes down in steps so they don't swamp the face ..

      if (r < 6) {
        viewPixel(ex, ey, Colour::White);                                   // 1x1
      }
      else if (r < 9) {
        viewPixel(ex, ey, Colour::White);                                   // 1x2: the pupil below
        viewPixel(ex, ey + 1, Colour::Black);
      }
      else {
        int16_t bx = ex - (s < 0 ? 1 : 0);                                  // 2x3, a 1x2 pupil in it
        fillRect(bx, ey - 1, 2, 3, Colour::White);
        int16_t px = look > 0 ? bx + 1 : look < 0 ? bx : (s < 0 ? bx + 1 : bx);
        span(px, ey, ey + 1, Colour::Black);
      }

    }
    else {

      // Tall eyes: two discs, one over the other, the pupil in the lower ..

      int16_t ey2 = ey + er / 2 + 1;
      int16_t pr = er / 2;

      fillCircle(ex, ey, er, Colour::White);
      fillCircle(ex, ey2, er, Colour::White);
      fillCircle(ex + look * (er - pr), ey2 + (look ? 0 : er - pr), pr, Colour::Black);

    }

  }

  if (r >= 7) {

    int16_t my = cy + r / 3;

    if (fright) {

      int16_t step = r / 8;

      if (step < 1) {
        step = 1;
      }

      for (int16_t x = renderXPos - r / 2; x <= renderXPos + r / 2; x++) {
        drawVisiblePixel(x, my + (((x - renderXPos + r) / step) & 1), depth, features);   // wobbly mouth
      }

    }
    else if (renderXPos >= 0 && renderXPos < view.w && zbuf[renderXPos] > depth) {

      int16_t mr = r / 8;
      fillCircle(renderXPos, my, mr, Colour::Black);
      fillCircle(renderXPos, my + mr / 2, mr, Colour::Black);

    }

  }

}


void renderView() {

  drawFloor();
  castWalls();
  prepareGhosts();
  drawPellets();
  drawGhostsBeyond(0);      // the rest


}


// Eating a power pill: the 3D view flashes white for 2 frames, then 16 sparks,
// gold and violet, fly out from the middle, each a 2x2 dot with a black edge
// so it shows against the walls ..

void drawPowerBurst() {

  if (game.powerBurst > Constants::PowerBurstFrames - 2) {
    fillRect(0, 0, view.w, view.h, Colour::White);
    return;
  }

  uint8_t r = (Constants::PowerBurstFrames - 1 - game.powerBurst) * 7;   // 7 .. 70, past the view's corners

  for (uint8_t a = 0; a < 16; a++) {
    int16_t x = view.w / 2 + ((icos(a * 16) * r) >> 8);
    int16_t y = view.horizon + ((isin(a * 16) * r) >> 8);
    fillRect(x - 2, y - 2, 4, 4, Colour::Black);
    fillRect(x - 1, y - 1, 2, 2, (a & 1) ? Colour::Violet : Colour::Gold);
  }

}


// Warning arrows for ghosts close by but out of sight: on the left or right edge
// of the view, or at the bottom for one behind you, each in the colour of the
// ghost it warns of. They blink while the ghost is a few cells off, and stay lit
// once it's close. Frightened ghosts don't count ..

void drawGhostWarnings() {

  uint8_t sides = 0;          // bit 0 left, bit 1 right, bit 2 behind
  uint8_t colours[3];

  for (uint8_t i = 0; i < Constants::NumberGhosts; i++) {

    Ghost &g = game.ghosts[i];

    if (g.fright || g.state == GhostStates::Wait) {
      continue;
    }

    Point pos = g.position();
    int16_t dx = Maze::wrapDX(pos.x - game.player.x);
    int16_t dy = pos.y - game.player.y;
    uint16_t far = abs(dx) + abs(dy);   // cells across plus cells down

    if (far >= Constants::GhostWarning_Range * 256) {
      continue;
    }

    if (far >= Constants::GhostWarning_Solid * 256 && (platform.frameCount() & 8)) {
      continue;   // blinking off
    }

    int8_t rel = angleTo(dx >> 3, dy >> 3) - game.player.angle;   // + is to the right
    uint8_t side = 255;

    if (rel > 96 || rel < -96) {
      side = 2;   // within 45 degrees of straight behind
    }
    else if (rel < -24) {
      side = 0;   // outside the view (it's about 34 degrees either side)
    }
    else if (rel > 24) {
      side = 1;
    }

    if (side != 255 && !(sides & (1 << side))) {
      sides |= 1 << side;
      colours[side] = Colour::Ghost[i];
    }

  }

  // Each arrow sits one pixel in from the edge of the view ..

  if (sides & 1) {
    Images::drawRecoloured(Images::WarningSide[0], 1, view.horizon - 8, Colour::White, colours[0]);
  }

  if (sides & 2) {
    Images::drawRecoloured(Images::WarningSide[1], view.w - 8, view.horizon - 8, Colour::White, colours[1]);
  }

  if (sides & 4) {
    Images::drawRecoloured(Images::WarningBehind, (view.w - 15) / 2, view.h - 8, Colour::White, colours[2]);
  }

}
