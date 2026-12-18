#include "GameSave.h"

#include <string.h>

GameSave gameSave;

void GameSave::load() {

  if (!save::load(Magic, Version, record)) {

    for (uint8_t i = 0; i < Constants::NumberHighScores; i++) {
      memset(record.highScores[i].initials, '.', 3);      // Font4x6 has no '-'
      record.highScores[i].score = 0;
    }

    record.showArrows = true;
    record.soundOn = true;

  }

  dirty = false;

}

void GameSave::flush() {

  if (dirty) {
    save::store(Magic, Version, record);
    dirty = false;
  }

}
