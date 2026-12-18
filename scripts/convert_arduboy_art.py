#!/usr/bin/env python3
"""Turns the Arduboy original's pictures into art/*.png, once, and draws the
new HUD's sprites.

    python3 scripts/convert_arduboy_art.py          (from the sketch folder)

It was run to make the first art/*.png. Running it again overwrites any
edits made to them since, so it asks first (--force skips the question).

Every picture keeps its size: nothing is scaled. The originals were drawn
with Sprites::drawExternalMask(): where the mask is lit, the picture's lit
pixels were white and the others black. Here the lit pixels take a colour
(COLOURS below) and the rest stay black; outside the mask is clear.

The pellets, power pills and ghosts in the maze are drawn by the game
itself (src/Render.cpp), at any size, so they have no pictures here.
"""

import sys
from pathlib import Path

from PIL import Image

import arduboy_images as ab
from make_art import PAL, CLEAR

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"

BLACK, WHITE, SHADOW, RED, GOLD, BLUE = 0, 1, 2, 8, 12, 13

# name: (source, the lit pixels' colour: a number, or a function of (x, y)).
# A source with several frames makes Name_00, Name_01 ..
SPRITES = {
    "Banner":        ("Banner", WHITE),                                      # the original banner: shadow marked below (now art/old/Banner_Original.png)
    "GameOver":      ("GameOver", WHITE),                                    # GAME OVER (shadow marked below) / PRESS A
    "Sounds":        ("Sounds", WHITE),                                      # the title's settings icon
    "Arrows":        ("Arrows", WHITE),                                      # the player on the map
    "WarningSide":   ("WarningSide", WHITE),                                 # remapped to the ghost's colour
    "WarningBehind": ("WarningBehind", WHITE),
}

# The new HUD's sprites, drawn here: R red (remapped to each ghost's colour),
# W white, K black, B frightened blue, G gold, . clear.
DRAWN = {
    # A ghost about the maze: in its own colour (the HUD remaps the red).
    "HUD_Ghost": [
        "...RRRR...",
        ".RRRRRRRR.",
        ".RWWRRWWR.",
        "RRWKRRWKRR",
        "RRWKRRWKRR",
        "RRRRRRRRRR",
        "RRRRRRRRRR",
        "RRRRRRRRRR",
        "RRRRRRRRRR",
        "R.RR..RR.R",
    ],
    # Running away (frightened): white, outlined in red (the ghost's colour).
    "HUD_GhostScared": [
        "...RRRR...",
        ".RRWWWWRR.",
        ".RWWWWWWR.",
        "RWBBWWBBWR",
        "RWBBWWBBWR",
        "RWWWWWWWWR",
        "RBWBWWBWBR",
        "RWBWBBWBWR",
        "RRWWRRWWRR",
        "R.RR..RR.R",
    ],
    # Eaten, until it leaves the den again: hollow, its eyes left.
    "HUD_GhostDead": [
        "...RRRR...",
        ".RR....RR.",
        ".RWW..WWR.",
        "R.WK..WK.R",
        "R.WK..WK.R",
        "R........R",
        "R........R",
        "R........R",
        "R........R",
        "R.RR..RR.R",
    ],
    # A life.
    "HUD_Life": [
        "..GGG..",
        ".GGGGG.",
        "GGGGG..",
        "GGGG...",
        "GGGGG..",
        ".GGGGG.",
        "..GGG..",
    ],
}
KEY = {"R": RED, "W": WHITE, "K": BLACK, "B": BLUE, "G": GOLD, ".": CLEAR}


# Sprites whose letters cast a shadow (thin lines down and to the right),
# and how many rows of them have it: the rest (GAME OVER's PRESS A) is left
# alone. The shadows are painted SHADOW, so the game can draw them darker
# than the letters.
SHADOWED = {"Banner": 40, "GameOver": 22}


def mark_shadow(rows, h):
    """A face pixel is in a solid 2 x 2 block (the strokes are 3 wide); any
    other lit one is the shadow's (1-pixel lines)."""
    w = len(rows[0])
    lit = lambda x, y: 0 <= x < w and 0 <= y < h and rows[y][x] not in (BLACK, CLEAR)
    face = lambda x, y: any(all(lit(x + dx + i, y + dy + j) for i in (0, 1) for j in (0, 1))
                            for dx in (-1, 0) for dy in (-1, 0))
    return [[SHADOW if y < h and lit(x, y) and not face(x, y) else rows[y][x] for x in range(w)] for y in range(len(rows))]


def save(name, rows):
    """rows of palette indices (CLEAR = see-through) to art/<name>.png."""
    im = Image.new("RGBA", (len(rows[0]), len(rows)), (255, 0, 255, 255))
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c != CLEAR:
                im.putpixel((x, y), PAL[c] + (255,))
    im.save(ART / f"{name}.png")


def main():
    existing = [n for n in list(SPRITES) + list(DRAWN) + ["Font4x6"] if list(ART.glob(f"{n}*.png"))]
    if existing and "--force" not in sys.argv:
        if input(f"This overwrites art/ ({', '.join(existing)}). Go on? [y/N] ").lower() != "y":
            sys.exit("Nothing written.")
    ART.mkdir(exist_ok=True)
    arrays = ab.read_arrays()

    for name, (source, colour) in SPRITES.items():
        data = arrays[source]
        w, h = data[0], data[1]
        frames = ab.sprite_frames(data)
        masks = ab.mask_frames(arrays[source + "_Mask"], w, h)
        for f, (pic, mask) in enumerate(zip(frames, masks)):
            rows = [[(colour(x, y) if callable(colour) else colour) if pic[y][x] else BLACK if mask[y][x] else CLEAR
                     for x in range(w)] for y in range(h)]
            if name in SHADOWED:
                rows = mark_shadow(rows, SHADOWED[name])
            save(name if len(frames) == 1 else f"{name}_{f:02}", rows)

    for name, art in DRAWN.items():
        save(name, [[KEY[c] for c in row] for row in art])

    # The font: 64 glyphs (A-Z, a-z, 0-9, !, .), 4 columns each and a clear
    # one between; then a colon, which the original hadn't (one column wide).
    font = ab.read_font()
    w, h = font[0], font[1]
    glyphs = (len(font) - 2) // w
    rows = [[CLEAR] * (glyphs * (w + 1) - 1) for _ in range(h)]
    for g in range(glyphs):
        for c in range(w):
            col = font[2 + g * w + c]
            for y in range(h):
                if col >> y & 1:
                    rows[y][g * (w + 1) + c] = WHITE
    for row in rows:
        row += [CLEAR] * (w + 1)
    rows[1][glyphs * (w + 1)] = rows[4][glyphs * (w + 1)] = WHITE
    glyphs += 1
    save("Font4x6", rows)

    print(f"art/: {len(SPRITES)} converted, {len(DRAWN)} drawn, the font {glyphs} glyphs")


if __name__ == "__main__":
    main()
