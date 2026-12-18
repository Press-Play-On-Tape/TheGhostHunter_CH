# The Ghost Hunter: CHGame

A first-person Pac-Man for the Arduboy, converted for the CHGame (128 x 128, 16 colours).
It began as a port of the Arduboy game *Mr Blinky's Revenge*.

## Screen layout

The original's 96 x 64 view is not scaled up. It is drawn at the same focal length, just taller, so you see more of the maze: walls close by are no longer cut off, and the floor shows.

| Where | What |
|---|---|
| x 0–95, y 0–111 | The 3D view. Its horizon is at y 56. |
| x 96 | A divider, with a black line either side (x 95 and 97) |
| x 98–127, y 0–110 | The map, 3 pixels per cell as in the original. It shows the whole maze from top to bottom, centred vertically, and 10 cells across. It follows the player and stops at the maze's sides. |
| y 112 | A divider, with a black line either side (y 111 and 113) |
| y 113–127 | The HUD: the four ghosts, the score (after `SC:`) and the lives. After a power pill, a gauge replaces the score and lives. |

Hold B in play to see the whole maze over the view, at 5 pixels per cell.

On the title screen, B steps through four settings in turn: sound on and arrows on; sound off and arrows on; sound on and arrows off; sound off and arrows off. The setting is saved.

The positions are in `Screen::` in `src/utils/Constants.h`. To show more maze across (but less of it vertically), set `Screen::MapCell` to 2; to make the map bigger, set it to 4 or 5.

### The HUD's ghosts

| Look | Meaning |
|---|---|
| Their own colour (red, pink, cyan, orange) | Hunting, or waiting in the den at the start |
| White, outlined in their own colour | Frightened by a power pill and running away. They flash back to their own colour as the fright ends, and so does the gauge. |
| Hollow, with only their eyes | Eaten: back in the den until they come out again |

## Colours

- **Walls** fade from the brightest blue (`Wall1`) close by, through five darker blues, to black about 8 cells away. A 2 x 2 dither blends neighbouring shades. Each wall's top and bottom edge is drawn two shades brighter, giving a neon outline. Walls facing north or south are a little darker than those facing east or west, as in the original.
- **Ghosts:** Blinky is red, Pinky pink, Inky cyan and Clyde orange. Each has a black rim, white eyes and black pupils that look the way the ghost is moving. Frightened ghosts are blue and flash white as the fright ends.
- **Pellets** are gold with a black rim. **Power pills** are gold with a white glint and a pulsing violet glow.
- The warning arrows for a ghost that is out of sight are drawn in that ghost's colour.

## Editing the art

Every picture is in `art/*.png`, at its real size, in the game's 16 colours. Magenta (`#FF00FF`) is transparent.

- **Palette files:** `art/palette/TheGhostHunter.clr` is for the Mac colour picker (in the *Colour Palettes* tab, open the menu, then *Open…*, or copy the file to `~/Library/Colors`). `art/palette/TheGhostHunter.ase` is for Photoshop, Aseprite and similar programs. The `TheGhostHunter_Splash` files hold the splash screen's colours. `art/palette.png` shows the colours, numbered 0 to 14 from the left.
- **After editing:** run `python3 scripts/make_art.py`. It rebuilds `src/images/Sprites.*` and writes `art/sheet.png`, which shows every sprite.
- **Changing the palette:** edit `PAL_444` in `scripts/make_art.py` and `Palettes::Game` in `src/utils/Palettes.h`, then run `python3 scripts/make_swatches.py`.
- **The title banner:** `python3 scripts/make_banner.py` makes `art/Banner.png` (THE GHOST / HUNTER) in the style of the original banner, which is kept as `art/old/Banner_Original.png`. The script reuses the letters it can from that banner and from GAME OVER, and draws H, T and U to match. It then adds the shadows and black outline the same way the original art has them. To change the words, edit `LINES` in the script; any letter it has no glyph for has to be drawn there first. Then run `python3 scripts/make_art.py`.
- **The banner and GAME OVER:** in `art/Banner.png` and `art/GameOver.png` the letters are white and their shadows light blue (palette 2). The title only uses those to tell face from shadow: both are drawn white, or in the band's colours.
- **Recoloured sprites:**
  - `art/HUD_Ghost.png`, `art/HUD_GhostDead.png` and the outline of `art/HUD_GhostScared.png` are painted red. The HUD draws each ghost by replacing the red with that ghost's colour.
  - `art/WarningSide_*.png` and `art/WarningBehind.png` are painted white. The white is replaced by the colour of the ghost they warn about.
- **Not pictures:** the pellets, power pills and the ghosts in the maze are drawn by `src/Render.cpp`, at any size.

`scripts/convert_arduboy_art.py` made the first `art/*.png` from the original's bitmaps, and it also draws the HUD sprites. Running it again overwrites any edits, so it asks first. It reads the Arduboy original's `original/src/Images.h`, so it only works with that in place.

## Building

1. Build both boards with `sh scripts/build.sh`. You don't need the Arduino IDE or `arduino-cli`: the script runs the board package's own compiler with its recipe and the IDE's default menu settings. It writes `build/<board>/TheGhostHunter_CH.bin`, plus a `.chg` for the SD menu. Alternatively, build the sketch in the Arduino IDE for the CHGame `rev0` and `rev1` boards, and copy each `.bin` to `build/<board>/TheGhostHunter_CH.bin`.
2. Pack the cart:
   ```
   python3 scripts/make_chgame.py --sdk <CHGame repository>
   ```
   This writes `build/TheGhostHunter_CH.chgame`.

The menu picture, `docs/cart.png`, is made by `python3 scripts/make_cart.py`: the title over a host-test screenshot (`22_Cart`) of the 3D view across the whole screen, without the map or HUD.

## Host test

```
sh scripts/host_test/run.sh [frames] [seed]
```

This plays the game on the Mac under UBSan. A script first walks through the splash, the title, a power pill, a ghost being eaten, the full map, the brick and rock levels, being caught, the game over and the high scores. Then it plays with random button presses. It saves each scene to `scripts/host_test/shots/*.png`.

## Changes from the Arduboy version

- **Name:** *The Ghost Hunter*, with a new title banner. The save is new too (its tag is `TGHv`), so high scores saved under the old name start again.

- **Screen:** a taller view with a floor, a full-height map, and the HUD along the bottom, with the ghosts' state and a power gauge (see above).
- **Colour:** everything described above.
- **Title banner and GAME OVER:** the title reads THE GHOST HUNTER. Both are white, with a slanted band of colour (gold, orange, pink, violet, cyan; 35 pixels wide) sweeping through it about every 3 seconds (90 frames). In the band, each letter's shadow is a darker colour than its face (gold → orange, orange → red, pink → violet, violet → blue, cyan → light blue). `drawRibbon()` in `src/Hud.cpp` draws both. PRESS A, under GAME OVER, stays white.
- **Splash:** the Press Play On Tape splash, in colour, from *The Curse of AstaroK*.
- **Pellets and ghosts:** a pellet closer than a ghost is now drawn in front of it. The original always drew the ghosts over the pellets.
- **Exit:** hold START for 3 s to go back to the menu (CHGame's standard).
- **Save:** the high scores, the warning-arrow setting and the sound setting are saved together in flash.
