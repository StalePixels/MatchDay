#!/usr/bin/env python3
"""The program on the Next, in the pinesy harness, beside the rules on this computer.

usage: next.py [NAME ...]

  one, two, demo   a half: `match` after every pass must be that of the rules here with the
                   same keys and ticks. It also says how long each picture stayed
  flow             four halves and the result, by ending each half early
MD_HARNESS is the folder of pinesy-harness, MD_BUILD is release or debug.
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from common import OUT, ROOT, compile, listed, memory, need  # noqa: E402

HERE = os.path.join(ROOT, 'test', 'next')
OVER = 330                      # the place of `over` in match_t
TROPHY = 620                    # frames from the key on the loading screen to the first menu


def at(*keys):
    """Keys as (frame of the menu, row, bit)."""
    return ';'.join(['10 16 7 0'] + ['%d %d %d %d' % (TROPHY + f, TROPHY + f + 6, r, b) for f, r, b in keys])


ENTER, SYMBOL = (6, 0), (7, 1)
START = ((40,) + ENTER, (160,) + ENTER)
RUNS = {
    'one': (at(*START), '', 90, (2, 2)),
    'two': (at((40,) + SYMBOL, (110,) + ENTER, (260,) + ENTER), '', 90, (0, 2)),
    'demo': (at(), '', 130, (3, 1)),
    'flow': (at(*START, (810,) + ENTER, (1160,) + ENTER, (1510,) + ENTER, (1960,) + ENTER), '150 %d 1;300 %d 2;450 %d 1;600 %d 2' % ((OVER,) * 4), 80, None),
}


def run(name, replay, mem):
    keys, pokes, seconds, players = RUNS[name]
    log = os.path.join(OUT, 'next-%s.log' % name)
    size = subprocess.run([replay], stdout=subprocess.PIPE, universal_newlines=True).stdout.strip()
    env = dict(os.environ, MD_LOG=log, MD_KEYS=keys, MD_POKES=pokes, MD_SIZE=size, MD_CHASE='1' if name != 'demo' else '')
    subprocess.run([os.path.join(HERE, 'look.sh'), 'next-' + name, str(seconds)], env=env, stdout=subprocess.DEVNULL)
    text = open(log).read()
    gaps = {int(a): int(b) for a, b in re.findall(r'^GAP (\d+) frames: (\d+)', text, re.M)}
    late = re.search(r'^LATE ?(.*)', text, re.M)
    if players is None:
        n = len(re.findall(r'^P ', text, re.M))
        return '%s: %s, %d passes' % (name, 'equal' if n >= 600 else 'DIFFERENT: it stopped', n)
    with open(mem, 'rb') as f:
        minute = int.from_bytes(f.read()[0xA890:0xA892], 'little')
    out = subprocess.run([replay, mem, log, '0', str(players[0]), str(players[1]), str(minute), '6', '7', '7', '6'],
                         stdout=subprocess.PIPE, universal_newlines=True).stdout.strip()
    return '%s: %s. Pictures: %d of one frame, %d in the frame of the last one, longer: %s' % (
        name, out, gaps.get(1, 0), gaps.get(0, 0), late.group(1) if late and late.group(1) else 'none')


def main():
    need('MD_HARNESS', 'the folder of pinesy-harness')
    replay = compile('replay', [os.path.join(HERE, 'replay.c')] + listed('src/rules/rules.lst'), '-fpack-struct=1')
    mem = memory()
    results = [run(n, replay, mem) for n in sys.argv[1:] or RUNS]
    print('\n'.join(results))
    sys.exit(any(': equal' not in r for r in results))


if __name__ == '__main__':
    main()
