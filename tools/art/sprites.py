#!/usr/bin/env python3
"""Paints what moves: birds, ship, bombs, bursts. The palette is `sprites`."""
import math

from canvas import BIRD, CELL, MEM, SQUARE, Canvas

# The ramps of each set of birds: wing, body, belly.
BIRDS = {
    'bird': ('gold', 'pink', 'pink'),
    'bird1': ('pink', 'green', 'green'),
    'bird2': ('blue', 'blue', 'cyan'),
    'bird3': ('violet', 'violet', 'pink'),
}


def wing(c, x, y, ramp, side):
    """Light along the front edge at the top, dark at the back, and feathers in the back half."""
    up, down = c.run(x, y, 0, -1), c.run(x, y, 0, 1)
    step = 6 - min(up, 3)
    if up and not down:
        step = 2
    elif up > 1 and abs(x - 11.5) % 3 < 1:
        step -= 1
    c.put(x, y, ramp, step - side)


def small(set_, name):
    c = Canvas.of('%s/%s' % (set_, name), BIRD)
    ramp, body, belly = BIRDS[set_]
    for x, y in c.points():
        if y >= 8:
            c.put(x, y, 'beak', 5 if y == 8 else 4)
        elif 9 <= x <= 14 and y >= 2:
            trunk(c, x, y, body, belly, 4.5)
        elif y < 2 and 9 <= x <= 14:
            c.put(x, y, body, 6 if y == 0 else 5)
        else:
            wing(c, x, y, ramp, x > 12)
    for x in (10, 13):
        c.put(x, 3, 'grey', 7)
    for x in (11, 12):
        c.put(x, 4, 'beak', 5)
    c.save('%s/%s' % (set_, name))


def trunk(c, x, y, body, belly, middle):
    """The round trunk: light at the upper left, dark along the lower right."""
    u, v = (x - 11.5) / 3.4, (y - middle) / 4
    light = -.5 * u - .5 * v + .8 * math.sqrt(max(0, 1 - u * u - v * v))
    ramp = belly if belly != body and abs(x - 11.5) < 2 and y > middle - 1 else body
    c.put(x, y, ramp, round(3 + 3.4 * light))


def egg(c, points, ramp):
    for x, y in points:
        u, v = (x - 12.5) / 5.4, (y - 4) / 3.9
        light = -.55 * u - .6 * v + .6 * math.sqrt(max(0, 1 - u * u - v * v))
        c.put(x, y, ramp, round(2.6 + 4 * light))


def large(set_, name):
    c = Canvas.of('%s/%s' % (set_, name), BIRD)
    ramp, body, belly = BIRDS[set_]
    if name.startswith('egg'):
        egg(c, c.points(), ramp)
        for x, y in ((14, 3), (11, 5), (15, 5)) if ramp == 'blue' else ((13, 2), (10, 4), (14, 5)):
            if c.ink(x, y):
                c.put(x, y, belly, 5)
        c.save('%s/%s' % (set_, name))
        return
    for x, y in c.points():
        if y >= 8:
            c.put(x, y, 'beak', 3 if y > 10 and not c.ink(x, y - 1) else 5 if x < 12 else 4)
        elif 8 <= x <= 15 and (name == 'hatch' or abs(x - 11.5) < 4 - (y in (3, 4))):
            trunk(c, x, y, body, belly, 4)
        elif name == 'hatch':
            u = (x - (4.5 if x < 12 else 19.5)) / 3.5
            c.put(x, y, ramp, 5 - round(1.2 * u + (y - 4) * .5))
        else:
            wing(c, x, y, ramp, x > 12)
    # The holes of the head: two eyes, and the beak between and under them.
    for x in (10, 13):
        c.put(x, 1, 'grey', 7)
    for x in (11, 12):
        c.put(x, 2, 'beak', 6 if x == 11 else 5)
    c.save('%s/%s' % (set_, name))


def ship():
    c = Canvas.of('ship/ship', SQUARE)
    for x, y in c.points():
        off = x - 7.5
        if y >= 12 and abs(off) < 4 and c.ink(x, y):
            c.put(x, y, 'hot', 6 - (y - 12) - (abs(off) > 2))
        elif abs(off) > 5:
            c.put(x, y, 'red', 5 if off < 0 else 4)
        elif abs(off) < 2.6 and y < 11:
            c.put(x, y, 'gold', 7 - round((off + 2.5) * .9))
        else:
            c.put(x, y, 'gold', (5 if off < 0 else 3) - (y > 10))
    for x, y, step in ((7, 5, 7), (7, 6, 6), (7, 7, 5), (7, 8, 4)):
        c.put(x, y, 'cyan', step)
    c.save('ship/ship')


def bombs():
    for n in range(4):
        c = Canvas.of('bomb/b%d' % n, CELL)
        for x, y in c.points():
            if n < 3:
                edge = (not c.ink(x, y - 1)) - (not c.ink(x, y + 1))
                c.put(x, y, 'hot', 5 + edge - (not c.ink(x + 1, y)))
            else:
                c.put(x, y, 'cyan', 7 - (y > 3) - (x > 3))
        c.save('bomb/b%d' % n)


def bursts():
    for name, cx in (('left', 14.5), ('right', .5)):
        c = Canvas.of('burst/' + name, SQUARE)
        for x, y in c.points():
            d = math.hypot(x - cx, (y - 7) * 1.1)
            c.put(x, y, 'hot', 7.6 - d * .5)
        c.save('burst/' + name)
    for n in range(3):
        c = Canvas.of('burst/ship%d' % n, CELL)
        for x, y in c.points():
            c.put(x, y, 'hot', 7 - 1.3 * math.hypot(x - 4, y - 3.5))
        c.save('burst/ship%d' % n)
    # The burst of a small bird: the text at 0x652F has three steps of three cells side by side.
    c = Canvas.of('burst/small', tuple((n, 0) for n in range(7)))
    for step in range(3):
        for column in range(3):
            n = MEM[0x652F + 3 * step + column] - 0x3A
            if not 0 <= n < 7:
                continue
            for y in range(8):
                for x in range(8):
                    if c.o[y][8 * n + x]:
                        d = math.hypot(8 * column + x - 11.5, 1.3 * (y - 3.5))
                        c.put(8 * n + x, y, 'hot', 7.4 - step * .8 - d * (.7, .4, .25)[step])
    c.save('burst/small')


def main():
    for set_ in BIRDS:
        for name in ('small1', 'small2') if set_ in ('bird', 'bird1') else ('egg1', 'egg2', 'hatch', 'large1', 'large2'):
            (small if name.startswith('small') else large)(set_, name)
    ship()
    bombs()
    bursts()


if __name__ == '__main__':
    main()
