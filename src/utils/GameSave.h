#pragma once

#include <CHGame.h>
#include "Constants.h"
#include "../entities/HighScore.h"

// ----------------------------------------------------------------------------
//  The original kept its high scores and the warning arrows' setting in the
//  Arduboy's EEPROM, and the sound setting in the Arduboy's own. On CHGame
//  all three are one save:: record in flash.
//
//  The game changes the copy in RAM; flush() writes it, between gfx_wait()
//  and the next flush (TheGhostHunter_CH.ino).
//
class GameSave {

  public:

    static constexpr uint32_t Magic = save::magic("TGHv");
    static constexpr uint8_t Version = 1;

    struct Record {
      HighScore highScores[Constants::NumberHighScores];    // best first
      uint8_t showArrows;                                   // warning arrows for ghosts out of sight
      uint8_t soundOn;
    };

    static_assert(sizeof(Record) <= save::MAX_DATA, "the save must fit one flash page");

    Record record;

    void load();
    void flush();

    // Call after changing the record.
    void changed()                              { dirty = true; }

  private:

    bool dirty = false;

};

extern GameSave gameSave;
