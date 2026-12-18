#include "Font4x6.h"

#include <CHGame.h>
#include "../images/Images.h"

Font4x6 font4x6;

namespace {

    constexpr uint8_t Width = 4;
    constexpr uint8_t LineHeight = 8;

    // The glyphs' order in art/Font4x6.png.
    constexpr int8_t LowerCase = 26;
    constexpr int8_t Numbers = 52;
    constexpr int8_t Exclamation = 62;
    constexpr int8_t Period = 63;
    constexpr int8_t Colon = 64;          // a column wide: it advances 2 pixels

}

void Font4x6::print(char c) {

  if (c == '\n') {
    cursorX = baseX;
    cursorY += LineHeight;
  }
  else if (c == ' ') {
    cursorX += 3;
  }
  else if (c == ':') {
    printChar(c, cursorX, cursorY);
    cursorX += 2;
  }
  else {
    printChar(c, cursorX, cursorY);
    cursorX += Width + 1;
  }

}

void Font4x6::print(const char *str) {

  while (*str) print(*str++);

}

void Font4x6::print(uint16_t n) {

  char buf[6];
  char *str = &buf[sizeof(buf) - 1];
  *str = '\0';

  do {
    *--str = '0' + n % 10;
    n /= 10;
  } while (n);

  print(str);

}

void Font4x6::printNumber(uint16_t n, uint8_t digits) {

  char buf[6];
  if (digits > 5) digits = 5;

  for (int8_t i = digits - 1; i >= 0; i--) {
    buf[i] = '0' + n % 10;
    n /= 10;
  }

  buf[digits] = 0;
  print(buf);

}

void Font4x6::printChar(char c, int16_t x, int16_t y) {

  int8_t idx = -1;

  if (c >= 'A' && c <= 'Z')         idx = c - 'A';
  else if (c >= 'a' && c <= 'z')    idx = c - 'a' + LowerCase;
  else if (c >= '0' && c <= '9')    idx = c - '0' + Numbers;
  else if (c == '!')                idx = Exclamation;
  else if (c == '.')                idx = Period;
  else if (c == ':')                idx = Colon;

  if (idx < 0 || idx >= Images::FontGlyphs) return;

  ++y;      // as the original: its glyphs sit a row down

  const uint8_t *cols = &Images::Font4x6[idx * Width];

  for (uint8_t i = 0; i < Width; i++) {

    uint8_t col = cols[i];

    for (uint8_t r = 0; col; r++, col >>= 1) {
      if (col & 1) gfx_pixel(x + i, y + r, textColour);
    }

  }

}

uint8_t Font4x6::textWidth(const char *str) {

  uint8_t w = 0;

  for (; *str && *str != '\n'; str++) {
    w += *str == ' ' ? 3 : *str == ':' ? 2 : Width + 1;
  }

  return w ? w - 1 : 0;

}
