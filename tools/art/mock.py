#!/usr/bin/env python3
"""Puts the finished pictures in scenes, in build/art/: each wave, the mothership with damage, and the title.

The places are those of the original where a table gives them. The scenes are to
look at, and the program does not use them.
"""
import os

from PIL import Image

import boss
from canvas import BIRD, CELL, MEM, SQUARE, load
from palette import CLEAR, FIRST, ROOT, SETS

OUT = os.path.join(ROOT, 'build', 'art')
SCALE = 4


def colour(set_, index):
    return tuple(round(v * 255 / 7) for v in SETS[set_][index])


class Scene:
    def __init__(self):
        self.im = Image.new('RGB', (256, 192))

    def put(self, id_, places, x, y):
        new, _ = load(id_, places)
        for v in range(new.height):
            for u in range(new.width):
                c = new.getpixel((u, v))
                if c != (0, 0, 0) and 0 <= x + u < 256 and 0 <= y + v < 192:
                    self.im.putpixel((x + u, y + v), c)

    def text(self, words, x, y, ramp, set_='common', prefix=''):
        for n, letter in enumerate(words):
            for v in range(8):
                for u in range(8):
                    if letter != ' ' and MEM[0x6153 + 8 * ord(letter) + v] >> (7 - u) & 1:
                        self.im.putpixel((x + 8 * n + u, y + v), colour(set_, FIRST[set_][ramp] + v))

    def panel(self):
        self.text('000450', 8, 0, 'WHITE')
        self.text('L1', 88, 0, 'CYAN')
        self.text('005000', 200, 0, 'YELLOW')
        for n in range(5):
            self.put('ship/life', CELL, 112 + 16 * n, 0)

    def ship(self, x, shots=()):
        self.put('ship/ship', SQUARE, x, 176)
        for u, v in shots:
            for n in range(4):
                self.im.putpixel((u, v + n), colour('sprites', 224))

    def barrier(self, x, light):
        c = colour('sprites', 225 if light else 226)
        for v in range(178, 192):
            for u in (x - 2, x + 16):
                self.im.putpixel((u, v), c)

    def cell(self, pixels, col, row):
        for y in range(8):
            for x in range(8):
                if pixels[y][x] != CLEAR:
                    self.im.putpixel((8 * (boss.COLUMN + col) + x, 8 * (boss.ROW + row) + y), colour('common', pixels[y][x]))

    def save(self, name):
        self.im.resize((256 * SCALE, 192 * SCALE), Image.NEAREST).save(os.path.join(OUT, name + '.png'))


def starts(address, count):
    for n in range(count):
        a = MEM[address + 2 * n] | (MEM[address + 2 * n + 1] & 0x7F) << 8
        yield 8 * (a & 31), 8 * (a >> 8 & 0x18 | a >> 5 & 7)


def birds(s, set_, address, count, names):
    for n, (x, y) in enumerate(starts(address, count)):
        s.put('%s/%s' % (set_, names[n % len(names)]), BIRD, x, y)


def mothership(s, hits):
    """`hits` are (column, row, times) of cells of the ship."""
    grid = [[None if v == boss.NONE else v for v in row] for row in boss.TABLES['whole']]
    for col, row, times in hits:
        if row == boss.BELT:
            grid[row][col] = boss.TABLES['belt'] if times == 1 else None
        elif times == 1 and boss.TABLES['hit'][row - boss.HULL][col] != boss.NONE:
            grid[row][col] = boss.TABLES['hit'][row - boss.HULL][col]
        else:
            grid[row][col] = None
    for row in range(boss.ROWS):
        for col in range(boss.COLUMNS):
            if grid[row][col] is not None:
                s.cell(boss.TABLES['cells'][grid[row][col]], col, row)
    for col, row, times in hits:
        above = row - 1
        if times == 2 and above >= boss.HULL and grid[above][col] == boss.TABLES['whole'][above][col] and \
                boss.TABLES['hit'][above - boss.HULL][col] != boss.NONE:
            s.cell(boss.TABLES['cells'][boss.TABLES['notch']], col, above)
    s.put('boss/pilot1', SQUARE, 120, 56)


def main():
    boss.main()
    s = Scene()
    s.panel()
    birds(s, 'bird', 0x65FB, 15, ('small1', 'small2'))
    s.put('bomb/b3', CELL, 96, 120)
    s.put('bomb/b3', CELL, 176, 140)
    s.ship(120, [(127, 150)])
    s.text('80', 48, 140, 'YELLOW', 'sprites')
    s.save('mock-wave0')
    s = Scene()
    s.panel()
    birds(s, 'bird1', 0x6619, 15, ('small2', 'small1'))
    s.put('bomb/b3', CELL, 150, 130)
    s.ship(60, [(67, 150), (67, 110)])
    s.barrier(60, True)
    s.save('mock-wave1')
    for wave, set_ in ((2, 'bird2'), (3, 'bird3')):
        s = Scene()
        s.panel()
        for n, name in enumerate(('egg1', 'egg2', 'hatch', 'large1', 'large2', 'large1', 'egg1', 'large2')):
            s.put('%s/%s' % (set_, name), BIRD, (24, 72, 120, 168, 200, 40, 104, 150)[n], (24, 24, 24, 24, 64, 72, 72, 104)[n])
        s.put('burst/left', SQUARE, 56, 120)
        s.text('150', 76, 124, 'CYAN', 'sprites')
        s.put('burst/right', SQUARE, 104, 120)
        for n in range(3):
            s.put('bomb/b%d' % n, CELL, 150 + 20 * n, 140)
        s.ship(120, [(127, 160)])
        s.save('mock-wave%d' % wave)
    for name, hits in (('mock-wave4', ()), ('mock-wave4-damage', (
            (5, 9, 2), (5, 8, 1), (7, 9, 2), (7, 8, 2), (7, 7, 1), (8, 9, 2), (8, 8, 2), (8, 7, 2), (8, 6, 2), (8, 5, 1),
            (9, 9, 2), (9, 8, 2), (9, 7, 2), (9, 6, 2), (9, 5, 2), (12, 9, 2), (12, 8, 1), (13, 8, 2), (3, 7, 1), (2, 7, 1),
            (15, 7, 1), (16, 6, 1)))):
        s = Scene()
        s.panel()
        mothership(s, hits)
        for n, (x, y) in enumerate(starts(0x6647, 8)):
            s.put('bird/small%d' % (1 + n % 2), BIRD, x, y)
        s.put('bomb/b0', CELL, 120, 130)
        s.ship(140, [(147, 160)])
        s.save(name)
    s = Scene()
    s.put('title/bird', SQUARE, 120, 16)
    s.text('PRESENTS', 96, 56, 'MAGENTA')
    for n in range(0x51):
        a = MEM[0x658A + n]
        s.put('title/brick', CELL, 8 * (a & 31), 64 + 8 * (a >> 5))
    for x, y in ((24, 20), (210, 40), (60, 160), (190, 180), (230, 140)):
        s.put('title/star', CELL, x, y)
    s.text('0123456789 ABCDEFGHI', 40, 144, 'RED')
    s.text('JKLMNOPQRSTUVWXYZ', 56, 160, 'GREEN')
    s.save('mock-title')


if __name__ == '__main__':
    main()
