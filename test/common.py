"""What the tests share: the original's memory as files, and the Mac or Linux compiler."""
import os
import subprocess
import sys

TEST = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(TEST)
OUT = os.path.join(TOP, 'build', 'test')
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))


def original():
    """Writes HARD.DAT and MUSIC.DAT to build/test, and gives their paths."""
    from orig import GAME, MUSIC
    os.makedirs(OUT, exist_ok=True)
    paths = []
    for name, m in (('game.bin', GAME), ('music.bin', MUSIC)):
        paths.append(os.path.join(OUT, name))
        with open(paths[-1], 'wb') as f:
            f.write(m.data)
    return paths


def sources(*folders, leave=()):
    return [os.path.join(TOP, 'src', d, f) for d in folders for f in sorted(os.listdir(os.path.join(TOP, 'src', d))) if f.endswith('.c') and f not in leave]


def compile(name, files, *flags):
    exe = os.path.join(OUT, name + '.host')
    core = os.path.join(TEST, 'z80')
    subprocess.run([os.environ.get('CC', 'cc'), '-O2', '-std=gnu99', '-w', '-DHOST', '-I' + core, '-I' + os.path.join(TOP, 'src'), *flags, '-o', exe,
                    *files, os.path.join(core, 'z80.c'), '-lm'], check=True)
    return exe
