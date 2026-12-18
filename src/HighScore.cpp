#include "Game.h"

// ----------------------------------------------------------------------------
//  High score screen (the original's HighScore.ino): the
//  banner along the top, a big floating Blinky on the left, the top 3 on
//  the right. After a qualifying game the new row is edited in place:
//
//    UP / DOWN       change the letter
//    RIGHT / A       next letter (A on the last letter saves)
//    LEFT / B        previous letter
//
//  Once saved (or with nothing to enter) A returns to the title.
//

namespace {

  uint8_t editSlot = 255;     // row being edited, 255 = none
  uint8_t editPos;            // letter being edited, 0..2

  void editInitials() {

    char &c = gameSave.record.highScores[editSlot].initials[editPos];

    if (platform.justPressed(UP_BUTTON)) {
      c = c >= 'Z' || c < 'A' ? 'A' : c + 1;
      sfx(880, 1);
    }

    if (platform.justPressed(DOWN_BUTTON)) {
      c = c <= 'A' || c > 'Z' ? 'Z' : c - 1;
      sfx(880, 1);
    }

    if (platform.justPressed(LEFT_BUTTON) || platform.justPressed(B_BUTTON)) {
      if (editPos > 0) {
        editPos--;
      }
    }

    if (platform.justPressed(RIGHT_BUTTON) || platform.justPressed(A_BUTTON)) {

      if (editPos < 2) {
        editPos++;
      }
      else if (platform.justPressed(A_BUTTON)) {
        gameSave.changed();
        editSlot = 255;
        sfx(1400, 5);
      }

    }

  }

}


// ----------------------------------------------------------------------------
//  Called on leaving Game Over: slot the score into the table if it qualifies.
//
void enterHighScores() {

  HighScore *table = gameSave.record.highScores;

  game.gameState = GameState::HighScore;
  game.ghosts[0].fright = 0;   // the screen's ghost is drawn as ghost 0: show it unfrightened
  editSlot = 255;

  for (uint8_t i = 0; i < Constants::NumberHighScores; i++) {

    if (game.score > table[i].score) {

      for (uint8_t j = Constants::NumberHighScores - 1; j > i; j--) {
        table[j] = table[j - 1];
      }

      memset(table[i].initials, 'A', 3);   // fresh entry: start from AAA
      table[i].score = game.score;
      editSlot = i;
      editPos = 0;
      break;

    }

  }

}


void highScore() {

  gfx_clear(Colour::Black);
  drawRibbon(Images::Banner, 0, 4);

  if (editSlot != 255) {
    editInitials();
  }
  else if (platform.justPressed(A_BUTTON)) {
    game.level = 1;
    game.loadLevel();
    game.resetPositions();
    game.gameState = GameState::Title;
    return;
  }


  // A ghost with nothing in front of it, swaying gently as it floats ..

  for (uint8_t x = 0; x < Screen::Width; x++) {
    zbuf[x] = 0xFFFF;
  }

  int16_t sx = Constants::HighScore_GhostX + ((isin(platform.frameCount() * 2) * Constants::HighScore_GhostSway) >> 8);
  drawGhost(0, sx, 0, Constants::HighScore_GhostSize, false, Constants::HighScore_GhostY);


  // The table ..

  const char *title = "HIGH SCORES";
  constexpr int16_t tableW = 3 * 5 + 3 + 5 * 5 - 1;          // AAA 12345

  font4x6.setTextColor(Colour::Gold);
  font4x6.setCursor(Constants::HighScore_TableX + (tableW - Font4x6::textWidth(title)) / 2, Constants::HighScore_TitleY);
  font4x6.print(title);

  for (uint8_t i = 0; i < Constants::NumberHighScores; i++) {

    const HighScore &row = gameSave.record.highScores[i];
    int16_t y = Constants::HighScore_TableY + i * Constants::HighScore_RowHeight;

    font4x6.setTextColor(i == editSlot ? Colour::Gold : Colour::White);
    font4x6.setCursor(Constants::HighScore_TableX, y);

    for (uint8_t k = 0; k < 3; k++) {
      font4x6.print(row.initials[k]);
    }

    font4x6.print(' ');
    font4x6.printNumber(row.score, 5);


    // Blinking underline under the letter being edited ..

    if (i == editSlot && (platform.frameCount() & 8)) {
      gfx_hline(Constants::HighScore_TableX + editPos * 5, y + 8, 4, Colour::Gold);
    }

  }

}
