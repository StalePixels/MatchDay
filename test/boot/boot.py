#!/usr/bin/env python3
"""The start-up in the pinesy harness.

usage: boot.py             beside the tape: Layer 2 must have the loading screen
       boot.py download    without it, at real speed: the program must download it
"""
import glob
import os
import subprocess
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
NAME = 'Match Day.tzx'


def main():
    harness = os.environ.get('MD_HARNESS') or sys.exit('MD_HARNESS is missing: the folder of pinesy-harness')
    nex = os.path.join(ROOT, 'build', os.environ.get('MD_BUILD', 'release'), 'MatchDay.nex')
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(ROOT, 'original', NAME), 'rb') as f:
        original = f.read()
    plain = os.path.join(OUT, 'md.tzx')         # the harness takes no name with a space
    with open(plain, 'wb') as f:
        f.write(original)
    lines = ['put %s /md/md.nex' % nex, 'autostart .cd /md']
    download = sys.argv[1:] == ['download']
    if download:
        # the program must be over with the file before NextBASIC could see it: read it from the image
        lines += ['autostart .nexload md.nex', 'live cdn.nextbestnetwork.com', 'seconds 55', 'timeout 100', 'snap 30 53', 'layer2 54 loading']
    else:
        lines = ['put %s /md/md.tzx' % plain] + lines + ['autostart MOVE "md.tzx" TO "%s"' % NAME, 'autostart .nexload md.nex', 'no-network',
                 'mame -nothrottle', 'seconds 14', 'timeout 60', 'layer2 13.2 loading']
    scenario = os.path.join(OUT, 'boot-%s.scn' % ('download' if download else 'card'))
    with open(scenario, 'w') as f:
        f.write('\n'.join(lines) + '\n')
    out = subprocess.run([sys.executable, os.path.join(harness, 'run.py'), scenario], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True).stdout
    run = [s.split(None, 2)[2] for s in out.split('\n') if s.startswith('run dir')]
    if not run:
        sys.exit(out)
    with open(os.path.join(run[0], 'dump-loading-ram.bin'), 'rb') as f:
        ram = f.read()[:49152]
    want = Image.open(os.path.join(ROOT, 'art', 'loading', 'screen.png')).tobytes()
    wrong = sum(a != b for a, b in zip(ram, want))
    ok = not wrong
    print('%s: %s, %d pixels differ. %s' % ('the download' if download else 'the loading screen', 'equal' if ok else 'DIFFERENT', wrong, run[0]))
    sys.exit(not ok)


if __name__ == '__main__':
    main()
