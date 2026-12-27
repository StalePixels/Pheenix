#!/usr/bin/env python3
"""Paints the font, the title, a life and the pilot. The palette is `common`."""
import math

from canvas import CELL, SQUARE, Canvas
from palette import CLEAR

# A letter has the opposite bits of CLEAR, so its mask is the same byte all over.
INK = CLEAR ^ 0xFF


def font():
    c = Canvas.of('font/chars', tuple((0, n) for n in range(74)))
    for x, y in c.points():
        c.p[y][x] = INK
    c.save('font/chars')


def life():
    c = Canvas.of('ship/life', CELL)
    for x, y in c.points():
        if x in (0, 6):
            c.put(x, y, 'hull', 5 if x == 0 else 4)
        elif y == 7 or y == 6 and x == 3:
            c.put(x, y, 'hot', 6 if x == 3 else 4)
        else:
            c.put(x, y, 'gold', (7, 6, 5, 4)[max(0, min(3, x - 2))])
    c.put(3, 3, 'dome', 6)
    c.put(3, 4, 'dome', 5)
    c.save('ship/life')


def bird():
    """The bird of the title: green feathers, a gold beak and gold feet."""
    c = Canvas.of('title/bird', SQUARE)
    for x, y in c.points():
        if y > 12:
            c.put(x, y, 'gold', 5 if x < 8 else 4)
        elif x > 12 and y < 4:
            c.put(x, y, 'gold', 6 if y < 3 else 5)
        elif x > 8 and y < 7:
            c.put(x, y, 'skin', 6 - (x > 11) - (y > 4))
        else:
            u, v = (x - 6.5) / 7, (y - 8) / 5.5
            light = -.5 * u - .6 * v + .6 * math.sqrt(max(0, 1 - u * u - v * v))
            c.put(x, y, 'skin', round(3.2 + 3 * light))
    # The lines of the wing.
    for y in range(7, 12):
        for x in range(1, 15):
            if not c.ink(x, y) and all(any(c.ink(x + n * dx, y + n * dy) for n in range(1, 5))
                                       for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                c.put(x, y, 'skin', 1)
    c.save('title/bird')


def title():
    """The brick is in the ramp of the yellow text, so the program can move it to another ramp."""
    c = Canvas.of('title/brick', CELL)
    first = c.ramps['YELLOW']
    for y in range(8):
        for x in range(8):
            ring = min(x, y, 7 - x, 7 - y)
            light = x + y < 7 or x + y == 7 and x > y
            if c.ink(x, y):
                step = (1 if light else 5) if ring == 0 else (3 if light else 4)
            else:
                step = 7
            c.p[y][x] = first + step
    c.save('title/brick')
    c = Canvas.of('title/star', CELL)
    for x, y in c.points():
        c.put(x, y, 'star', 7 - 1.5 * math.hypot(x - 3, y - 3))
    c.save('title/star')


def pilot():
    """A green head over a red suit."""
    for name in ('pilot1', 'pilot2'):
        c = Canvas.of('boss/' + name, SQUARE)
        for x, y in c.points():
            if y < 8:
                u, v = (x - 7.5) / 5.5, (y - 4) / 4.2
                light = -.5 * u - .6 * v + .6 * math.sqrt(max(0, 1 - u * u - v * v))
                c.put(x, y, 'skin', round(3.4 + 3 * light))
            else:
                step = 5 - (x > 7) - (not c.ink(x + 1, y)) + (not c.ink(x - 1, y))
                c.put(x, y, 'hull', step - (y > 12))
        # The holes of the face are the eyes, which glow.
        for y in (3, 4):
            for x in (5, 6, 10, 11):
                if not c.ink(x, y):
                    c.put(x, y, 'hot', 7 if y == 3 else 4)
        c.save('boss/' + name)


def main():
    font()
    life()
    bird()
    title()
    pilot()


if __name__ == '__main__':
    main()
