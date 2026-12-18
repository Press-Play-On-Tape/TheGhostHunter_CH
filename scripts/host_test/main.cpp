// Plays The Ghost Hunter on this computer (not the board), saving frames
// to shots/*.ppm (run.sh). First a script walks through what is to be seen:
// the splash, the title, a power pill eaten, a ghost eaten, the B map, the
// brick and rock levels, being caught, the game over and the high scores.
// Then random play, for UBSan to watch.
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "CHGame.h"
#include "src/Game.h"

HostChGame chgame;
uint8_t gfx_fb[GFX_FB_STRIDE * GFX_H];
int audio::blips = 0; bool audio::soundOn = false; const audio::Effect *audio::table = nullptr;
int save::stores = 0; uint8_t save::data[save::MAX_DATA]; bool save::have = false;
const uint16_t *pal::current = nullptr;

static long long offscreen = 0;
void gfx_pixel(int x, int y, uint8_t c) {
    if (c > 15) { fprintf(stderr, "bad colour %d\n", c); abort(); }
    if (x < 0 || y < 0 || x >= GFX_W || y >= GFX_H) { offscreen++; return; }
    uint8_t &b = gfx_fb[y * GFX_FB_STRIDE + x / 2];
    b = (x & 1) ? (b & 0x0F) | (c << 4) : (b & 0xF0) | c;
}
static uint8_t px(int x, int y) { uint8_t b = gfx_fb[y * GFX_FB_STRIDE + x / 2]; return (x & 1) ? b >> 4 : b & 15; }
void gfx_clear(uint8_t c) { memset(gfx_fb, c | (c << 4), sizeof gfx_fb); }
void gfx_hline(int x, int y, int w, uint8_t c) { for (int i = 0; i < w; i++) gfx_pixel(x + i, y, c); }
void gfx_vline(int x, int y, int h, uint8_t c) { for (int i = 0; i < h; i++) gfx_pixel(x, y + i, c); }
void gfx_fillRect(int x, int y, int w, int h, uint8_t c) { for (int j = 0; j < h; j++) gfx_hline(x, y + j, w, c); }
void gfx_rect(int x, int y, int w, int h, uint8_t c) { gfx_hline(x, y, w, c); gfx_hline(x, y + h - 1, w, c); gfx_vline(x, y, h, c); gfx_vline(x + w - 1, y, h, c); }
void sprite4(const uint8_t *spr, int x, int y, const uint8_t *remap, int, uint8_t flags) {
    int w = spr[0], h = spr[1]; const uint8_t *p = spr + 2;
    for (int r = 0; r < h; r++) {
        int runs = *p++, col = 0;
        for (int k = 0; k < runs; k++) {
            uint8_t b = *p++; int len = (b >> 4) + 1, c = b & 15;
            if (c != 15) for (int i = 0; i < len; i++) {
                int cx = col + i; if (flags & SPR_FLIP_H) cx = w - 1 - cx;
                gfx_pixel(x + cx, y + r, remap ? remap[c] : c);
            }
            col += len;
        }
        if (col > w) { fprintf(stderr, "sprite row %d is %d wide, not %d\n", r, col, w); abort(); }
    }
}

