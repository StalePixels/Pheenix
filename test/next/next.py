#!/usr/bin/env python3
"""The game on the Next beside the rules on this computer.

usage: next.py [CASE ...]      the names of test/rules/rules.py; a few when there is none

The release build starts from NextZXOS in Pinesy and gets the keys and pokes of
the case through its ports. Its state must be the same in each pass as that of
test/rules/host, which rules.py compares with the original. It also gives the
pictures and the frames without one, and the time beside the original's.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'rules'))
import rules  # noqa: E402

HARNESS = os.environ.get('PINESY_HARNESS') or sys.exit('PINESY_HARNESS: the folder of pinesy-harness')
IMAGES = os.environ.get('PINESY_HARNESS_IMAGES') or sys.exit('PINESY_HARNESS_IMAGES: a folder for the copies of the SD card')
OUT = os.path.join(ROOT, 'build', 'test', 'next')
TYPE = os.environ.get('PHEENIX_BUILD', 'release')
BUILD = os.path.join(ROOT, 'build', TYPE)
os.makedirs(OUT, exist_ok=True)


def scenario(name, seconds, more=''):
    path = os.path.join(OUT, name + '.scn')
    with open(path, 'w') as f:
        f.write(f'''put {BUILD}/Pheenix.nex /pheenix/Pheenix.nex
put {rules.TAPE} /pheenix/Pheenix.tap
autostart .cd "/pheenix"
autostart .nexload Pheenix.nex
no-network
mame -nothrottle
seconds {seconds}
timeout 90
{more}''')
    return path


def run(name, seconds, env, more='', probe='next.lua', without=None):
    """One run. Returns the folder that it wrote in. without: a file that the card does not have."""
    e = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(HERE, probe), PINESY_HARNESS_RUNS=OUT,
             PINESY_HARNESS_IMAGES=IMAGES,
             PHEENIX_MAP=os.path.join(BUILD, 'tmp', 'Pheenix.map'), **env)
    command = [sys.executable, os.path.join(HARNESS, 'run.py'), scenario(name, seconds, more)]
    own = os.path.join(e['PINESY_HARNESS_IMAGES'], name + '.img')
    if without:
        sys.path.insert(0, HARNESS)
        import mkimage
        os.makedirs(os.path.dirname(own), exist_ok=True)
        mkimage.make_image(own, ['.cd "/pheenix"', '.nexload Pheenix.nex'],
                           [(BUILD + '/Pheenix.nex', '/pheenix/Pheenix.nex'), (rules.TAPE, '/pheenix/Pheenix.tap')])
        mkimage.hdf('rm', own, without)
        command += ['--image', own]
    subprocess.run(command, env=e, stdout=subprocess.DEVNULL)
    if without:
        os.remove(own)
    folder = os.path.realpath(os.path.join(OUT, name, 'latest'))
    image = os.path.join(folder, 'sd.img')
    if os.path.islink(image) and os.path.exists(image):
        os.remove(os.path.realpath(image))
    return folder


def compare(name):
    level, passes, keys, pokes = rules.CASES[name][:4]
    demo = {'PHEENIX_DEMO': '1'} if name == 'demo' else {}
    # fire ends the tune, in both
    keys = keys if keys.startswith('0:F 1:') else '0:F 1:' + (keys[2:] or '-')
    log = os.path.join(OUT, name + '.log')
    run(name, 300, dict(PHEENIX_LOG=log, PHEENIX_FRAMES=os.path.join(OUT, name + '.frames'), PHEENIX_SOUND=os.path.join(OUT, name + '.sound'), PHEENIX_LEVEL=str(level), PHEENIX_PASSES=str(passes), PHEENIX_KEYS=keys, PHEENIX_POKES=pokes, **demo))
    a = open(log).read().splitlines() if os.path.exists(log) else []
    end = a.pop() if a and a[-1].startswith('END') else 'no end'
    b = subprocess.run([os.path.join(rules.OUT, 'host'), rules.TAPE, os.path.join(rules.OUT, '48.rom'), str(level), str(passes), keys, pokes],
                       env=dict(os.environ, PHEENIX_TUNE='1', **demo), capture_output=True, text=True).stdout.splitlines()
    a, b = rules.cells(name, a, b)
    ends = [[x.strip() for x in lines if x[0] == 'H'] for lines in (a, b)]
    a, b = ([x for x in lines if x[0] != 'H'] for lines in (a, b))
    if ends[0] != ends[1]:
        return False, '%-12s DIFFERENT at the end: %s' % (name, ends)
    n = min(len(a), len(b))
    for i in range(n):
        d = rules.differ(a[i].split(), b[i].split())
        if d:
            return False, '%-12s DIFFERENT at pass %d of %d: %s' % (name, i, n, d)
    if n < 50 or abs(len(a) - len(b)) > 1:
        return False, '%-12s %d and %d passes, %s' % (name, len(a), len(b), end)
    return True, '%-12s equal; %s; %s' % (name, rules.times([int(x.split()[1]) for x in b[:n]], [float(x.split()[1]) * 3.5e6 for x in a[:n]]), end)


if __name__ == '__main__':
    rules.build()
    good = True
    with ThreadPoolExecutor(5) as pool:
        for ok, text in pool.map(compare, sys.argv[1:] or ['wave0', 'wave1', 'wave2', 'wave3', 'wave4-fast']):
            print(text, flush=True)
            good &= ok
    sys.exit(not good)
