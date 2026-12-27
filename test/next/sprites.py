#!/usr/bin/env python3
"""Reads the sprites of every picture out of the Next and compares them with the state.

usage: sprites.py [CASE ...]    names of test/rules/rules.py, and `busy`

Every thing of the state must have its sprites, with its own pattern, in the
order ship, shots, bombs, bursts, birds, at its place or on the way to it. The
patterns must be the finished pictures in art/. `busy` has 15 birds, four bursts
and the pieces of the ship at once, which is more than the rules give.
"""
import os
import sys
from concurrent.futures import ThreadPoolExecutor

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import next as on_next  # noqa: E402
import rules  # noqa: E402

CASES = {
    'busy': (2, 700, '0:F 1:F 3:-', ' '.join(
        ['250:66f0=9'] + ['%d:%x=%x' % (p, a, v) for p in range(400, 460, 4) for a, v in
                          [(0x66D5 + 3 * i + k, x) for i in range(4) for k, x in enumerate((3, 0x44 + 6 * i, 0x59))]])),
}
CELL = 0x5800


class Sprites:
    def __init__(self, text):
        raw = bytes.fromhex(text.rstrip('-'))
        self.list = [(raw[i] + 256 * (raw[i + 2] & 1) - 32, raw[i + 1] - 32, raw[i + 3] & 63) for i in range(0, len(raw), 4)]

    def take(self, what, pattern, x=None, y=None, near=0):
        if not self.list:
            return '%s has no sprite' % what
        s = self.list.pop(0)
        if s[2] != pattern:
            return '%s has pattern %d, not %d' % (what, s[2], pattern)
        if x is not None and (abs(s[0] - x) > near or abs(s[1] - y) > near):
            return '%s is at %d,%d, not %d,%d' % (what, s[0], s[1], x, y)
        self.last = s
        return None


