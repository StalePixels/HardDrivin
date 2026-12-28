#!/usr/bin/env python3
"""Plays both tunes with the original's player and with ours, and compares the registers of the AY in each of 30000 frames."""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import common                                                   # noqa: E402

music = common.original()[1]
exe = common.compile('tunes', [os.path.join(common.TEST, 'tunes', 'host.c'), os.path.join(common.TOP, 'src', 'tunes', 'tune.c')], '-I' + os.path.join(common.TOP, 'src', 'tunes'))
sys.exit(max(subprocess.run([exe, music, n, '30000']).returncode for n in '01'))
