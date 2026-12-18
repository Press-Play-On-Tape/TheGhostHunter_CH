#!/usr/bin/env python3
"""Builds src/images/Sprites.h and Sprites.cpp, the art of The Ghost Hunter
on CHGame.

    python3 scripts/make_art.py            (from the sketch folder)

Every sprite is a PNG in art/, named as the game names it (art/GameOver.png
is Images::GameOver), drawn at the size it appears on the 128 x 128 screen:
nothing is scaled. Edit them freely and run this again. A PNG may be RGB(A)
or indexed: each colour goes to the nearest of the game's palette (PAL
below, the same as Palettes::Game in src/utils/Palettes.h); see-through
pixels, or magenta (255, 0, 255), are clear. art/palette.png shows the
fifteen colours, 0 to 14 from the left, and art/palette/ has them as swatch
files to paint with (scripts/make_swatches.py).

Frames are numbered: art/Sounds_00.png .. Sounds_03.png make Images::Sounds_00
.. Sounds_03 and an array, Images::Sounds[4] (and Images::Sounds_Count), when
there is no art/Sounds.png and the numbers run from 00 with none missing.

These are not sprites:

  * art/Font4x6.png, the font: the glyphs 4 pixels wide and a pixel apart,
    in the order of src/utils/Font4x6.cpp (A .. Z, a .. z, 0 .. 9, !, ., :).
    Any lit pixel is part of the glyph; the game draws it in a colour of its
    own.
  * art/Splash_*.png, the Press Play On Tape splash (from The Curse of
    AstaroK), in a palette of its own (SPLASH_PAL), loaded while it shows.

Some sprites are drawn in other colours than their own, through a remap
(src/utils/Palettes.h): the HUD's ghosts are painted red and drawn in each
ghost's colour; the warning arrows are painted white and take the colour of
the ghost they warn of.

art/sheet.png is a preview of them all, 3x.

Each sprite is in CHGame's span4 format (sprite4(): w, h, then each row's
runs, colour 15 = clear), packed to fit the flash: LZ-compressed where that
is smaller (pack()). The game unpacks a sprite into RAM to draw it
(Images::unpack() in src/images/Images.cpp).
"""

import re
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OUT = ROOT / "src" / "images"
SHEET = "sheet.png"
SWATCHES = "palette.png"
FONT = "Font4x6"
FONT_W = 4

CLEAR = 15
FRAME = re.compile(r"^(.*)_(\d\d)$")

# The game's palette, as Palettes::Game (src/utils/Palettes.h), in RGB444
# there: these are those, each nibble times 17.
PAL_444 = [
    0x000,      #  0 black
    0xFFF,      #  1 white
    0x5AF,      #  2 wall, nearest (the brightest)
    0x38F,      #  3 wall
    0x26D,      #  4 wall
    0x14B,      #  5 wall
    0x139,      #  6 wall
    0x026,      #  7 wall, furthest (the darkest)
    0xF22,      #  8 red: Blinky
    0xFAE,      #  9 pink: Pinky
    0x2EF,      # 10 cyan: Inky
    0xF82,      # 11 orange: Clyde
    0xFD2,      # 12 gold: the pellets, the power pills, the lives
    0x32F,      # 13 blue: a frightened ghost
    0xB4F,      # 14 violet: the power pills' glow
    0xF0F,      # 15 clear: never drawn
]
PAL = [((c >> 8 & 15) * 17, (c >> 4 & 15) * 17, (c & 15) * 17) for c in PAL_444]
NAMES = ["black", "white", "wall 1 (nearest)", "wall 2", "wall 3", "wall 4", "wall 5", "wall 6 (furthest)",
         "red (Blinky)", "pink (Pinky)", "cyan (Inky)", "orange (Clyde)", "gold", "frightened blue",
         "violet (power glow)", "clear"]

# The splash screen's own colours, as Palettes::Splash.
SPLASH_PAL = [(0, 0, 0), (255, 255, 255), (0, 0, 255), (37, 155, 255), (251, 0, 61), (253, 146, 9),
              (255, 255, 10), (15, 119, 64)] + [(0, 0, 0)] * 7 + [(255, 0, 255)]


