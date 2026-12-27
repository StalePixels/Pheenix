#!/usr/bin/env python3
"""The palettes: named ramps of 8 colours, from dark to light.

A colour is three digits, the levels 0 to 7 of red, green and blue. A ramp has
8 indexes in a row, so `index + 1` is one step lighter. `common` is for Layer 2,
`sprites` for the hardware sprites. Run as a program, it writes src/game/ramps.h.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CLEAR = 227

COMMON = [
    ('grey', '000 111 222 333 444 555 666 777'),
    ('steel', '001 112 223 334 445 556 667 777'),
    ('hull', '200 300 400 500 600 610 721 743'),
    ('plate', '102 203 304 405 516 627 737 757'),
    ('dome', '011 012 023 034 145 256 367 677'),
    ('gold', '110 210 320 430 540 650 761 775'),
    ('belt', '001 002 003 014 025 136 357 577'),
    ('hot', '200 400 500 610 720 740 762 775'),
    ('skin', '010 020 030 141 252 363 474 676'),
    ('star', '112 223 334 445 556 667 677 777'),
]
# Text: one colour for each row of a letter, from the top.
TEXT = [
    ('WHITE', '777 777 777 667 667 556 445 334'),
    ('YELLOW', '777 776 775 773 762 751 640 530'),
    ('RED', '754 743 732 721 710 610 500 400'),
    ('GREEN', '676 575 474 363 262 151 040 030'),
    ('CYAN', '777 677 577 377 267 157 056 045'),
    ('BLUE', '677 567 467 357 247 136 025 014'),
    ('MAGENTA', '767 757 747 737 627 516 405 304'),
]
SPRITES = [
    ('grey', '000 111 222 333 444 555 666 777'),
    ('gold', '210 310 420 530 640 750 771 775'),
    ('pink', '202 303 404 505 515 626 737 757'),
    ('green', '010 020 030 040 150 261 473 675'),
    ('blue', '002 003 004 015 026 137 357 577'),
    ('violet', '202 303 304 405 505 615 737 767'),
    ('hot', '200 400 500 610 720 740 762 776'),
    ('cyan', '011 012 023 034 145 256 367 677'),
    ('red', '100 200 300 400 500 611 732 755'),
    ('beak', '210 310 420 530 640 751 763 775'),
]
SPRITE_TEXT = [t for name in ('YELLOW', 'WHITE', 'CYAN') for t in TEXT if t[0] == name]
SINGLE = [('SHOT', '776'), ('BARRIER_LIGHT', '577'), ('BARRIER_DARK', '025')]
TEXT_FIRST, SINGLE_FIRST = 168, 224


def table(ramps, text):
    """256 colours, and the first index of each ramp."""
    colours, first = [(0, 0, 0)] * 256, {}
    if 8 * len(ramps) > TEXT_FIRST:
        raise SystemExit('too many ramps')
    for start, some in ((0, ramps), (TEXT_FIRST, text)):
        for n, (name, steps) in enumerate(some):
            steps = steps.split()
            if len(steps) != 8:
                raise SystemExit(name + ' has not 8 steps')
            first[name] = start + 8 * n
            for i, c in enumerate(steps):
                colours[first[name] + i] = colour(c)
    colours[CLEAR] = (7, 0, 7)
    return colours, first


def colour(text):
    c = tuple(int(d) for d in text)
    if c[0] == 7 and c[1] == 0 and c[2] > 5:
        raise SystemExit(text + ' is the colour that Layer 2 hides')
    return c


SETS, FIRST = {}, {}
SETS['common'], FIRST['common'] = table(COMMON, TEXT)
SETS['sprites'], FIRST['sprites'] = table(SPRITES, SPRITE_TEXT)
for n, (_, c) in enumerate(SINGLE):
    SETS['sprites'][SINGLE_FIRST + n] = colour(c)


def rgb(name):
    """The palette of a set as 768 bytes for a PNG."""
    return bytes(round(v * 255 / 7) for c in SETS[name] for v in c)


if __name__ == '__main__':
    os.makedirs(os.path.join(ROOT, 'src', 'game'), exist_ok=True)
    with open(os.path.join(ROOT, 'src', 'game', 'ramps.h'), 'w') as f:
        f.write('/* Indexes of the palettes. tools/art/palette.py writes this file.\n'
                ' * A ramp is the first of 8 indexes in a row, one for each row of a letter\n'
                ' * from the top. RAMP_ is in the palette `common`, SPRITE_ in `sprites`. */\n'
                '#ifndef RAMPS_H\n#define RAMPS_H\n\n')
        for name, _ in TEXT:
            f.write('#define RAMP_%s %d\n' % (name, FIRST['common'][name]))
        f.write('\n')
        for name, _ in SPRITE_TEXT:
            f.write('#define SPRITE_RAMP_%s %d\n' % (name, FIRST['sprites'][name]))
        f.write('\n')
        for n, (name, _) in enumerate(SINGLE):
            f.write('#define SPRITE_%s %d\n' % (name, SINGLE_FIRST + n))
        f.write('\n#endif\n')
