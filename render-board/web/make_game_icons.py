"""Builds game_icons.jpg, the one picture sheet for the /play menu.

python3 make_game_icons.py <folder with the owner's pictures 1..11>
python3 make_game_icons.py --patch   (redraws only the Shape Fun tile)
Ten 200 px tiles, five across, in the order of ICONS in TouchPadPage.h.
The Shape Fun tile is drawn here.
"""
import math, os, sys
from PIL import Image, ImageDraw

SRC, T = sys.argv[1], 200
NIGHT = (18, 20, 34)

def load(name, box=None):
    im = Image.open(os.path.join(SRC, name)).convert('RGBA')
    return im.crop(box) if box else im

def fill(im):
    s = min(im.size); x, y = (im.width - s) // 2, (im.height - s) // 2
    return im.crop((x, y, x + s, y + s)).resize((T, T), Image.LANCZOS)

def whole(im, margin=14, bg=NIGHT):
    im = im.copy(); box = im.getchannel('A').getbbox()
    if box: im = im.crop(box)
    im.thumbnail((T - 2 * margin, T - 2 * margin), Image.LANCZOS)
    out = Image.new('RGBA', (T, T), bg + (255,))
    out.alpha_composite(im, ((T - im.width) // 2, (T - im.height) // 2))
    return out

def cut_white(im):
    """Plain white around an object becomes see-through."""
    im = im.copy(); w, h = im.size
    for p in ((0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)):
        if im.getpixel(p)[3] and min(im.getpixel(p)[:3]) > 235:
            ImageDraw.floodfill(im, p, (0, 0, 0, 0), thresh=40)
    return im

def shapes():
    """Shape Fun: a few of our shapes, overlapping, in full colors."""
    k = 4; im = Image.new('RGBA', (T * k, T * k), NIGHT + (255,)); d = ImageDraw.Draw(im)
    P = lambda pts: [(x * k, y * k) for x, y in pts]
    d.ellipse([(28 * k, 92 * k), (108 * k, 172 * k)], fill=(0, 190, 255))              # sphere
    d.polygon(P([(100, 30), (176, 160), (24, 160)]), fill=(255, 40, 110))               # tetrahedron
    d.polygon(P([(120, 70), (160, 50), (190, 70), (190, 120), (150, 140), (120, 120)]), fill=(255, 200, 0))  # box
    d.line(P([(120, 70), (150, 90), (190, 70)]), fill=NIGHT, width=4 * k); d.line(P([(150, 90), (150, 140)]), fill=NIGHT, width=4 * k)
    d.ellipse([(40 * k, 18 * k), (96 * k, 60 * k)], outline=(60, 255, 120), width=11 * k)  # torus
    return im.resize((T, T), Image.LANCZOS)

if SRC == '--patch':  # redraw only our own tile into the sheet that exists
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'game_icons.jpg')
    sheet = Image.open(out).convert('RGB'); sheet.paste(shapes().convert('RGB'), (4 * T, T))
    sheet.save(out, quality=82, optimize=True); print(out, os.path.getsize(out)); sys.exit()

tiles = [
    fill(load('5.webp')),                                    # Tetris 3D
    fill(load('4.png', (0, 154, 421, 575))),                 # Tetris 2D
    fill(load('1.webp').crop((22, 22, 490, 490))),           # Breakout 3D
    fill(load('6.png', (206, 0, 474, 268))),                 # Breakout 2D
    fill(load('8.png')),                                     # Snake 3D
    fill(load('7.png', (100, 40, 440, 380))),                # Snake 2D
    whole(cut_white(load('9.png'))),                         # Rubiks
    whole(cut_white(load('11.webp')), 8, (30, 70, 150)),     # Frogger
    whole(cut_white(load('2.webp')), 12, (40, 60, 130)),     # Pellet Chase 2D
    shapes(),                                                # Shape Fun
]
sheet = Image.new('RGB', (5 * T, 2 * T), NIGHT)
for i, t in enumerate(tiles): sheet.paste(t.convert('RGB'), (i % 5 * T, i // 5 * T))
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'game_icons.jpg')
sheet.save(out, quality=82, optimize=True); print(out, os.path.getsize(out))
