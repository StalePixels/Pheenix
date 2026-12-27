#!/usr/bin/env python3
"""Paints the mothership as one thing, then cuts it into cells.

The routine at 0x696A says which code and which colour each cell has. Cells
that come out the same share a picture. bosscells.json has the original's cell
of each picture for tools/map/pictures.py, and src/game/bosscells.h has the
tables for the program.
"""
import json
import math
import os

from canvas import MEM, Canvas, bits, save
from palette import CLEAR, FIRST, ROOT

FONT, BLANK, TORN = 0x6153, 0x6153 + 8 * 0x20, 0x6153 + 8 * 0x13
ROW, COLUMN, ROWS, COLUMNS = 4, 7, 10, 18
BELT, HULL = 9 - ROW, 10 - ROW
NONE = 255


def layout(at=0x696A):
    """{(column, row): [code, colour]} from the routine that draws the mothership."""
    cells, r = {}, dict.fromkeys('abcdehl', 0)

    def place(address):
        return (address & 31) - COLUMN, (address >> 5 & 31) - ROW

    def text():
        for n in range(r['b'] or 256):
            a = (r['d'] << 8 | r['e']) + n
            cells[(a & 31) - COLUMN, (a >> 8 & 0x18 | a >> 5 & 7) - ROW] = [MEM[(r['h'] << 8 | r['l']) + n], r['c']]
        r['e'] += r['b'] - 1
        hl = (r['h'] << 8 | r['l']) + r['b']
        r['h'], r['l'], r['b'] = hl >> 8, hl & 255, 0

    def fill(address, colour):
        cells.setdefault(place(address), [0x20, 0])[1] = colour

    pairs, singles = {0x21: 'hl', 0x11: 'de', 0x01: 'bc'}, {0x1E: 'e', 0x06: 'b', 0x0E: 'c', 0x3E: 'a', 0x2E: 'l'}
    while MEM[at] != 0xC9:
        op, low, high = MEM[at], MEM[at + 1], MEM[at + 2]
        if op in pairs:
            r[pairs[op][0]], r[pairs[op][1]] = high, low
            at += 3
        elif op in singles:
            r[singles[op]] = low
            at += 2
        elif op in (0x04, 0x1C):
            r['b' if op == 0x04 else 'e'] += 1
            at += 1
        elif op == 0xCD:
            text()
            at += 3
        elif op == 0x22:
            fill(high << 8 | low, r['l'])
            fill((high << 8 | low) + 1, r['h'])
            at += 3
        elif op == 0x77:
            start = r['h'] << 8 | r['l']
        elif op == 0xED:
            for n in range(r['c'] + 1):
                fill(start + n, r['a'])
            r['b'] = r['c'] = 0
            at += 2
        else:
            raise SystemExit('0x%04X: unknown code %02X' % (at, op))
        if op == 0x77:
            at += 1
    return cells


CELLS = layout()
TABLES = {}
FINS = (0x19, 0x1E, 0x21, 0x28)
CX = 72                         # the middle of the ship


def address(code):
    return FONT + 8 * code


def seam(x, y, middle, high, wide, places):
    """True on the lines between the panels, which bend with the ship. A line has no gaps."""
    def at(k, row):
        return CX - .5 + k * wide * math.sqrt(max(0, 1 - ((row - middle) / high) ** 2))
    return any(min(at(k, y - .5), at(k, y + .5)) - .5 < x <= max(at(k, y - .5), at(k, y + .5)) + .5 for k in places)


