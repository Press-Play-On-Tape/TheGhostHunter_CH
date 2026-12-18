#!/usr/bin/env python3
"""Makes docs/cart.png, the game's picture in CHGame's visual menu (128 x 128):
the 3D view across the whole screen, the ghosts coming down a corridor, with
no map or HUD (scripts/host_test/shots/22_Cart.ppm, made by run.sh), and the
title (art/Banner.png) over its top, as on the title screen.

    sh scripts/host_test/run.sh && python3 scripts/make_cart.py

The menu allows 11 colours besides its own four (#FFF4D6, #808080, #000000,
#D62020: the SDK's spec/card.md), so the game's white, black and red become
those; if there are still more than 11, the least used become the nearest of
the rest. Run it again after changing the art, or paint docs/cart.png by hand
instead (and stop running this).
"""
from collections import Counter
from pathlib import Path

from PIL import Image

from make_art import PAL


def nearest(p, colours):
    return min(colours, key=lambda c: sum((a - b) ** 2 for a, b in zip(p, c)))


ROOT = Path(__file__).resolve().parent.parent
SHOT = ROOT / "scripts" / "host_test" / "shots" / "22_Cart.ppm"

TO_MENU = {PAL[0]: (0, 0, 0), PAL[1]: (255, 244, 214), PAL[8]: (214, 32, 32)}
MENU = {(0, 0, 0), (255, 244, 214), (128, 128, 128), (214, 32, 32)}


def main():
    cart = Image.open(SHOT).convert("RGB")

    # The title across the top, over the view, as on the title screen.
    title = Image.open(ROOT / "art" / "Banner.png").convert("RGBA")
    # (Its shadows are marked light blue, PAL[2]; the game draws them white.)
    def colour(p):
        if p[3] < 128 or nearest(p[:3], PAL) == PAL[15]:
            return (0, 0, 0, 0)
        c = nearest(p[:3], PAL[:15])
        return (*(PAL[1] if c == PAL[2] else c), 255)
    title.putdata([colour(p) for p in title.getdata()])
    cart.paste(title, ((128 - title.width) // 2, 2), title)

    cart.putdata([TO_MENU.get(p, p) for p in cart.getdata()])

    # Too many colours: the least used become the nearest of the rest, until 11 are left.
    merged = []
    while True:
        counts = Counter(p for p in cart.getdata() if p not in MENU)
        if len(counts) <= 11:
            break
        rare = min(counts, key=counts.get)
        into = nearest(rare, [c for c in set(cart.getdata()) if c != rare])
        merged.append(f"{rare} ({counts[rare]} px) into {into}")
        cart.putdata([into if p == rare else p for p in cart.getdata()])
    for m in merged:
        print(f"  merged {m}")
    own = {p for p in cart.getdata()} - MENU
    (ROOT / "docs").mkdir(exist_ok=True)
    cart.save(ROOT / "docs" / "cart.png")
    print(f"docs/cart.png: {len(own)} colours of its own, and {len(set(cart.getdata()) & MENU)} of the menu's")


if __name__ == "__main__":
    main()
