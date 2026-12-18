#pragma once

#include <CHGame.h>

// ----------------------------------------------------------------------------
//  What the original asked of the Arduboy (its Arduboy2Ext), on CHGame: the
//  buttons, the frame count and random numbers.
//
class Platform {

  public:

    uint8_t justPressedButtons() const          { return chgame.justPressedMask(); }
    uint8_t pressedButtons() const              { return chgame.buttons(); }
    bool pressed(uint8_t b) const               { return chgame.pressed(b); }
    bool justPressed(uint8_t b) const           { return (chgame.justPressedMask() & b) != 0; }

    uint32_t frameCount() const                 { return chgame.frameCount; }
    uint8_t getFrameCount(uint8_t mod) const    { return chgame.frameCount % mod; }

    // 0 .. n - 1 (the original's random(n)).
    uint16_t random(uint16_t n);

    // Stirs in some timing, as the original's initRandomSeed() did.
    void seed(uint32_t s);

  private:

    uint32_t rnd = 0x2545F491;

};

extern Platform platform;
