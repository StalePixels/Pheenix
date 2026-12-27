#!/usr/bin/env python3
"""Decodes every item of map.json and writes it to build/map/.

Stops when an item is outside the file, when two items share bytes that they
should not, or when a table or a text has a value that cannot be. Then it lists
the bytes that no item has.
"""
import json
import os
import sys

from PIL import Image, ImageDraw

from orig import BASE, DATA, MEM, OFFSET, OUT, SIZE

HERE = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(HERE, 'map.json')) as f:
    items = json.load(f)
# A picture that ends in zeros can share them with the item after it.
SHARE = {'bird/small2', 'bird/egg1', 'bird/egg2', 'burst/blank', 'bird/large1', 'ship/buffer', 'bird/large2', 'burst/ship0', 'title/bird'}
errors, texts = [], []


def cells(raw, w, h):
    im = Image.new('L', (w * 8, h * 8))
    for n in range(w * h):
        for y in range(8):
            for x in range(8):
                im.putpixel((n % w * 8 + x, n // w * 8 + y), 255 * (raw[8 * n + y] >> (7 - x) & 1))
    return im


def save(id_, im):
    path = os.path.join(OUT, id_ + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)
    return im


def screen_cell(low, high):
    """Column and row of a screen address in the first line of a cell."""
    if high & 0x7F not in (0x40, 0x48, 0x4F, 0x50):
        errors.append('no cell at %02x%02x' % (high, low))
    return low & 31, (high >> 3 & 3) * 8 + (low >> 5)


ids, end, missing, pictures = set(), 0, [], []
for i in items:
    p, id_, kind = i['pieces'][0], i['id'], i['kind']
    raw = DATA[p['offset']:p['offset'] + p['length']]
    if id_ in ids:
        errors.append(id_ + ': twice')
    ids.add(id_)
    if len(raw) != p['length']:
        errors.append(id_ + ': outside the file')
    if 'address' in i and p['offset'] != OFFSET + int(i['address'], 16) - BASE:
        errors.append(id_ + ': the address and the offset differ')
    if p['offset'] < end:
        if id_ not in SHARE or any(DATA[p['offset']:end]):
            errors.append(id_ + ': shares bytes with an item before it')
    if p['offset'] > end:
        missing.append((end, p['offset']))
    end = max(end, p['offset'] + p['length'])
    if kind == 'cells':
        if len(raw) != 8 * i['width'] * i['height']:
            errors.append(id_ + ': the length differs')
        pictures.append((id_, save(id_, cells(raw, i['width'], i['height']))))
    elif kind == 'bird':
        im = Image.new('L', (24, 16))
        im.paste(cells(raw[:24], 3, 1), (0, 0))
        im.paste(cells(raw[24:], 1, 1), (8, 8))
        pictures.append((id_, save(id_, im)))
    elif kind == 'bitmap':
        im = Image.new('L', (i['width_bytes'] * 8, i['height']))
        for y in range(im.height):
            for x in range(im.width):
                im.putpixel((x, y), 255 * (raw[y * i['width_bytes'] + x // 8] >> (7 - x % 8) & 1))
        pictures.append((id_, save(id_, im)))
    elif kind == 'font':
        if len(raw) != 8 * i['count']:
            errors.append(id_ + ': the length differs')
        im = cells(raw + bytes(8 * (-i['count'] % 16)), 16, -(-i['count'] // 16))
        pictures.append((id_, save(id_, im)))
    elif kind == 'text':
        if any(not 32 <= c < 128 for c in raw):
            errors.append(id_ + ': not a text')
        texts.append('%s: "%s"' % (id_, raw.decode('latin-1')))
    elif kind == 'codes':
        if any(not 0x14 <= c < 0x5B for c in raw):
            errors.append(id_ + ': a code outside the font')
    elif kind == 'birds':
        places = [screen_cell(raw[n], raw[n + 1]) for n in range(0, len(raw), 2)]
        if len(places) != i['count'] or any(x > 29 for x, _ in places[:6 if id_ == 'wave/w2' else None]):
            errors.append(id_ + ': a bird outside the screen')
        texts.append('%s: %s' % (id_, places))
    elif kind == 'tune':
        notes = [(raw[n] | raw[n + 1] << 8, raw[n + 2]) for n in range(0, len(raw), 3)]
        if len(notes) != i['count']:
            errors.append(id_ + ': the length differs')
        texts.append('%s: %s' % (id_, notes))
if end != len(DATA):
    missing.append((end, len(DATA)))

# The name of the title, from its bricks.
def glyph(code):
    return cells(MEM[0x6153 + 8 * code:0x615B + 8 * code], 1, 1)


name = Image.new('L', (256, 192))
for low in MEM[0x658A:0x658A + 0x51]:
    name.paste(glyph(0x12), ((low & 31) * 8, 64 + (low >> 5) * 8))
save('title/name', name)

sheet = Image.new('RGB', (1000, 700), (40, 40, 90))
d, x, y, tall = ImageDraw.Draw(sheet), 8, 8, 0
for id_, im in pictures:
    big = im.resize((im.width * 5, im.height * 5), Image.NEAREST)
    if x + max(big.width, 90) > 990:
        x, y, tall = 8, y + tall + 22, 0
    sheet.paste(big, (x, y))
    d.text((x, y + big.height + 1), id_)
    x, tall = x + max(big.width, 90) + 8, max(tall, big.height)
sheet.save(os.path.join(OUT, 'sheet.png'))
with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
    f.write('\n'.join(texts) + '\n')
for a, b in missing:
    print('no item: offset %d to %d' % (a, b - 1))
print('%d items, %d errors, %d bytes in no item' % (len(items), len(errors), sum(b - a for a, b in missing)))
if errors:
    sys.exit('\n'.join(errors))
