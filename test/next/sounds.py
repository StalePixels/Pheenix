#!/usr/bin/env python3
"""The sounds of the game on the Next beside those of the original.

usage: sounds.py [CASE ...]    names of test/rules/rules.py

Both run a case, where every pass is the same, and write the time of each change
of the speaker. So change n here is change n there. This compares the time from
each change to the next: the half waves, which are the pitch, and the pauses.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import next as on_next  # noqa: E402
import rules  # noqa: E402

LONG = 5000     # T-states: more is never a half wave


def intervals(path):
    with open(path) as f:
        t = [int(x) for x in f if x.endswith('\n')]
    return [b - a for a, b in zip(t, t[1:])]


def original(name, keys):
    level, passes, _, pokes = rules.CASES[name][:4]
    path = os.path.join(rules.OUT, name + '.sound')
    env = dict(os.environ, PHEENIX_KEYS=keys, PHEENIX_POKES=pokes, PHEENIX_TIME='110', PHEENIX_SOUND=path, PHEENIX_TUNE='1')
    subprocess.run([os.path.join(rules.HERE, 'original.sh'), os.path.join(rules.OUT, name + '.slog'), str(level), str(passes)], env=env)
    return intervals(path)


def ours(name, keys):
    level, passes, _, pokes = rules.CASES[name][:4]
    path = os.path.join(on_next.OUT, name + '.sound')
    on_next.run('sound-' + name, 300, dict(PHEENIX_LOG=path + '.log', PHEENIX_LEVEL=str(level), PHEENIX_PASSES=str(passes),
                                           PHEENIX_KEYS=keys, PHEENIX_POKES=pokes, PHEENIX_SOUND=path))
    return intervals(path)


def compare(name):
    keys = rules.CASES[name][2]
    if name != 'tune':
        keys = '0:F 1:' + (keys[2:] or '-')
    with ThreadPoolExecutor(2) as pool:
        a, b = pool.submit(original, name, keys), pool.submit(ours, name, keys)
        a, b = a.result(), b.result()
    n = min(len(a), len(b))
    # a half wave is as long as the change before it or after it
    near = [False] + [abs(x / y - 1) < .03 for x, y in zip(a, a[1:])] + [False]
    tone = [i for i in range(n) if a[i] <= LONG and (near[i] or near[i + 1])]
    off = sorted(abs(b[i] / a[i] - 1) for i in tone)
    if not off:
        return False, name + ': no sound'
    known = set(tone)
    rest = [i for i in range(n) if i not in known]
    text = '%s: %d and %d changes; a half wave is off by %.2f%% (median), %.2f%% (99 of 100)' % (
        name, len(a), len(b), 100 * off[len(off) // 2], 100 * off[len(off) * 99 // 100])
    late = sorted(abs(b[i] - a[i]) / 3500 for i in rest) or [0]
    text += '; %d others, off by %.1f ms (median), %.1f ms (90 of 100)' % (len(rest), late[len(late) // 2], late[len(late) * 9 // 10])
    return abs(len(a) - len(b)) < 20 and off[len(off) // 2] < .02, text


if __name__ == '__main__':
    rules.build()
    good = True
    with ThreadPoolExecutor(2) as pool:
        for ok, text in pool.map(compare, sys.argv[1:] or ['tune', 'wave0', 'wave2-late', 'wave4', 'pilot']):
            print(text, flush=True)
            good &= ok
    sys.exit(not good)
