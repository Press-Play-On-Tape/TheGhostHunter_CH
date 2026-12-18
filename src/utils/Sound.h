#pragma once

#include <stdint.h>

// ----------------------------------------------------------------------------
//  The original's beeps (BeepPin1: a pitch for some frames) on CHGame's
//  buzzer, and its sound setting.
//
namespace Sound {

    void begin(bool on);
    void setOn(bool on);
    bool isOn();

    // A note of hz for this many frames (the original's sfx()).
    void tone(uint16_t hz, uint8_t frames);

}
