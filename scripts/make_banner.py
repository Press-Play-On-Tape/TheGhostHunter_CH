"""The title's banner, art/Banner.png: THE GHOST / HUNTER, in the style of
the original banner (kept as art/old/Banner_Original.png).

    python3 scripts/make_banner.py          then python3 scripts/make_art.py

The letters' faces are taken from art/GameOver.png (G E O R) and the old
banner (N S); H, T and U are drawn below in the same style: 13 rows, strokes
3 pixels wide. Then, as the old art has it:
  * the shadow: the faces moved 2 down and 2 right, less the faces grown by a
    pixel (thin lines down and to the right of each letter);
  * the outline: black, the faces and shadow grown by 2 pixels.
The faces are white and the shadows Wall1 (light blue), as drawRibbon()
in src/Hud.cpp expects.
"""
from pathlib import Path
from PIL import Image
import numpy as np

ART = Path(__file__).resolve().parent.parent / "art"
OUT = ART / "Banner.png"
LINES = (("THE GHOST", 2), ("HUNTER", 20))     # the words, and their top rows

def face(name, rows):
    im = np.array(Image.open(ART / f'{name}.png').convert('RGB')).astype(int)
    return (im == (255, 255, 255)).all(axis=2)[rows[0]:rows[1]]

def glyphs(F):
    cols = F.any(axis=0); out = []; x = 0
    while x < len(cols):
        if cols[x]:
            s = x
            while x < len(cols) and cols[x]: x += 1
            out.append(F[:, s:x])
        else: x += 1
    return out

go = glyphs(face('GameOver', (2, 15)))          # G A M E O V E R
b1 = glyphs(face('old/Banner_Original', (2, 15)))     # M R . B L I N K Y ' S
G = {'G': go[0], 'E': go[3], 'O': go[4], 'R': go[7], 'N': b1[6], 'S': b1[-1]}

def draw(rows): return np.array([[c == '#' for c in r] for r in rows])
G['H'] = draw(["###.....###"] * 5 + ["###########"] * 2 + ["###.....###"] * 6)
G['T'] = draw(["###########"] * 2 + ["....###...."] * 11)
G[' '] = np.zeros((13, 5), bool)                       # a space: 5 + the gaps either side
O = G['O']; G['U'] = np.vstack([np.array([[c == '#' for c in "###....###"]] * 10), O[10:]])

for k, g in G.items(): assert g.shape[0] == 13, (k, g.shape)

W, H, GAP = 128, 40, 3
F = np.zeros((H, W), bool)
for word, top in LINES:
    gs = [G[c] for c in word]
    width = sum(g.shape[1] for g in gs) + GAP * (len(gs) - 1) + 2        # + the shadow's 2
    x = (W - width) // 2
    for g in gs:
        F[top:top + 13, x:x + g.shape[1]] |= g
        x += g.shape[1] + GAP

def sh(m, dx, dy):
    o = np.zeros_like(m)
    o[max(dy,0):H+min(dy,0), max(dx,0):W+min(dx,0)] = m[max(-dy,0):H-max(dy,0), max(-dx,0):W-max(dx,0)]
    return o
def dil(m, r):
    o = m.copy()
    for dx in range(-r, r + 1):
        for dy in range(-r, r + 1): o |= sh(m, dx, dy)
    return o

S = sh(F, 2, 2) & ~dil(F, 1)
K = dil(F | S, 2) & ~(F | S)
img = Image.new('RGBA', (W, H), (255, 0, 255, 255))
px = img.load()
for y in range(H):
    for x in range(W):
        if F[y, x]: px[x, y] = (255, 255, 255, 255)
        elif S[y, x]: px[x, y] = (85, 170, 255, 255)
        elif K[y, x]: px[x, y] = (0, 0, 0, 255)
img.save(OUT)
print(f"{OUT.relative_to(ART.parent)}: {' / '.join(w for w, _ in LINES)}")
