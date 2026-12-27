#!/usr/bin/env python3
"""Makes a sheet of each group in build/art/: the original, and the finished picture under it, on black."""
import os

from PIL import Image

import boss
import canvas
from canvas import BIRD, CELL, SQUARE
from palette import CLEAR, ROOT, SETS

OUT = os.path.join(ROOT, 'build', 'art')
SHEETS = {
    'birds': ['%s/%s' % (s, n) for s in ('bird', 'bird1') for n in ('small1', 'small2')]
    + ['%s/%s' % (s, n) for s in ('bird2', 'bird3') for n in ('egg1', 'egg2', 'hatch', 'large1', 'large2')],
    'things': ['ship/ship', 'ship/life', 'bomb/b0', 'bomb/b1', 'bomb/b2', 'bomb/b3', 'burst/left', 'burst/right', 'burst/ship0',
               'burst/ship1', 'burst/ship2', 'burst/small', 'title/bird', 'title/brick', 'title/star', 'boss/pilot1', 'boss/pilot2'],
    'font': ['font/chars'],
}


def places(id_):
    n = canvas.TABLE[id_].get('count', 1)
    if id_.startswith('bird'):
        return BIRD
    if n == 4:
        return SQUARE
    return CELL if n == 1 else tuple((i % 16, i // 16) for i in range(n))


def sheet(name, scale=8, width=1160):
    out = Image.new('RGB', (width, 3000))
    x = y = tall = 8
    for id_ in SHEETS[name]:
        new, old = canvas.load(id_, places(id_))
        w, h = new.width * scale, new.height * scale
        if x + w > width:
            x, y, tall = 8, y + tall + 16, 0
        for n, im in enumerate((old, new)):
            out.paste(im.resize((w, h), Image.NEAREST), (x, y + n * (h + 8)))
        x += w + 16
        tall = max(tall, 2 * h + 8)
    os.makedirs(OUT, exist_ok=True)
    out.crop((0, 0, width, y + tall + 8)).save(os.path.join(OUT, name + '.png'))


def mothership(scale=6):
    """The mothership with the original's bits and colours, and the finished one under it."""
    c, seen = boss.paint(), Image.new('RGB', (8 * boss.COLUMNS, 16 * boss.ROWS + 8))
    for (col, row), (_, colour) in boss.CELLS.items():
        for y in range(8 * row, 8 * row + 8):
            for x in range(8 * col, 8 * col + 8):
                n = colour & 7 if c.ink(x, y) else colour >> 3 & 7
                seen.putpixel((x, y), tuple(215 * (n >> b & 1) for b in (1, 2, 0)))
                if c.p[y][x] != CLEAR:
                    rgb = tuple(round(v * 255 / 7) for v in SETS['common'][c.p[y][x]])
                    seen.putpixel((x, y + 8 * boss.ROWS + 8), rgb)
    seen.resize((seen.width * scale, seen.height * scale), Image.NEAREST).save(os.path.join(OUT, 'mothership.png'))


if __name__ == '__main__':
    for name in SHEETS:
        sheet(name)
    mothership()
