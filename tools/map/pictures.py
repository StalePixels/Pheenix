#!/usr/bin/env python3
"""Writes gfx/pictures.json from map.json. Change the tables here, not there.

The original keeps pictures as character cells, so each picture is a font of
cells of 8 x 8, in the order of the map: left to right, then the next row. A
bird has three cells and then the one under the middle.
"""
import json
import os
import sys

from orig import BASE, OFFSET, ROOT, SIZE

HERE = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(HERE, 'map.json')) as f:
    ITEMS = {i['id']: i for i in json.load(f)}
pictures = []


def cells(id_, item, palette, first=0, count=None):
    """`count` cells of an item, from cell `first`. The map and the region must agree on the bytes."""
    i = ITEMS[item]
    a = int(i['address'], 16)
    if i['pieces'][0]['offset'] != OFFSET + a - BASE:
        sys.exit(item + ': the map and the region differ')
    n = count or i['pieces'][0]['length'] // 8
    p = {'id': id_, 'region': 'game', 'address': '0x%04X' % (a + 8 * first), 'kind': 'font' if n > 1 else 'bitmap',
         'width_bytes': 1, 'height': 8}
    if n > 1:
        p['count'] = n
    pictures.append(dict(p, sets=[palette]))


# Hardware sprites. Waves 0 and 4 have the birds of `bird`, the others their own colours.
for name in ('small1', 'small2'):
    cells('bird/' + name, 'bird/' + name, 'sprites')
    cells('bird1/' + name, 'bird/' + name, 'sprites')
for name in ('egg1', 'egg2', 'hatch', 'large1', 'large2'):
    cells('bird2/' + name, 'bird/' + name, 'sprites')
    cells('bird3/' + name, 'bird/' + name, 'sprites')
cells('ship/ship', 'ship/ship', 'sprites')
for n in range(4):
    cells('bomb/b%d' % n, 'bomb/b%d' % n, 'sprites')
for name in ('left', 'right', 'ship0', 'ship1', 'ship2'):
    cells('burst/' + name, 'burst/' + name, 'sprites')
cells('burst/small', 'font/chars', 'sprites', 0x3A - 0x11, 7)
# Layer 2.
cells('ship/life', 'ship/life', 'common')
cells('font/chars', 'font/chars', 'common')
cells('title/bird', 'title/bird', 'common')
cells('title/brick', 'font/chars', 'common', 0x12 - 0x11, 1)
cells('title/star', 'font/chars', 'common', 0x11 - 0x11, 1)
cells('boss/pilot1', 'boss/pilot1', 'common')
cells('boss/pilot2', 'boss/pilot2', 'common')
# The mothership cell by cell: the original's cell of each picture, from tools/art/boss.py.
with open(os.path.join(ROOT, 'tools', 'art', 'bosscells.json')) as f:
    for n, address in enumerate(json.load(f)):
        cells('boss/c%03d' % n, 'font/chars', 'common', (int(address, 16) - int(ITEMS['font/chars']['address'], 16)) // 8, 1)

tables = {
    'regions': [{'name': 'game', 'page': 48, 'first': '0x%04X' % BASE, 'pieces': [{'file': 1, 'offset': OFFSET, 'length': SIZE}]}],
    'groups': [{'name': 'game', 'region': 'game', 'page': 50, 'pages': 3,
                'pictures': list(dict.fromkeys(p['id'].split('/')[0] for p in pictures))}],
    'sets': [{'name': 'common', 'first': 0, 'count': 240}, {'name': 'sprites', 'first': 0, 'count': 256}],
    'pictures': pictures,
    'data': [{'id': 'all', 'region': 'game', 'address': '0x%04X' % BASE, 'length': SIZE}]}
with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
    f.write('{\n' + ',\n'.join(' "%s": [\n%s\n ]' % (k, ',\n'.join('  ' + json.dumps(x) for x in v))
                              for k, v in tables.items()) + '\n}\n')
