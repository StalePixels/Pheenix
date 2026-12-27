#!/usr/bin/env python3
"""What the player and the machine can choose: the random numbers with and without
the card's 48.rom, the other controls, the font of the ROM, and 60 Hz.

usage: start.py
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import next as on_next  # noqa: E402
import rules  # noqa: E402

sys.path.insert(0, on_next.HARNESS)
import mkimage  # noqa: E402

PASSES = 1500


def card(name, seek=0):
    """The first bytes of a file on the card, from `seek` on."""
    out = os.path.join(on_next.OUT, name.replace('/', '_'))
    mkimage.hdf('get', mkimage.BASE_IMAGE, name, out)
    with open(out, 'rb') as f:
        f.seek(seek)
        data = f.read(256)
    os.remove(out)
    return data


def play(name, rom=None, **env):
    """The case wave0 with these settings, and its state beside the rules with `rom`."""
    level, _, keys, pokes = rules.CASES['wave0'][:4]
    keys = '0:F 1:' + keys[2:]
    log, table = (os.path.join(on_next.OUT, name + x) for x in ('.log', '.random'))
    env.update(PHEENIX_LOG=log, PHEENIX_LEVEL=str(level), PHEENIX_PASSES=str(PASSES), PHEENIX_KEYS=keys, PHEENIX_RANDOM=table)
    on_next.run(name, 300, env, without='/machines/next/48.rom' if rom else None)
    a = open(log).read().splitlines()
    end = a.pop()
    with open(table, 'rb') as f:
        got = f.read()
    path = os.path.join(rules.OUT, '48.rom')
    if rom:
        path = os.path.join(on_next.OUT, name + '.rom')
        with open(path, 'wb') as f:
            f.write(rom)
    b = subprocess.run([os.path.join(rules.OUT, 'host'), rules.TAPE, path, str(level), str(PASSES), keys, pokes],
                       env=dict(os.environ, PHEENIX_TUNE='1'), capture_output=True, text=True).stdout.splitlines()
    for i, (x, y) in enumerate(zip(a, b)):
        x, y = x.split(), y.split()
        # the last variable is the choice of the controls
        x[3] = x[3][:-2] + y[3][-2:]
        d = rules.differ(x, y)
        if d:
            return False, '%-10s DIFFERENT at pass %d: %s' % (name, i, d)
    with open(path, 'rb') as f:
        same = f.read(256) == got
    ok = same and len(a) > 1000
    return ok, '%-10s %s; %d passes equal; %s; %s' % (name, 'the right random numbers' if same else 'OTHER RANDOM NUMBERS', len(a), rules.times(
        [int(x.split()[1]) for x in b[:len(a)]], [float(x.split()[1]) * 3.5e6 for x in a[:len(b)]]), end)


if __name__ == '__main__':
    rules.build()
    rom3 = card('/machines/next/enNextZX.rom', 3 * 16384)
    good = True
    with ThreadPoolExecutor(5) as pool:
        jobs = [pool.submit(play, 'with-rom'), pool.submit(play, 'no-rom', rom3), pool.submit(play, 'agf', PHEENIX_CONTROLS='A', PHEENIX_FONT='G'),
                pool.submit(play, 'kempston', PHEENIX_CONTROLS='K'), pool.submit(play, 'at-60hz', PHEENIX_60='1')]
        for j in jobs:
            ok, text = j.result()
            print(text, flush=True)
            good &= ok
    sys.exit(not good)
