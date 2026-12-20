"""Builds game_icons.jpg, the one picture sheet for the /play menu.

python3 make_game_icons.py <folder with the owner's pictures 1..11>
Ten 200 px tiles, five across, in the order of ICONS in TouchPadPage.h.
Draw is drawn here (the owner's brush picture is a watermarked stock
preview, so this is our own brush stroke instead).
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

def brush():
    k = 4; im = Image.new('RGBA', (T * k, T * k), NIGHT + (255,)); d = ImageDraw.Draw(im)
    bands = [(255, 40, 40), (255, 140, 0), (255, 220, 0), (40, 220, 70), (0, 190, 255), (70, 90, 255), (190, 60, 255)]
    for i in range(1400):
        t = i / 1399
        x = 62 + 116 * t; y = 138 + 34 * math.sin(t * 6.0) - 22 * t
        slope = math.atan2(34 * 6.0 * math.cos(t * 6.0) - 22, 116)
        wide = 6.4 * (1 - .35 * t)
        for b, c in enumerate(bands):
            o = (b - 3) * wide; px, py = (x - math.sin(slope) * o) * k, (y + math.cos(slope) * o) * k
            r = wide * .62 * k; d.ellipse((px - r, py - r, px + r, py + r), fill=c)
    def quad(a, b, w0, w1, c):  # a bar from a to b
        dx, dy = b[0] - a[0], b[1] - a[1]; n = math.hypot(dx, dy); ux, uy = -dy / n, dx / n
        d.polygon([((a[0] + ux * w0) * k, (a[1] + uy * w0) * k), ((b[0] + ux * w1) * k, (b[1] + uy * w1) * k),
                   ((b[0] - ux * w1) * k, (b[1] - uy * w1) * k), ((a[0] - ux * w0) * k, (a[1] - uy * w0) * k)], fill=c)
    quad((62, 138), (74, 98), 25, 23, (235, 205, 150)); quad((74, 98), (81, 74), 24, 24, (190, 195, 205))
    quad((81, 74), (101, 14), 15, 8, (200, 120, 55))
    return im.resize((T, T), Image.LANCZOS)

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
    brush(),                                                 # Draw 3D
]
sheet = Image.new('RGB', (5 * T, 2 * T), NIGHT)
for i, t in enumerate(tiles): sheet.paste(t.convert('RGB'), (i % 5 * T, i // 5 * T))
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'game_icons.jpg')
sheet.save(out, quality=82, optimize=True); print(out, os.path.getsize(out))