def palette_of(name):
    return SPLASH_PAL if name.startswith("Splash_") else PAL


def load_png(path, pal):
    im = Image.open(path).convert("RGBA")
    cache = {}

    def colour(p):
        if p not in cache:
            # The nearest of the palette's colours, magenta (clear) among them: a
            # paint program that saves in another colour profile shifts them all
            # a little, (255, 0, 255) to (251, 0, 255) say.
            nearest = min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(p[:3], pal[i])))
            cache[p] = CLEAR if p[3] < 128 or nearest == CLEAR else nearest
        return cache[p]
    return [[colour(im.getpixel((x, y))) for x in range(im.width)] for y in range(im.height)]


def span4(pixels):
    """w, h, then per row: the number of runs, then each run as (length - 1) << 4 | colour."""
    h = len(pixels)
    w = len(pixels[0]) if h else 0
    out = [w, h]
    for row in pixels:
        row = list(row)
        while row and row[-1] == CLEAR:
            row.pop()
        runs = []
        i = 0
        while i < len(row):
            c = row[i]
            n = 1
            while i + n < len(row) and row[i + n] == c and n < 16:
                n += 1
            runs.append(((n - 1) << 4) | c)
            i += n
        out.append(len(runs))
        out += runs
    return out


# Packing: [0, w, h, span4 rows ...] as it is, or [1, w, h, length (2 bytes,
# low first), LZ data] where the LZ form is smaller. The LZ data is a flags
# byte for each eight items (lowest bit first): 0 a byte as it is, 1 a copy
# of 3 to 34 bytes from up to 2048 back in the rows, as two bytes:
# (back - 1) & 255, then ((back - 1) >> 8) << 5 | (length - 3).
LZ_BACK, LZ_MIN, LZ_MAX = 2048, 3, 34


def lz(data):
    out, items = bytearray(), []
    heads = {}
    i = 0
    while i < len(data):
        best = back = 0
        for j in reversed(heads.get(bytes(data[i:i + LZ_MIN]), [])):
            if i - j > LZ_BACK:
                break
            n = 0
            while i + n < len(data) and data[j + n] == data[i + n] and n < LZ_MAX:
                n += 1
            if n > best:
                best, back = n, i - j
        step = best if best >= LZ_MIN else 1
        items.append((back, best) if best >= LZ_MIN else data[i])
        for k in range(i, i + step):
            heads.setdefault(bytes(data[k:k + LZ_MIN]), []).append(k)
        i += step
    for g in range(0, len(items), 8):
        group = items[g:g + 8]
        out.append(sum(1 << b for b, it in enumerate(group) if isinstance(it, tuple)))
        for it in group:
            if isinstance(it, tuple):
                back, n = it
                out += bytes(((back - 1) & 255, ((back - 1) >> 8) << 5 | (n - LZ_MIN)))
            else:
                out.append(it)
    return bytes(out)


def unlz(packed, length):
    out, i = bytearray(), 0
    while len(out) < length:
        flags = packed[i]; i += 1
        for b in range(8):
            if len(out) >= length:
                break
            if flags >> b & 1:
                back = (packed[i] | (packed[i + 1] >> 5) << 8) + 1
                n = (packed[i + 1] & 31) + LZ_MIN
                i += 2
                for _ in range(n):
                    out.append(out[-back])
            else:
                out.append(packed[i]); i += 1
    return bytes(out)


def pack(data):
    body = bytes(data[2:])
    packed = lz(body)
    assert unlz(packed, len(body)) == body
    if len(packed) + 3 < len(body):
        return [1, data[0], data[1], len(body) & 255, len(body) >> 8] + list(packed)
    return [0] + list(data)


def c_bytes(data, per_line=24):
    return "\n".join("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + per_line]) + ","
                     for i in range(0, len(data), per_line))


def font_table(px):
    """The glyphs' columns, FONT_W a glyph, the lowest bit at the top."""
    w = len(px[0])
    n = (w + 1) // (FONT_W + 1)
    cols = []
    for g in range(n):
        for c in range(FONT_W):
            cols.append(sum(1 << y for y in range(len(px)) if px[y][g * (FONT_W + 1) + c] != CLEAR))
    return n, cols


