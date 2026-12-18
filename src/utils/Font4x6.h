#pragma once

#include <stdint.h>

// ----------------------------------------------------------------------------
//  The original's 4x6 font, with its cursor, in any colour. The glyphs are
//  art/Font4x6.png (Images::Font4x6): A-Z a-z 0-9 ! . (anything else prints
//  as a gap). Letters step 5 pixels, spaces 3.
//
class Font4x6 {

  public:

    void print(char c);
    void print(const char *str);
    void print(uint16_t n);

    // n with exactly this many digits, zero padded.
    void printNumber(uint16_t n, uint8_t digits);

    void setCursor(int16_t x, int16_t y)        { cursorX = baseX = x; cursorY = y; }
    void setTextColor(uint8_t colour)           { textColour = colour; }

    // The width in pixels of a line of text.
    static uint8_t textWidth(const char *str);

  private:

    void printChar(char c, int16_t x, int16_t y);

    int16_t cursorX = 0;
    int16_t baseX = 0;
    int16_t cursorY = 0;
    uint8_t textColour = 1;

};

extern Font4x6 font4x6;
