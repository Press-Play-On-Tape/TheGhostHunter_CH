#!/usr/bin/env python3
"""Packs the game as build/TheGhostHunter_CH.chgame, the file CHGame shares games
in (the SD card menu installs from it; `chgame cart prepare` makes a card).

It carries both boards' programs, build/rev0/TheGhostHunter_CH.bin and
build/rev1/TheGhostHunter_CH.bin (build both first), with the game's details
from chgame.json and its menu picture, docs/cart.png (128 x 128).

It needs the CHGame repository (github.com/bateske/CHGame) for its cart
library, tools/chcart:

    python3 scripts/make_chgame.py --sdk ~/path/to/CHGame
    (or set CHGAME_SDK to that folder)
"""
import argparse
import os
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
BOARDS = ("rev0", "rev1")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--sdk", default=os.environ.get("CHGAME_SDK"), help="the CHGame repository")
    ap.add_argument("--out", default=str(ROOT / "build" / "TheGhostHunter_CH.chgame"))
    a = ap.parse_args()
    if not a.sdk or not (pathlib.Path(a.sdk) / "tools" / "chcart").is_dir():
        sys.exit("give the CHGame repository: --sdk DIR or CHGAME_SDK (it has tools/chcart)")
    sys.path.insert(0, str(pathlib.Path(a.sdk) / "tools"))
    from chcart import model, sources, zipio

    game = None
    for board in BOARDS:
        image = ROOT / "build" / board / "TheGhostHunter_CH.bin"
        if not image.exists():
            sys.exit(f"{image.relative_to(ROOT)} is missing: build {board} first")
        g = sources.from_sketch(ROOT, image.read_bytes(), board)
        if game is None:
            game = g
        else:
            game.binaries.update(g.binaries)

    cart = model.Cart(title=game.title, games=[game], version=game.version, author=game.author,
                      license=game.license, url=game.url, sourceUrl=game.sourceUrl)
    out = pathlib.Path(a.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    data = zipio.write(cart, out)
    print(f"{out.relative_to(ROOT) if out.is_relative_to(ROOT) else out}: {len(data)} B, "
          + ", ".join(f"{b} {len(i)} B" for b, i in game.binaries.items()))

    issues = []
    zipio.load(out, issues)
    for i in issues:
        print(f"  {i}")
    if any(i.error for i in issues):
        sys.exit(1)


if __name__ == "__main__":
    main()
