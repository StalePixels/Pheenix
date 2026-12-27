#!/usr/bin/env python3
"""The rules in C beside the original, pass by pass.

usage: rules.py [CASE ...]     all cases when there is no name

Both start a game at a level with the same random numbers, keys and pokes. The
birds, the variables, the score and the colours of all cells must be the same in
every pass. The time of each stretch of passes must be close. The original runs
in MAME's Spectrum: PHEENIX_ROMS is the folder with its ROM sets.
"""
import os
import random
import subprocess
import sys
import zipfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
ROMS = os.environ.get('PHEENIX_ROMS') or sys.exit('PHEENIX_ROMS: the folder that has the spectrum ROM set of MAME')
TAPE = os.path.join(ROOT, 'original', 'Pheenix.tap')
VARS = 0x667D


def play(seed, passes, fire=9, barrier=60, still=False):
    """Keys of a player that moves, shoots and now and then uses the barrier."""
    r, p, out, way, press = random.Random(seed), 0, [], '', False
    while p < passes:
        if r.randrange(4) == 0 and not still:
            way = r.choice(['L', 'R', ''])
        press = not press
        k = way + ('F' if press and r.randrange(10) < fire else '') + ('B' if r.randrange(barrier) == 0 else '')
        out.append('%d:%s' % (p, k or '-'))
        p += r.randrange(3, 14)
    return ' '.join(out)


def start(wave, more=''):
    """A game that goes to a wave: the wave before it has no birds left."""
    return '0:66f1=%x 0:667f=0 ' % (wave - 1) + more


# level, passes, keys, pokes, a mode of original.lua
CASES = {
    'wave0': (1, 2500, play(1, 2500), ''),
    'wave0-fast': (5, 4000, play(2, 4000), ''),
    'wave1': (1, 3000, play(3, 3000), start(1)),
    'wave2': (1, 2500, play(4, 2500), start(2)),
    'wave2-late': (3, 2500, play(5, 2500, 5, 25), start(2, '9:6691=1')),
    'wave3': (2, 2500, play(6, 2500), start(3)),
    'wave4': (1, 3000, play(7, 3000), start(4)),
    'wave4-fast': (5, 4000, play(8, 4000, 9, 25), start(4)),
    'still': (4, 5000, '', ''),
    'lives': (5, 6000, play(9, 6000, 2, 9999), '0:66f0=3'),
    'extra': (3, 2500, play(10, 2500), '9:6516=39 9:6517=39'),
    'pilot': (3, 1500, play(11, 1500), start(4, '40:66d3=1')),
    'tune': (1, 200, play(12, 200, 0), '', 'PHEENIX_TUNE'),
    'demo': (1, 2700, '', '', 'PHEENIX_DEMO'),
}
# A whole game, to the pilot and then to the last life, with no poke. bot.py finds it.
WHOLE = os.path.join(OUT, 'whole.keys')
if os.path.exists(WHOLE):
    with open(WHOLE) as whole:
        level_, passes_ = whole.readline().split()
        CASES['whole'] = (int(level_), int(passes_) + 1, '0:F 1:- ' + whole.readline().strip(), '', 'PHEENIX_TUNE')


def run(name):
    level, passes, keys, pokes = CASES[name][:4]
    log = os.path.join(OUT, name + '.log')
    env = dict(os.environ, PHEENIX_KEYS=keys, PHEENIX_POKES=pokes, PHEENIX_TIME='110', **{k: '1' for k in CASES[name][4:]})
    said = subprocess.run([os.path.join(HERE, 'original.sh'), log, str(level), str(passes)], env=env, capture_output=True, text=True)
    with open(log) as f:
        theirs = f.read().splitlines()
    ours = subprocess.run([os.path.join(OUT, 'host'), TAPE, os.path.join(OUT, '48.rom'), str(level), str(passes), keys, pokes],
                          env=env, capture_output=True, text=True).stdout.splitlines()
    with open(os.path.join(OUT, name + '.host'), 'w') as f:
        f.write('\n'.join(ours))
    theirs, ours = cells(name, theirs, ours)
    ends = [[x for x in lines if x[0] == 'H'] for lines in (theirs, ours)]
    theirs, ours = ([x for x in lines if x[0] != 'H'] for lines in (theirs, ours))
    if len(theirs) < 10:
        return name, 'NO LOG ' + said.stdout + said.stderr
    text = []
    if all(ends) and ends[0][0].strip() != ends[1][0].strip():
        text.append('pass at the end: %s' % ends)
    n = min(len(theirs), len(ours))
    if len(theirs) != len(ours):
        text.append('%d and %d passes' % (len(theirs), len(ours)))
    for i in range(n):
        d = differ(theirs[i].split(), ours[i].split())
        if d:
            text.append('pass %d: %s' % (i, d))
            n = i
            break
    text.append(times([float(x.split()[1]) * 3.5e6 for x in theirs[:n]], [int(x.split()[1]) for x in ours[:n]]))
    return name, '; '.join(text)


