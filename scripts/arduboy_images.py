#!/usr/bin/env python3
"""Reads the Arduboy original's pictures (original/src/Images.h and its font,
original/src/fonts/Font4x6.cpp). Used once, by scripts/convert_arduboy_art.py,
to make the first art/*.png.

Two formats are found there (Arduboy2's Sprites):

  * a sprite: w, h, then for each frame ceil(h / 8) pages of w column bytes,
    the lowest bit at the top;
  * a mask for Sprites::drawExternalMask(): the same pages, without w and h.
"""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IMAGES = ROOT / "original" / "src" / "Images.h"
FONT = ROOT / "original" / "src" / "fonts" / "Font4x6.cpp"


def _arrays(text):
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r"^\s*#[^\n]*", "", text, flags=re.M)     # the font's #ifdef USE_LOWER_CASE: it is on
    out = {}
    for m in re.finditer(r"(?:const\s+)?uint8_t\s+(?:PROGMEM\s+)?(\w+)\s*\[\s*\]\s*(?:PROGMEM\s*)?=\s*\{(.*?)\}\s*;", text, re.S):
        values = [v.strip() for v in m.group(2).split(",") if v.strip()]
        out[m.group(1)] = bytes(int(v, 0) & 255 for v in values)
    return out


def read_arrays():
    """Every `const uint8_t NAME[] = { ... };` in Images.h: {name: bytes}."""
    return _arrays(IMAGES.read_text())


def read_font():
    """The font's bytes (w, h, then 4 column bytes a glyph)."""
    return _arrays(FONT.read_text())["font_images"]


def sprite_frames(data):
    """An Arduboy2 Sprites image: a list of frames, each rows of 0/1."""
    w, h = data[0], data[1]
    pages = (h + 7) // 8
    size = w * pages
    frames = []
    for f in range((len(data) - 2) // size):
        base = 2 + f * size
        frames.append([[(data[base + (y // 8) * w + x] >> (y % 8)) & 1 for x in range(w)] for y in range(h)])
    return frames


def mask_frames(data, w, h):
    """A mask for drawExternalMask(): pages as a sprite's, without w and h."""
    pages = (h + 7) // 8
    size = w * pages
    return [[[(data[f * size + (y // 8) * w + x] >> (y % 8)) & 1 for x in range(w)] for y in range(h)]
            for f in range(len(data) // size)]


if __name__ == "__main__":
    for name, data in read_arrays().items():
        print(f"{name:24} {len(data):5}  {data[0]:3} {data[1]:3}")
