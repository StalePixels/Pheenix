#!/usr/bin/env python3
"""Writes map.json: every part of the original. Code is an item for each run
that the start reaches (dis.py). The other items are what that code reads."""
import json
import os

import dis
from orig import BASE, DATA, MEM, OFFSET, SIZE, SRC, START

HERE = os.path.dirname(os.path.abspath(__file__))
items = []


def add(id_, kind, address, length, **more):
    items.append(dict({'id': id_, 'kind': kind, 'pieces': [{'file': 1, 'offset': SRC[address], 'length': length}],
                       'address': '0x%04X' % address}, **more))


def tape(id_, offset, length, kind='tape'):
    items.append({'id': id_, 'kind': kind, 'pieces': [{'file': 1, 'offset': offset, 'length': length}]})


tape('tape/clear_block', 0, 21 + 13)
tape('tape/loader_header', 34, 24)
tape('tape/loader', 58, 550, 'basic')
tape('tape/loader_end', 608, 1)
tape('tape/game_header', 609, 24)
tape('tape/game_end', OFFSET + SIZE, 1)
tape('tape/clock_header', 8524, 24)
tape('tape/clock', 8548, 2)
tape('tape/clock_end', 8550, 1)

CELLS = 'cells of 8 bytes, left to right, then the next row'
add('boss/pilot1', 'cells', 0x5FD4, 32, width=2, height=2, used_by='mothership, 0x6A69', note=CELLS)
add('boss/pilot2', 'cells', 0x5FF4, 32, width=2, height=2, used_by='mothership, 0x6A69', note=CELLS)
add('ship/top', 'bitmap', 0x6014, 9, width_bytes=3, height=3, used_by='shield, in the dark half of its flash')
add('ship/top_shield', 'bitmap', 0x601D, 9, width_bytes=3, height=3, used_by='shield, in the light half of its flash')
add('ship/life', 'cells', 0x6026, 8, width=1, height=1, used_by='panel, 0x681C')
for n in range(4):
    add('bomb/b%d' % n, 'cells', 0x602E + 8 * n, 8, width=1, height=1, used_by='bombs, 0x7C65; 0 to 2 are the mothership\'s too, 0x6B12')
add('ship/ship', 'cells', 0x604E, 32, width=2, height=2, used_by='0x6CC9')
add('burst/left', 'cells', 0x606E, 32, width=2, height=2, used_by='0x684E')
add('burst/right', 'cells', 0x608E, 32, width=2, height=2, used_by='0x6853')
for id_, a, who in (('bird/small1', 0x60AE, '0x75AD'), ('bird/small2', 0x60CD, '0x75B2'), ('bird/egg1', 0x60E7, '0x75B7'),
                    ('bird/egg2', 0x60FF, '0x75BC'), ('bird/hatch', 0x611F, '0x75C7'), ('bird/large1', 0x615B, '0x75D7'),
                    ('bird/large2', 0x6185, '0x75D2')):
    add(id_, 'bird', a, 32, used_by=who, note='three cells, then the cell under the middle one')
add('burst/blank', 'cells', 0x613D, 32, width=2, height=2, used_by='0x6845, and a life that is lost')
add('ship/buffer', 'state', 0x617B, 9, used_by='shield, 0x6EBD')
add('unused/after_buffer', 'unused', 0x6184, 1)
for n in range(3):
    add('burst/ship%d' % n, 'cells', 0x61A3 + 8 * n, 8, width=1, height=1, used_by='0x6926')
add('title/bird', 'cells', 0x61BB, 32, width=2, height=2, used_by='0x7C9B')
add('font/chars', 'font', 0x61DB, 74 * 8, width_bytes=1, height=8, count=74, first_code=0x11,
    used_by='print, 0x677B: a code c is at 0x6153 + 8c. 0x11 is a star, 0x12 the brick of the title, 0x13 the belt')

for id_, a, n in (('presents', 0x642B, 8), ('maker', 0x6433, 24), ('author', 0x644B, 19), ('start', 0x645E, 16), ('over', 0x646E, 8),
                  ('help', 0x6476, 73), ('level', 0x64BF, 18), ('keys', 0x64D1, 66)):
    add('text/' + id_, 'text', a, n)
add('state/pad', 'state', 0x6513, 1)
add('state/score', 'state', 0x6514, 6, note='digits as text')
add('text/high', 'text', 0x651A, 5)
add('state/high', 'state', 0x651F, 6)
add('text/panel_l', 'text', 0x6525, 2)
add('state/level', 'state', 0x6527, 1)
add('state/points', 'state', 0x6528, 7, note='what the next addition adds, digits as text')
add('text/burst', 'codes', 0x652F, 9, used_by='0x7A61: three steps of a small bird that bursts')
add('boss/shape', 'codes', 0x6538, 0x658A - 0x6538, used_by='0x696A')
add('title/bricks', 'table', 0x658A, 0x51, used_by='0x7D0D: low bytes of the cells of the name, in the order that they appear')
add('state/random', 'state', 0x65DB, 2)
add('state/birds', 'state', 0x65DD, 30)
for n, a, c in ((0, 0x65FB, 15), (1, 0x6619, 15), (2, 0x6637, 8), (4, 0x6647, 8)):
    add('wave/w%d' % n, 'birds', a, 2 * c, count=c, note='screen addresses. Wave 3 has those of 2, where bit 15 is a bird that flies left, and the last two start one step outside the screen')
for n, a, c in ((0, 0x6657, 15), (1, 0x6666, 15), (4, 0x6675, 8)):
    add('wave/stop%d' % n, 'table', a, c, used_by='0x769C: low byte of the place where each bird of the wave stops')
add('state/game', 'state', 0x667D, 0x66F7 - 0x667D)
add('unused/before_tune', 'unused', 0x6C0D, 6)
add('sound/tune', 'tune', 0x6C13, 46 * 3, count=46, used_by='0x74B9')
add('unused/before_start', 'unused', 0x7592, 7)
add('unused/after_code', 'unused', 0x7E64, BASE + SIZE - 0x7E64)

code, _, _ = dis.trace([START])
runs = []
for pc in sorted(code):
    if runs and runs[-1][1] == pc:
        runs[-1][1] += code[pc][0]
    else:
        runs.append([pc, pc + code[pc][0]])
for a, b in runs:
    add('code/c%04x' % a, 'code', a, b - a)
items.sort(key=lambda i: i['pieces'][0]['offset'])
with open(os.path.join(HERE, 'map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
print(len(items), 'items')
