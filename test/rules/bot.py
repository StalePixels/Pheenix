#!/usr/bin/env python3
"""Looks for a whole game that the player of host.c wins, and prints its keys.

usage: bot.py LEVEL     fire ends the tune first; writes build/test/whole.keys for the case `whole`
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import rules


def play(n):
    path = os.path.join(rules.OUT, 'bot%d.keys' % n)
    said = subprocess.run([os.path.join(rules.OUT, 'host'), rules.TAPE, os.path.join(rules.OUT, '48.rom'), sys.argv[1], '60000', '0:F 1:-'],
                          env=dict(os.environ, PHEENIX_TUNE='1', PHEENIX_BOT=str(n), PHEENIX_BOT_KEYS=path), stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    with open(path) as f:
        keys = f.read()
    os.remove(path)
    words = said.stderr.split()
    return (words[0] != 'won', int(words[2]), n, keys) if words else (True, 0, n, keys)


rules.build()
with ThreadPoolExecutor(6) as pool:
    games = sorted(pool.map(play, range(1, 601)))
lost, passes, n, keys = games[0]
print('%d of %d games won; the shortest, %d, has %d passes' % (sum(not g[0] for g in games), len(games), n, passes))
if lost:
    sys.exit('no game won')
with open(os.path.join(rules.OUT, 'whole.keys'), 'w') as f:
    f.write('%d %d\n%s\n' % (int(sys.argv[1]), passes, keys))