def main():
    pngs = sorted(p for p in ART.glob("*.png") if p.name not in (SHEET, SWATCHES))
    if not pngs:
        sys.exit("no PNGs in art/")

    images = {p.stem: load_png(p, palette_of(p.stem)) for p in pngs}
    if FONT not in images:
        sys.exit(f"art/{FONT}.png is missing")

    h = ["// Generated by scripts/make_art.py from art/*.png: do not edit.", "", "#pragma once", "",
         "#include <stdint.h>", "", "namespace Images {", ""]
    cpp = ["// Generated by scripts/make_art.py from art/*.png: do not edit.", "", '#include "Sprites.h"', "",
           "namespace Images {", ""]
    total = raw = unpacked = 0
    sprites = {n: px for n, px in images.items() if n != FONT}
    for name, px in sprites.items():
        data = span4(px)
        raw += len(data)
        packed = pack(data)
        if packed[0] == 1:
            unpacked = max(unpacked, len(data))
        total += len(packed)
        h.append(f"    extern const uint8_t {name}[];{' ' * max(1, 30 - len(name))}// {len(px[0])} x {len(px)}")
        cpp.append(f"const uint8_t {name}[] = {{\n{c_bytes(packed)}\n}};\n")

    # Numbered frames make an array, when nothing else has the name.
    groups = {}
    for name in sprites:
        m = FRAME.match(name)
        if m and m.group(1) not in sprites:
            groups.setdefault(m.group(1), []).append(int(m.group(2)))
    h += ["", "    // Frames, in order."]
    for base, numbers in sorted(groups.items()):
        numbers.sort()
        if numbers != list(range(len(numbers))):
            continue
        h.append(f"    constexpr uint8_t {base}_Count = {len(numbers)};")
        h.append(f"    extern const uint8_t * const {base}[{len(numbers)}];")
        cpp.append(f"const uint8_t * const {base}[{len(numbers)}] = {{ "
                   + ", ".join(f"{base}_{i:02}" for i in numbers) + " };\n")
        total += 4 * len(numbers)

    # The font.
    glyphs, cols = font_table(images[FONT])
    h += ["", f"    // The 4x6 font, art/{FONT}.png: {FONT_W} columns a glyph, the top row in bit 0.",
          f"    constexpr uint8_t FontGlyphs = {glyphs};", f"    extern const uint8_t {FONT}[];"]
    cpp.append(f"const uint8_t {FONT}[] = {{\n{c_bytes(cols)}\n}};\n")
    total += len(cols)

    h += ["", "    // The RAM a packed sprite unpacks into (Images::unpack()).",
          f"    constexpr uint16_t UnpackSize = {unpacked};", "", "}", ""]
    cpp += ["}", ""]

    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "Sprites.h").write_text("\n".join(h))
    (OUT / "Sprites.cpp").write_text("\n".join(cpp))

    # A sheet of every sprite, 3x, on grey, to look at.
    x = y = rowh = 0
    W = 420
    place = []
    for name, px in images.items():
        w, hh = len(px[0]), len(px)
        if x + w > W:
            x, y, rowh = 0, y + rowh + 3, 0
        place.append((name, px, x, y))
        x += w + 3
        rowh = max(rowh, hh)
    sheet = Image.new("RGB", (W, y + rowh), (120, 100, 120))
    for name, px, ox, oy in place:
        pal = palette_of(name)
        for yy, row in enumerate(px):
            for xx, c in enumerate(row):
                if c != CLEAR:
                    sheet.putpixel((ox + xx, oy + yy), pal[c])
    sheet.resize((sheet.width * 3, sheet.height * 3), Image.NEAREST).save(ART / SHEET)

    # The palette, to paint with.
    sw = Image.new("RGB", (16 * 15, 16), (0, 0, 0))
    for i in range(15):
        sw.paste(PAL[i], (i * 16, 0, i * 16 + 15, 16))
    sw.resize((sw.width * 2, sw.height * 2), Image.NEAREST).save(ART / SWATCHES)

    print(f"{len(sprites)} sprites, {total} bytes packed ({raw} unpacked), {len(groups)} frame sets, "
          f"the font {glyphs} glyphs. Sheet: art/{SHEET}")


if __name__ == "__main__":
    main()
