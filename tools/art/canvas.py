"""Reads the original's cells, holds a painting, and writes it as cells.

A Canvas is a thing put together from cells of 8 x 8. `o` has the original's
pixels, True for a set bit, and `p` the finished indexes. Everything that is not
painted is CLEAR. x goes right and y down, and the light comes from the upper left.
"""
import json
import os
import sys

from PIL import Image

import palette
from palette import CLEAR, FIRST, ROOT

sys.path.insert(1, os.path.join(ROOT, 'tools', 'map'))
from orig import MEM  # noqa: E402

BIRD = ((0, 0), (1, 0), (2, 0), (1, 1))
SQUARE = ((0, 0), (1, 0), (0, 1), (1, 1))
CELL = ((0, 0),)


def table():
    with open(os.path.join(ROOT, 'gfx', 'pictures.json')) as f:
        return {p['id']: p for p in json.load(f)['pictures']}


TABLE = table()


def bits(address):
    """A cell of the original: 8 rows of 8, True for a set bit."""
    return [[bool(MEM[address + y] >> (7 - x) & 1) for x in range(8)] for y in range(8)]


class Canvas:
    def __init__(self, places, name='sprites', sources=None):
        """`places` are the cells in columns and rows, `sources` their addresses."""
        self.places, self.ramps, self.set = places, FIRST[name], name
        self.w = 8 * (1 + max(c for c, _ in places))
        self.h = 8 * (1 + max(r for _, r in places))
        self.o = [[False] * self.w for _ in range(self.h)]
        self.p = [[CLEAR] * self.w for _ in range(self.h)]
        for (c, r), a in zip(places, sources or []):
            for y, row in enumerate(bits(a)):
                self.o[8 * r + y][8 * c:8 * c + 8] = row

    @classmethod
    def of(cls, id_, places):
        t = TABLE[id_]
        first = int(t['address'], 16)
        if len(places) != t.get('count', 1):
            raise SystemExit('%s has not %d cells' % (id_, len(places)))
        return cls(places, t['sets'][0], [first + 8 * n for n in range(len(places))])

    def ink(self, x, y):
        return 0 <= x < self.w and 0 <= y < self.h and self.o[y][x]

    def points(self):
        return [(x, y) for y in range(self.h) for x in range(self.w) if self.o[y][x]]

    def run(self, x, y, dx, dy):
        """How many set pixels are next to this one in a direction."""
        n = 0
        while self.ink(x + (n + 1) * dx, y + (n + 1) * dy):
            n += 1
        return n

    def put(self, x, y, ramp, step):
        self.p[y][x] = self.ramps[ramp] + max(0, min(7, int(step)))

    def cell(self, c, r):
        return [row[8 * c:8 * c + 8] for row in self.p[8 * r:8 * r + 8]]

    def save(self, id_):
        save(id_, [self.cell(c, r) for c, r in self.places], self.set)


def save(id_, cells, name):
    """The cells one under the other, as an 8-bit palette PNG."""
    path = os.path.join(ROOT, 'art', id_ + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (8, 8 * len(cells)))
    im.putpalette(palette.rgb(name))
    im.putdata([v for cell in cells for row in cell for v in row])
    im.save(path, transparency=CLEAR)


def load(id_, places):
    """A finished picture put together, as an RGB image on black, and the original beside it in white."""
    im = Image.open(os.path.join(ROOT, 'art', id_ + '.png'))
    colours, data = im.getpalette(), list(im.getdata())
    first = int(TABLE[id_]['address'], 16)
    size = (8 * (1 + max(c for c, _ in places)), 8 * (1 + max(r for _, r in places)))
    new, old = Image.new('RGB', size), Image.new('RGB', size)
    for n, (c, r) in enumerate(places):
        cell = bits(first + 8 * n)
        for y in range(8):
            for x in range(8):
                v = data[64 * n + 8 * y + x]
                if v != CLEAR:
                    new.putpixel((8 * c + x, 8 * r + y), tuple(colours[3 * v:3 * v + 3]))
                if cell[y][x]:
                    old.putpixel((8 * c + x, 8 * r + y), (215, 215, 215))
    return new, old
