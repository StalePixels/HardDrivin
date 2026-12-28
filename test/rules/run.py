#!/usr/bin/env python3
"""Runs the rules beside the original's code, pass by pass, and compares the whole state.

usage: run.py [SEED ...]    without one, seeds 1 to 40
An even seed races on the left side and seed & 4 has the manual gears. An odd
seed is also put at random places of the track, so that all of it is driven on.
"""
import concurrent.futures
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import common                                                   # noqa: E402


def main():
    game, _ = common.original()
    exe = common.compile('rules', [os.path.join(common.TEST, 'rules', 'host.c')] + common.sources('rules'), '-I' + os.path.join(common.TOP, 'src', 'rules'))
    seeds = [int(a) for a in sys.argv[1:]] or range(1, 41)

    def one(seed):
        r = subprocess.run([exe, game, str(seed), '2000', str(seed % 5 * 8 + (seed & 1)), str(1 - (seed & 1)), str(seed >> 2 & 1)], capture_output=True, text=True)
        return r.returncode, r.stdout.strip().split('\n')[-1]
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for code, line in pool.map(one, seeds):
            bad += code != 0
            print(line)
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
