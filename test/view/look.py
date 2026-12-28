#!/usr/bin/env python3
"""Draws places of the track on this computer: look.py OUT.png 'x y z pitch yaw roll' ..."""
import os
import subprocess
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import common                                                   # noqa: E402
sys.path.insert(0, os.path.join(common.TOP, 'tools', 'art'))
import paint                                                    # noqa: E402

game = common.original()[0]
raw = os.path.join(common.OUT, 'view.raw')
exe = common.compile('view', [os.path.join(common.TEST, 'view', 'host.c')] + common.sources('rules', 'view', leave=('picture.c',)), '-I' + os.path.join(common.TOP, 'src', 'view'),
                     '-fsanitize=address,undefined')
subprocess.run([exe, game, raw], input='\n'.join(sys.argv[2:]).encode(), check=True)
data = open(raw, 'rb').read()
colours = paint.colours()
palette = [v * 255 // 7 for i in range(256) for v in colours.get(i, (7, 0, 7))]
n = len(data) // 32768
out = Image.new('RGB', (3 * 516, (n + 2) // 3 * 260))
for i in range(n):
    im = Image.frombytes('P', (256, 128), data[i * 32768:i * 32768 + 32768])
    im.putpalette(palette)
    out.paste(im.convert('RGB').resize((512, 256), 0), (i % 3 * 516, i // 3 * 260))
out.save(sys.argv[1])