def cells(name, theirs, ours):
    """Takes the lines of PHEENIX_CELLS out, and prints the cells that differ."""
    both = [[x[2:].strip() for x in lines if x[0] == 'C'] for lines in (theirs, ours)]
    for row, (a, b) in enumerate(zip(*both)):
        for c in range(32):
            if a[2 * c:2 * c + 2] != b[2 * c:2 * c + 2]:
                print(name, 'row', row, 'column', c, a[2 * c:2 * c + 2], 'ours', b[2 * c:2 * c + 2])
    return [[x for x in lines if x[0] != 'C'] for lines in (theirs, ours)]


def differ(a, b):
    out = []
    for k, first in ((2, 0x65DB), (3, VARS), (4, 0x6513)):
        x, y = bytes.fromhex(a[k]), bytes.fromhex(b[k])
        for i in range(len(x)):
            at = first + i
            if x[i] == y[i]:
                continue
            # the low byte of a thing that is not there
            if at in (0x6697, 0x6699, 0x669B, 0x669D, 0x66BC, 0x66BE, 0x66C0) or 0x66A7 <= at < 0x66B9 and (at - 0x66A7) % 3 != 1:
                high = i + 1 if (at - 0x66A7) % 3 != 2 or at > 0x66B9 or at < 0x66A7 else i - 1
                if not x[high] and not y[high]:
                    continue
            out.append('%04x is %02x, ours %02x' % (at, x[i], y[i]))
    if a[5] != b[5]:
        out.append('the colours of the cells')
    return ', '.join(out[:6])


def times(a, b):
    """The whole time, and the stretch of 50 passes that is worst."""
    if len(a) < 60:
        return 'too short for a time'
    worst = max(range(1, len(a) - 50, 10), key=lambda i: abs((b[i + 50] - b[i]) / (a[i + 50] - a[i]) - 1))
    w = (b[worst + 50] - b[worst]) / (a[worst + 50] - a[worst]) - 1
    return '%d passes, time %+.1f%%, worst 50 from %d %+.1f%%' % (len(a), 100 * ((b[-1] - b[1]) / (a[-1] - a[1]) - 1), worst, 100 * w)


def build():
    os.makedirs(OUT, exist_ok=True)
    own = '.%d' % os.getpid()               # two tests can build at the same time
    with zipfile.ZipFile(os.path.join(ROMS, 'spectrum.zip')) as z, open(os.path.join(OUT, '48.rom' + own), 'wb') as f:
        f.write(z.read('spectrum.rom'))
    os.replace(os.path.join(OUT, '48.rom' + own), os.path.join(OUT, '48.rom'))
    src = os.path.join(ROOT, 'src')
    subprocess.run(['cc', '-O1', '-Wall', '-Wextra', '-DHOST', '-I' + src, '-o', os.path.join(OUT, 'host' + own), os.path.join(HERE, 'host.c'),
                    os.path.join(src, 'play', 'rules.c'), os.path.join(src, 'play', 'flow.c'), os.path.join(src, 'game', 'shared.c')], check=True)
    os.replace(os.path.join(OUT, 'host' + own), os.path.join(OUT, 'host'))


if __name__ == '__main__':
    subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'map', 'cost.py')], check=True)
    build()
    bad = 0
    with ThreadPoolExecutor(5) as pool:
        for name, text in pool.map(run, sys.argv[1:] or CASES):
            print('%-12s %s' % (name, text), flush=True)
            bad += 'pass ' in text or 'NO LOG' in text or ' and ' in text
    sys.exit(bad > 0)