def check(w):
    birds, v, looks, rings = (bytes.fromhex(x) for x in w[1:5])
    s, between, bad = Sprites(w[5]), int(w[6]), []
    g = lambda a: v[a - 0x667D]  # noqa: E731
    word = lambda a: g(a) | g(a + 1) << 8  # noqa: E731
    add = lambda r: bad.append(r) if r else None  # noqa: E731
    wave, phase = g(0x66F1), g(0x6695)
    column = g(0x66ED) & 31
    if not g(0x66A4):
        x = 8 * (column + 1) - g(0x66A6)
        if g(0x6693) and g(0x6694) & 4:
            add(s.take('barrier', 35, x - 8, 176))
            add(s.take('barrier', 36, x + 8, 176))
        add(s.take('ship', 10, x, 176))
    else:
        for r in range(8):
            for k in range(5):
                n = rings[5 * r + k]
                if n:
                    dx, dy = ((-r, 0), (r, 0), (0, -r), (2 - r, 2 - r), (r - 2, 2 - r))[k]
                    add(s.take('piece', 16 + n, 8 * (column + 1 + dx), 8 * (23 + dy)))
    shots = 1 if wave == 0 else 4
    for i in range(shots):
        a = word(0x6697 + 2 * i)
        if a >> 8:
            bit = g(0x669E + shots - i)
            y = ((a >> 8 & 0x18) | (a >> 5 & 7)) * 8 + (a >> 8 & 4) + between
            add(s.take('shot', 34, 8 * (a & 31) + 7 - bit.bit_length() + 1, y))
    for i in range(6):
        a = word(0x66A7 + 3 * i)
        if a >> 8:
            add(s.take('bomb', 11 + g(0x66A9 + 3 * i) // 8, 8 * (a & 31), 8 * (a - CELL >> 5), 9))
    if wave == 4:
        for i in range(3):
            a = word(0x66BC + 2 * i)
            if a >> 8:
                add(s.take('boss bomb', 11 + i, 8 * (a & 31), 8 * (a - CELL >> 5), 9))
    for i in range(6):
        step = g(0x66D5 + 3 * i)
        if not step:
            continue
        step = max(step - 1, 1)
        a = word(0x66D6 + 3 * i)
        x, y = a & 31, a - CELL >> 5
        if not wave & 2:
            if y < 22:
                n = 20 + (0 if step < 4 else 2 if step < 7 else 4)
                add(s.take('burst', n, 8 * x, 8 * y))
                add(s.take('burst', n + 1, 8 * x + 16, 8 * y))
            continue
        more = 0 if phase & 1 else 4
        if step < 16 and step <= x:
            add(s.take('left half', 15, 8 * (x - step) - more, 8 * y))
        if step < 16 and x + 1 + step < 31:
            add(s.take('right half', 16, 8 * (x + 1 + step) + more, 8 * y))
        if step >= 2 and y < 22:
            n = s.list[0][2] if s.list else 0
            if n not in (26, 28, 30, 32):
                bad.append('points have pattern %d' % n)
            add(s.take('points', n, 8 * x, 8 * y))
            add(s.take('points', n + 1, 8 * x + 16, 8 * y))
    for i in range(15):
        a = birds[2 * i] | birds[2 * i + 1] << 8
        if a >> 8 and looks[i] != 255:
            x, y = 8 * (a & 31), ((a >> 8 & 0x18) | (a >> 5 & 7)) * 8
            r = s.take('bird %d' % i, 2 * looks[i], x, y, 16)
            add(r)
            if not r:
                bx, by, _ = s.last
                add(s.take('bird %d' % i, 2 * looks[i] + 1, bx + 16, by))
    if s.list:
        bad.append('%d sprites too many' % len(s.list))
    return bad, len(bytes.fromhex(w[5].rstrip('-'))) // 4


def picture(name):
    im = Image.open(os.path.join(rules.ROOT, 'art', name + '.png'))
    return [bytes(im.crop((0, y, 8, y + 8)).tobytes()) for y in range(0, im.height, 8)]


def pattern(cells):
    """cells: the four quarters, None for an empty one."""
    e = bytes([227]) * 64
    a, b, c, d = (x or e for x in cells)
    return b''.join(a[8 * r:8 * r + 8] + b[8 * r:8 * r + 8] for r in range(8)) + b''.join(c[8 * r:8 * r + 8] + d[8 * r:8 * r + 8] for r in range(8))


def patterns(ram, wave):
    want = {}

    def wide(n, p, first=0, tail=None):
        want[n] = pattern((p[first], p[first + 1], None, p[tail] if tail else None))
        want[n + 1] = pattern((p[first + 2], None, None, None))
    if wave & 2:
        for n, name in enumerate(('large1', 'large2', 'egg1', 'egg2', 'hatch')):
            wide(2 * n, picture('bird%d/%s' % (wave, name)), 0, 3)
    else:
        for n in (0, 1):
            wide(2 * n, picture('bird%s/small%d' % ('1' if wave == 1 else '', n + 1)), 0, 3)
    want[10] = pattern(picture('ship/ship'))
    for n in range(4):
        want[11 + n] = pattern((picture('bomb/b%d' % n)[0], None, None, None))
    want[15], want[16] = pattern(picture('burst/left')), pattern(picture('burst/right'))
    for n in range(3):
        want[17 + n] = pattern((picture('burst/ship%d' % n)[0], None, None, None))
    p = picture('burst/small')
    want[20] = pattern((None, p[0], None, None))
    wide(22, p, 1)
    wide(24, p, 4)
    return [n for n in want if ram[256 * n:256 * n + 256] != want[n]]


def one(name):
    level, passes, keys, pokes = (CASES.get(name) or rules.CASES[name])[:4]
    path = os.path.join(on_next.OUT, name + '.sprites')
    on_next.run('sprites-' + name, 300, dict(PHEENIX_LOG=path + '.log', PHEENIX_LEVEL=str(level), PHEENIX_PASSES=str(passes),
                                             PHEENIX_KEYS=keys if keys.startswith('0:F ') else '0:F 1:' + (keys[2:] or '-'), PHEENIX_POKES=pokes, PHEENIX_SPRITES=path))
    lines = open(path).read().splitlines()
    ram = bytes.fromhex(lines.pop()[2:])
    most, wave = 0, 0
    # no sprite is on in the pictures between the play
    empty = [x.split() for x in lines if x[0] == 'X']
    lines = [x for x in lines if x[0] != 'X']
    wrong = ['pass %s: %s sprites, and nobody plays' % (x[1], x[2]) for x in empty if x[2] != '0']
    for x in lines:
        w = x.split()
        # the first passes of a case that goes to another wave have two waves in them
        if int(w[0]) < 5:
            continue
        bad, n = check(w)
        most = max(most, n)
        wave = bytes.fromhex(w[2])[0x66F1 - 0x667D]
        if bad:
            wrong.append('pass %s: %s' % (w[0], '; '.join(bad[:3])))
    other = patterns(ram, wave)
    os.remove(path)
    text = '%-12s %d pictures, at most %d sprites, and %d without play, %d wrong' % (name, len(lines), most, len(empty), len(wrong))
    for x in wrong[:4]:
        text += '\n   ' + x
    if other:
        text += '\n   patterns that are not the pictures: %s' % other
    return not wrong and not other, text


if __name__ == '__main__':
    rules.build()
    good = True
    with ThreadPoolExecutor(5) as pool:
        for ok, text in pool.map(one, sys.argv[1:] or ['busy', 'wave0', 'wave2', 'wave3', 'wave4', 'pilot']):
            print(text, flush=True)
            good &= ok
    sys.exit(not good)
