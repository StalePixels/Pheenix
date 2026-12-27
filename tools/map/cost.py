#!/usr/bin/env python3
"""Writes src/play/cost.h: the time of each path of the original.

usage: cost.py [ADDRESS-ADDRESS ...]    prints ranges, in hexadecimal, instead

src/play/rules.c names a range of the original's code where it does the same
work, and this program adds up its T-states:

    T(6ca9,6cab)    straight on; a last jump that has a condition is not taken
    J(6cac,6caf)    the same, and the last instruction jumps, calls or returns
    R(6cab,6cc2)    one turn of a loop that ends in a DJNZ that is taken

The original is in the 16K that the Spectrum's screen shares, code and data, so
the beam holds it up. How long depends on where the beam is. A number here is
the mean over a whole frame. LINES is what makes the mean of six small loops the
same as in MAME's Spectrum, which test/rules compares with. The screen has 192.
"""
import os
import re
import sys

from dis import decode
from orig import ROOT

FRAME, LINE, FIRST = 69888, 224, 14335
HOLD = (6, 5, 4, 3, 2, 1, 0, 0)
LINES = 163
DELAY = [0] * FRAME
for y in range(LINES):
    for x in range(128):
        DELAY[FIRST + y * LINE + x] = HOLD[x & 7]


def cycles(pc, taken):
    """The instruction at pc as a list: T-states, negative when the beam cannot hold them up."""
    n, text, _, _, _ = decode(pc)
    op, _, arg = text.partition(' ')
    a = arg.split(',')
    first = [4] if op not in ('push',) else [4, -1]
    index = 'ix' in arg
    if index:
        first = [4] + first
    if op in ('set', 'res', 'bit', 'sla', 'sra', 'srl'):
        if '(hl)' in arg:
            return [4, 4, 3, 1] + ([] if op == 'bit' else [3])
        return [4, 4]
    if op == 'djnz':
        return [4, -1, 3] + [1] * 5 * taken
    if op == 'jr':
        return [4, 3] + [1] * 5 * (taken or len(a) == 1)
    if op == 'jp':
        return [4, 3, 3]
    if op == 'call':
        return [4, 3, 3] + ([1, 3, 3] if taken or len(a) == 1 else [])
    if op == 'ret':
        return [4, 3, 3] if not arg else [4, -1] + [3, 3] * taken
    if op == 'rst':
        return [4, -1, 3, 3]
    if op == 'push':
        return first + [3, 3]
    if op == 'pop':
        return first + [3, 3]
    if op in ('ldir', 'lddr'):
        return [4, 4, 3, 3, 1, 1] + [1] * 5 * taken
    if op in ('in', 'out'):
        return [4, 3, -1, 3]
    if op in ('inc', 'dec') and arg in ('bc', 'de', 'hl', 'ix'):
        return first + [-2]
    if op in ('inc', 'dec') and arg == '(hl)':
        return [4, 3, 1, 3]
    if op == 'add' and a[0] in ('hl', 'ix'):
        return first + [-7]
    if op in ('sbc', 'adc') and a[0] == 'hl':
        return [4, 4, -7]
    if op == 'neg':
        return [4, 4]
    if op == 'ld':
        wide = [x for x in a if x in ('bc', 'de', 'hl', 'sp', 'ix')]
        if '($' in arg:
            return first + ([4] if n == 4 and not index else []) + [3, 3] + [3] * (2 if wide else 1)
        if '$' in arg:
            return first + ([3, 3] if wide else [3]) + ([3] if '(' in arg else [])
        return first + ([3] if '(' in arg else [])
    if '(' in arg:
        return first + [3]
    return first + ([3] if '$' in arg else [])


def path(first, end, taken):
    todo, pc = [], first
    while pc < end:
        n = decode(pc)[0]
        todo += cycles(pc, taken and pc + n == end)
        pc += n
    if pc != end:
        sys.exit('%04x-%04x does not end at an instruction' % (first, end))
    return todo


def mean(todo):
    """The mean time, over starts all over the frame. The path runs again and again,
    because the beam holds up its first instruction by where the last one ended."""
    turns = 1 + 600 // sum(abs(c) for c in todo)
    total, starts = 0, range(0, FRAME, 211)
    for t in starts:
        now = t
        for _ in range(turns):
            for c in todo:
                if c > 0:
                    now += DELAY[now % FRAME] + c
                else:
                    now -= c
        total += now - t
    return total / len(starts) / turns


def cost(first, end, taken):
    return round(8 * mean(path(first, end, taken)))


if __name__ == '__main__':
    if sys.argv[1:]:
        for r in sys.argv[1:]:
            a, b = (int(x, 16) for x in r.split('-'))
            for taken in (False, True):
                todo = path(a, b, taken)
                print(r, 'taken' if taken else 'on', sum(abs(c) for c in todo), 'mean %.1f' % mean(todo))
        sys.exit()
    folder = os.path.join(ROOT, 'src', 'play')
    names = {}
    for name in sorted(os.listdir(folder)):
        if name.endswith('.c'):
            with open(os.path.join(folder, name)) as f:
                for k, a, b in re.findall(r'\b([TJR])\(([0-9a-f]{4}),\s*([0-9a-f]{4})\)', f.read()):
                    names['%s_%s_%s' % (k, a, b)] = cost(int(a, 16), int(b, 16), k != 'T')
    with open(os.path.join(folder, 'cost.h'), 'w') as f:
        f.write('/* Written by tools/map/cost.py. T-states of the original for each range of its\n'
                ' * addresses that this folder names, times 8. Do not edit. */\n#ifndef COST_H\n#define COST_H\n\n')
        for k in sorted(names):
            f.write('#define %s %d\n' % (k, names[k]))
        f.write('\n#endif\n')
    print(len(names), 'ranges')