def dome(c, x, y, code):
    v = (y - 40) / 25
    wide = 62 * math.sqrt(1 - v * v)
    u = (x - CX + .5) / 63
    if code in FINS and y % 8 < 6 and abs(x - CX + .5) > wide + .5:
        c.put(x, y, 'steel', 6 - (x > CX) - y % 8 // 2)
        return
    light = -.5 * u - .55 * v + .55 * math.sqrt(max(0, 1 - u * u - v * v))
    step = round(2.2 + 4 * light)
    if y == 31 or seam(x, y, 40, 25, 62, (-.76, -.4, .4, .76)):
        step -= 1
    if y == 39:
        step -= 1
    c.put(x, y, 'gold', max(2, step))


def glass(c, x, y):
    if y < 32:
        c.put(x, y, 'dome', 7 - (y - 24) - (x > CX))        # the two large panes
    else:
        c.put(x, y, 'dome', 6 - 2 * (y % 8 - 2) - (x & 1))  # a porthole


def hull_step(x, y):
    u, v = (x - CX + .5) / 73, (y - 47) / 35
    light = -.5 * u - .5 * v + .6 * math.sqrt(max(0, 1 - u * u - v * v))
    step = round(2.4 + 4.2 * light)
    lines = (-.86, -.62, -.36, -.12, .12, .36, .62, .86)
    if y == 63 or seam(x, y, 47, 35, 72, lines):
        step -= 1
    elif y == 48:
        step += 1                                           # the light under the belt
    return max(0, min(7, step))


def belt(c, x, y, ink):
    line, across = y % 8, x % 24
    if ink:
        c.put(x, y, 'gold', 7 - (line > 3))
        return
    step = (6, 5, 4, 3, 3, 3, 2, 1)[line]
    if across == 23:
        step -= 1
    elif line in (2, 5) and across in (10, 20):
        step += 2
    elif line in (1, 6) and across > 7:
        step -= line == 6
    c.put(x, y, 'belt', step)


def paint():
    places = tuple(sorted(CELLS, key=lambda q: (q[1], q[0])))
    c = Canvas(places, 'common', [address(CELLS[q][0]) for q in places])
    for col, row in places:
        code, colour = CELLS[col, row]
        front, paper = colour & 7, colour >> 3 & 7
        for y in range(8 * row, 8 * row + 8):
            for x in range(8 * col, 8 * col + 8):
                ink = c.o[y][x]
                shown = front if ink else paper
                if not shown or row in (3, 4) and front in (4, 2) and not paper:
                    continue                                # the dark behind, or the pilot
                if row < 2:
                    c.put(x, y, 'dome', 6 - (x > CX - 1) - c.ink(x, y - 1))
                elif row == BELT:
                    belt(c, x, y, ink)
                elif row > BELT:
                    c.put(x, y, 'hull', hull_step(x, y))
                elif shown == 6:
                    if row == 2 and CX - 1 <= x <= CX:
                        c.put(x, y, 'grey', 2)              # the shaft between the rails
                    else:
                        dome(c, x, y, code)
                elif shown == 1:
                    glass(c, x, y)
                else:
                    c.put(x, y, 'hull', 5 if x < CX else 3)
    return c


def torn(cell, ramp, first):
    """What is left of a cell after a hit: the top, with a hot edge."""
    shape, out = bits(TORN), [[CLEAR] * 8 for _ in range(8)]
    hot = FIRST['common']['hot']
    for y in range(8):
        for x in range(8):
            if shape[y][x]:
                edge = y == 7 or not shape[y + 1][x]
                out[y][x] = hot + (5 if y < 3 else 3) if edge else max(first, cell[y][x] - (ramp == 'hull'))
    return out


def notch():
    """The bite in the lower edge of a hull cell, over the cell that a shot opens."""
    shape, out = bits(TORN), [[CLEAR] * 8 for _ in range(8)]
    for n in range(3):
        for x in range(8):
            if shape[4 - n][x]:
                out[5 + n][x] = 0
    for y in range(4, 7):
        for x in range(8):
            if out[y][x] == CLEAR and out[y + 1][x] == 0:
                out[y][x] = FIRST['common']['hot'] + 2
    return out


class Pictures:
    """The different cells. The number of a cell is its place in the list."""

    def __init__(self):
        self.all = []

    def add(self, source, cell):
        if all(v == CLEAR for row in cell for v in row):
            return NONE
        if (source, cell) not in self.all:
            self.all.append((source, cell))
        return self.all.index((source, cell))


def rows(name, table, note):
    lines = ',\n'.join('    { %s }' % ', '.join('%3d' % v for v in row) for row in table)
    return '/* %s */\nstatic const uint8_t %s[%d][BOSS_COLUMNS] = {\n%s\n};\n\n' % (note, name, len(table), lines)


def main():
    c = paint()
    pictures = Pictures()
    whole = [[NONE] * COLUMNS for _ in range(ROWS)]
    hit = [[NONE] * COLUMNS for _ in range(3)]
    for (col, row), (code, _) in CELLS.items():
        if row != BELT:
            whole[row][col] = pictures.add(address(code), c.cell(col, row))
    belts = [pictures.add(address(CELLS[n, BELT][0]), c.cell(n, BELT)) for n in range(3)]
    whole[BELT] = [belts[n % 3] for n in range(COLUMNS)]
    first = FIRST['common']
    belt_hit = pictures.add(TORN, torn(c.cell(1, BELT), 'belt', first['belt']))
    for (col, row), (_, colour) in CELLS.items():
        if row >= HULL and colour == 0x10:
            solid = [[first['hull'] + hull_step(x, y) for x in range(8 * col, 8 * col + 8)] for y in range(8 * row, 8 * row + 8)]
            hit[row - HULL][col] = pictures.add(TORN, torn(solid, 'hull', first['hull']))
    bite = pictures.add(TORN, notch())
    TABLES.update(whole=whole, hit=hit, belt=belt_hit, notch=bite, cells=[cell for _, cell in pictures.all])
    for n, (_, cell) in enumerate(pictures.all):
        save('boss/c%03d' % n, [cell], 'common')
    with open(os.path.join(ROOT, 'tools', 'art', 'bosscells.json'), 'w') as f:
        json.dump(['0x%04X' % s for s, _ in pictures.all], f)
        f.write('\n')

    with open(os.path.join(ROOT, 'src', 'game', 'bosscells.h'), 'w') as f:
        f.write('/* The cells of the mothership. tools/art/boss.py writes this file.\n'
                ' * A number is a picture after PIC_BOSS_C000, 8 x 8 pixels. BOSS_NONE has no\n'
                ' * picture: the dark behind, or the pilot. tools/art/README.md says how to use\n'
                ' * the tables. Include it in one C file. */\n'
                '#ifndef BOSSCELLS_H\n#define BOSSCELLS_H\n\n#include <stdint.h>\n\n')
        for name, v in (('BOSS_ROW', ROW), ('BOSS_COLUMN', COLUMN), ('BOSS_ROWS', ROWS), ('BOSS_COLUMNS', COLUMNS),
                        ('BOSS_BELT_ROW', BELT + ROW), ('BOSS_HULL_ROW', HULL + ROW), ('BOSS_NONE', NONE)):
            f.write('#define %s %d\n' % (name, v))
        f.write('\n/* The belt: a cell with a window, the two without, and any of them after a hit. */\n')
        for n, v in enumerate(belts + [belt_hit]):
            f.write('#define BOSS_BELT_%s %d\n' % (('WINDOW', 'PLATE1', 'PLATE2', 'HIT')[n], v))
        f.write('\n/* Goes over a whole hull cell when the cell under it opens. */\n#define BOSS_NOTCH %d\n' % bite)
        f.write('\n/* The index of the 4 pixels that move up the shaft. */\n#define BOSS_PULSE %d\n\n' % (first['hot'] + 7))
        f.write(rows('boss_cells', whole, 'The ship with no damage, from BOSS_ROW and BOSS_COLUMN.'))
        f.write(rows('boss_hit', hit, 'The hull after one hit, from BOSS_HULL_ROW. BOSS_NONE opens at the first hit.'))
        f.write('#endif\n')


if __name__ == '__main__':
    main()