static void shot(const std::string &name) {
    std::string path = "shots/" + name + ".ppm";
    FILE *f = fopen(path.c_str(), "wb"); fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        uint16_t c = pal::current[px(x, y)];
        uint8_t rgb[3] = { (uint8_t)((c >> 8 & 15) * 17), (uint8_t)((c >> 4 & 15) * 17), (uint8_t)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("  shot %s\n", name.c_str());
}

// n frames with these buttons held (a press is a new button in the first).
static void step(uint8_t buttons, int n = 1) {
    for (int i = 0; i < n; i++) {
        chgame.before = chgame.now;
        chgame.now = buttons;
        game_Loop();
        gameSave.flush();
        chgame.frameCount++;
    }
}
static void press(uint8_t b) { step(b); step(0); }

static void place(int cx, int cy, uint8_t angle) {
    game.player.x = cx * 256 + 128; game.player.y = cy * 256 + 128;
    game.player.angle = game.player.targetAngle = angle; game.player.waitingTurn = 0;
}
static void putGhost(int i, int cx, int cy, uint8_t dir) {
    Ghost &g = game.ghosts[i];
    g.cx = cx; g.cy = cy; g.dir = dir; g.prog = 0; g.state = GhostStates::Active; g.timer = 0;
}
// Keeps the ghosts where they are: they are moved back each frame.
static void hold(int frames, uint8_t buttons = 0) {
    Ghost saved[4]; memcpy(saved, game.ghosts, sizeof saved);
    for (int i = 0; i < frames; i++) {
        step(buttons);
        for (int k = 0; k < 4; k++) {
            bool eaten = game.ghosts[k].eaten, fright = game.ghosts[k].fright; GhostStates st = game.ghosts[k].state;
            game.ghosts[k] = saved[k];
            game.ghosts[k].eaten = eaten; game.ghosts[k].fright = fright;
            if (st == GhostStates::Wait) { game.ghosts[k].state = st; game.ghosts[k].cx = 9; game.ghosts[k].cy = 9; }
        }
    }
}


// ---------------------------------------------------------------- the HUD's ghosts
//
// What the HUD shows for ghost i, read back off the screen: two pixels of
// its icon, the outline (column 0) and the inside (column 4), on row 6.
//   hunting       both the ghost's own colour
//   running away  both white
//   eaten         the outline its colour, the inside black (hollow)
enum Shown { HUNTING, RUNNING, EATEN, UNKNOWN };
static const char *SHOWN[] = { "hunting", "running away", "eaten", "unreadable" };

static Shown hudShows(int i) {
    int x = Screen::HudGhostX + i * Screen::HudGhostStep, y = Screen::HudIconY + 6;
    uint8_t out = px(x, y), in = px(x + 4, y), own = Colour::Ghost[i];
    if (out == own && in == own) return HUNTING;
    if (out == own && in == Colour::White) return RUNNING;     // white, outlined in its colour
    if (out == own && in == Colour::Black) return EATEN;
    return UNKNOWN;
}

// What it should show, from the game's state (the frame just drawn).
static Shown hudShould(int i) {
    const Ghost &g = game.ghosts[i];
    bool ending = game.powerTimer < 60 && ((chgame.frameCount - 1) & 4);
    if (g.eaten) return EATEN;
    if (g.fright && !ending) return RUNNING;
    return HUNTING;
}

static long hudChecks = 0, hudWrong = 0, eats = 0, eatsWrong = 0, multiEats = 0;

static bool hudDrawn() {
    GameState s = game.gameState;
    return s == GameState::Ready || s == GameState::Play || s == GameState::Dying || s == GameState::Clear || s == GameState::Over;
}

static void checkHud(const char *where, GameState before) {
    // Only frames that were Play from start to finish: in the others the state
    // can change after the HUD is drawn (Dying ending resets the ghosts).
    if (!hudDrawn() || before != GameState::Play || game.gameState != GameState::Play) return;
    for (int i = 0; i < 4; i++) {
        hudChecks++;
        Shown is = hudShows(i), should = hudShould(i);
        if (is != should && hudWrong++ < 10)
            printf("  HUD WRONG (%s, frame %u): ghost %d shows %s, should be %s\n", where, chgame.frameCount, i, SHOWN[is], SHOWN[should]);
    }
}

// One frame, checking that any ghost eaten in it was one touching the player
// (within the game's 150 of it, give or take a frame's movement) and that
// the HUD then shows the right ones.
static void stepChecked(uint8_t buttons, const char *where) {
    Point before[4]; bool wasEaten[4]; int16_t px0 = game.player.x, py0 = game.player.y;
    for (int i = 0; i < 4; i++) { before[i] = game.ghosts[i].position(); wasEaten[i] = game.ghosts[i].eaten; }
    GameState state0 = game.gameState;
    step(buttons);
    int n = 0;
    for (int i = 0; i < 4; i++) {
        if (game.ghosts[i].eaten && !wasEaten[i]) {
            n++; eats++;
            int dx = abs(Maze::wrapDX(before[i].x - px0)), dy = abs(before[i].y - py0);
            if ((dx >= 150 + 48 || dy >= 150 + 48) && eatsWrong++ < 10)
                printf("  EATEN WRONG (%s): ghost %d was %d, %d from the player\n", where, i, dx, dy);
        }
    }
    if (n > 1) multiEats++;
    checkHud(where, state0);
}

int main(int argc, char **argv) {
    long frames = argc > 1 ? atol(argv[1]) : 60000;
    srand(argc > 2 ? atoi(argv[2]) : 1);
    pal::init(Palettes::Splash);
    gameSave.load();
    Sound::begin(gameSave.record.soundOn);
    game.loadLevel();
    game.resetPositions();

    // The splash and the title ..
    step(0, 20); shot("01_Splash");
    press(A_BUTTON); step(0, 40); shot("02_Title");

    // B on the title: sound + arrows, arrows, sound, neither, and round again.
    {
        static const bool want[5][2] = { { true, true }, { false, true }, { true, false }, { false, false }, { true, true } };
        int bad = 0;
        for (int k = 0; k < 5; k++) {
            bool sound = Sound::isOn(), arrows = gameSave.record.showArrows;
            if (sound != want[k][0] || arrows != want[k][1] || gameSave.record.soundOn != sound) {
                bad++;
                printf("  TITLE B WRONG: after %d presses sound %d arrows %d, should be %d %d\n", k, sound, arrows, want[k][0], want[k][1]);
            }
            if (k == 1) shot("02b_TitleSoundOff");
            if (k < 4) { press(B_BUTTON); step(0, 2); }
        }
        printf("title B: 4 presses, %s\n", bad ? "WRONG" : "the right order");
    }

    // The banner's wave of colour, part way through.
    while (chgame.frameCount * 3 % 270 != 96) step(0);
    shot("02c_TitleWave");

    // .. a game: ready, then running up the first corridor.
    press(A_BUTTON); step(0, 20); shot("03_Ready");
    step(0, 45); step(UP_BUTTON, 8); shot("04_Play");

    // A long corridor: the walls fading away, pellets along the floor. The
    // ghosts are out of the den and a long way off.
    for (int k = 0; k < 4; k++) putGhost(k, 17 - k, 19, 2);
    place(1, 19, 0); hold(1); shot("05_Corridor");

    // Ghosts coming down a corridor at you: Blinky near, the others further off.
    putGhost(0, 4, 19, 2); putGhost(1, 6, 19, 2); putGhost(2, 9, 19, 2); putGhost(3, 12, 19, 2);
    place(1, 19, 0); hold(1); shot("06_Ghosts");

    // The menu picture (scripts/make_cart.py puts the title over it): the
    // 3D view across the whole screen, no map or HUD, its horizon low so
    // the ghosts are clear of the title.
    {
        putGhost(0, 2, 19, 2); putGhost(1, 5, 19, 2); putGhost(2, 7, 19, 2); putGhost(3, 9, 19, 2);
        place(1, 19, 0); hold(1);
        View saved = view;
        view = View{ Screen::Width, Screen::Height, 84, Constants::WallProjectionScale };
        gfx_clear(Colour::Black);
        renderView();
        shot("22_Cart");
        view = saved;
    }
    putGhost(0, 3, 19, 0); putGhost(1, 5, 19, 2); putGhost(2, 7, 19, 1); putGhost(3, 8, 19, 3);
    hold(1); shot("07_GhostsLooking");

    // A power pill: at (1,15), from the corridor above it, facing south.
    for (int k = 0; k < 4; k++) putGhost(k, 13 + k % 2, 3, 2);
    putGhost(0, 1, 11, 1);
    place(1, 13, 64); step(UP_BUTTON, 6);
    for (int i = 0; i < 20 && !game.powerBurst; i++) step(UP_BUTTON);
    shot("08_PowerFlash");
    step(0, 3); shot("09_PowerBurst");
    step(0, 12); shot("10_Frightened");

    // Eat Blinky: put it on the player.
    putGhost(0, game.player.x >> 8, game.player.y >> 8, 1); step(0); step(0, 3);
    shot("11_GhostEaten");
    // The fright wearing off: the gauge and the ghosts blinking.
    game.powerTimer = 59; for (int i = 0; i < 4; i++) { if (game.ghosts[i].state != GhostStates::Wait) game.ghosts[i].fright = 1; }
    putGhost(1, 1, 12, 1);
    while (!(chgame.frameCount & 4)) step(0);
    hold(1); shot("12_FrightEnding");

    // The frightened ghosts, coming at you: Pinky near, Inky behind it.
    place(1, 19, 0); putGhost(1, 3, 19, 2); putGhost(2, 5, 19, 2); putGhost(3, 9, 19, 2);
    game.powerTimer = 200; for (int k = 1; k < 4; k++) game.ghosts[k].fright = 1;
    while (chgame.frameCount & 4) step(0);
    hold(1); shot("13_FrightenedGhosts");

    // The B map, the ghosts out of the way.
    game.powerTimer = 0;
    for (int k = 0; k < 4; k++) { game.ghosts[k].fright = 0; game.ghosts[k].eaten = false; putGhost(k, 13 + k % 2, 3, 2); }
    place(9, 15, 128); hold(9, B_BUTTON); shot("13b_FullMap");
    // A ghost behind you and one to your left: the warning arrows.
    for (int k = 0; k < 4; k++) { game.ghosts[k].fright = 0; game.ghosts[k].eaten = false; }
    game.powerTimer = 0;
    place(5, 19, 0); putGhost(0, 3, 19, 0); putGhost(2, 5, 17, 1); putGhost(1, 15, 3, 2); putGhost(3, 17, 3, 2);
    while (chgame.frameCount & 8) step(0);
    hold(1); shot("14_Warnings");

    // Brick and rock levels.
    game.level = 2; game.loadLevel(); game.resetPositions(); game.gameState = GameState::Play;
    for (int k = 0; k < 4; k++) putGhost(k, 13 + k % 2, 3, 2);
    hold(2); shot("15_Brick");
    game.level = 3; game.loadLevel(); game.resetPositions(); game.gameState = GameState::Play;
    for (int k = 0; k < 4; k++) putGhost(k, 13 + k % 2, 3, 2);
    hold(2); shot("16_Rock");

    // Caught: Blinky right in front, then the last life lost.
    game.level = 1; game.loadLevel(); game.resetPositions(); game.gameState = GameState::Play;
    game.lives = 1; game.score = 1234;
    place(1, 19, 0); putGhost(0, 2, 19, 2);
    step(0, 2); step(0, 10); shot("17_Caught");
    step(0, 60); shot("18_GameOver");
    while (chgame.frameCount * 3 % 270 != 105) step(0);
    shot("18b_GameOverWave");
    press(A_BUTTON); step(0, 20); shot("19_HighScoreEntry");
    press(UP_BUTTON); press(RIGHT_BUTTON); press(UP_BUTTON); press(UP_BUTTON); press(A_BUTTON); press(A_BUTTON);
    step(0, 10); shot("20_HighScores");
    press(A_BUTTON); step(0, 4);

    // The level clear.
    game.newGame(); step(0, 70);
    game.maze.pelletsLeft = 1; for (int y = 0; y < 21; y++) for (int x = 0; x < 19; x++) game.maze.cells[y][x] &= ~(Constants::CellPellet | Constants::CellPower);
    game.maze.cells[19][2] = Constants::CellPellet; place(1, 19, 0);
    for (int k = 0; k < 4; k++) putGhost(k, 9, 3, 2);
    step(UP_BUTTON, 14); while (!(chgame.frameCount & 4)) step(0); step(0);
    shot("21_Clear");


    // Eat each ghost in turn, many times, the others frightened and about the maze.
    {
        int open[400][2], nOpen = 0;
        for (int y = 1; y < 20; y++) for (int x = 1; x < 18; x++)
            if (game.maze.cellOpen(x, y) && !(y >= 8 && y <= 10 && x >= 7 && x <= 11)) { open[nOpen][0] = x; open[nOpen][1] = y; nOpen++; }
        long trials = 0, wrongGhost = 0;
        for (int t = 0; t < 2000; t++) {
            game.newGame(); game.gameState = GameState::Play;
            int victim = t % 4;
            int *p = open[rand() % nOpen];
            place(p[0], p[1], (rand() % 4) * 64);
            for (int k = 0; k < 4; k++) {
                int *q;
                do { q = open[rand() % nOpen]; } while (abs(q[0] - p[0]) + abs(q[1] - p[1]) < 3);
                putGhost(k, q[0], q[1], rand() % 4);
                game.ghosts[k].fright = 1;
            }
            putGhost(victim, p[0], p[1], rand() % 4); game.ghosts[victim].fright = 1;
            game.powerTimer = game.powerDuration();
            stepChecked(0, "direct");
            trials++;
            for (int k = 0; k < 4; k++) {
                bool should = k == victim;
                if (game.ghosts[k].eaten != should || (hudShows(k) == EATEN) != should) {
                    if (wrongGhost++ < 10) printf("  DIRECT WRONG: ate ghost %d, but ghost %d eaten=%d, HUD shows %s\n",
                                                   victim, k, game.ghosts[k].eaten, SHOWN[hudShows(k)]);
                }
            }
            // It stays hollow in the den, then comes back in its colour once out.
            for (int f = 0; f < 400 && game.gameState == GameState::Play && game.ghosts[victim].eaten; f++) stepChecked(0, "den");
        }
        printf("direct: %ld ghosts eaten one at a time, %ld wrong\n", trials, wrongGhost);
    }
    game.newGame();

    // Then random play: mostly forward, turning now and then. Every so often a
    // power pill's fright is given for free, so there are ghosts to eat.
    printf("scripted: %d blips, %d saves\n", audio::blips, save::stores);
    uint8_t held = 0; int holdFor = 0, maxLevel = 0, deaths = 0, games = 0;
    long eatenFrames = 0, powerFrames = 0;
    for (long f = 0; f < frames; f++) {
        if (--holdFor <= 0) {
            int r = rand() % 100;
            held = r < 55 ? UP_BUTTON : r < 65 ? (UP_BUTTON | LEFT_BUTTON) : r < 75 ? (UP_BUTTON | RIGHT_BUTTON)
                 : r < 80 ? LEFT_BUTTON : r < 85 ? RIGHT_BUTTON : r < 88 ? DOWN_BUTTON : r < 91 ? (A_BUTTON | LEFT_BUTTON)
                 : r < 94 ? B_BUTTON : r < 98 ? A_BUTTON : 0;
            holdFor = 2 + rand() % 30;
        }
        GameState before = game.gameState;
        if (game.gameState == GameState::Play && f % 400 == 0) {
            game.powerTimer = game.powerDuration();
            for (auto &g : game.ghosts) if (g.state != GhostStates::Wait) g.fright = 1;
        }
        stepChecked(held, "random");
        if (game.gameState == GameState::Dying && before != GameState::Dying) deaths++;
        if (game.gameState == GameState::Ready && before == GameState::Title) games++;
        if (game.level > maxLevel) maxLevel = game.level;
        if (game.powerTimer) powerFrames++;
        for (auto &g : game.ghosts) if (g.eaten) eatenFrames++;
    }
    printf("%ld random frames: %d games, %d deaths, level %d reached, %ld power frames, %ld eaten-ghost frames, "
           "%d blips, %d saves, offscreen pixels %lld\n",
           frames, games, deaths, maxLevel, powerFrames, eatenFrames, audio::blips, save::stores, offscreen);
    printf("HUD: %ld ghost icons checked, %ld wrong. Ghosts eaten: %ld (%ld frames with two or more at once), %ld not touching the player\n",
           hudChecks, hudWrong, eats, multiEats, eatsWrong);
}
