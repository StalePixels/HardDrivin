#!/usr/bin/env python3
"""The colours of the 3D view: writes src/view/paint.c and gfx/palettes/view.nxp.

usage: paint.py [--check]
A material is a ramp of 8 colours. Each part of each model has a material, in
the order of the parts. A digit in RULES is the pattern that the part has in the
original, L1 a line that shows with the face before it, L0 another line; a list in PARTS gives a material to each part by itself.
"""
import os
import sys

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))

# Name: the colour in full light, and in the deepest shade.
MATERIALS = [
    ('GRASS', (96, 190, 48), (24, 84, 20)), ('ROAD', (84, 84, 84), (36, 36, 36)), ('ROAD2', (122, 122, 122), (52, 52, 52)),
    ('LINE', (255, 255, 250), (225, 225, 225)), ('CONC', (208, 200, 184), (84, 80, 80)), ('CONC2', (236, 228, 210), (110, 104, 100)),
    ('RED', (255, 48, 40), (92, 0, 16)), ('BLUE', (64, 120, 255), (8, 24, 110)), ('YELLOW', (255, 224, 40), (140, 92, 0)),
    ('WHITE', (255, 255, 255), (120, 124, 146)), ('GLASS', (120, 200, 240), (20, 48, 84)), ('MEADOW', (150, 206, 60), (40, 96, 20)),
    ('WOOD', (190, 124, 64), (72, 36, 12)), ('ROOF', (150, 88, 76), (60, 28, 28)), ('BRICK', (226, 130, 90), (104, 44, 28)),
    ('SIGN', (255, 216, 0), (190, 140, 0)), ('SIGNW', (255, 255, 255), (176, 176, 190)), ('STEEL', (190, 200, 216), (64, 70, 88)),
    ('BARN', (210, 48, 36), (88, 12, 12)), ('ORANGE', (255, 148, 32), (132, 52, 0)), ('BLACK', (28, 28, 32), (0, 0, 0)),
    ('DGREEN', (16, 130, 72), (0, 56, 32)), ('CREAM', (255, 236, 184), (140, 112, 76)), ('EARTH', (170, 140, 80), (76, 56, 28)),
]
N = {name: i for i, (name, _, _) in enumerate(MATERIALS)}
SKY = 192                       # 8 indexes, from the top of the sky to the horizon
SKY_TOP, SKY_LOW = (40, 110, 220), (176, 220, 255)

ROAD = {0: 'ROAD', 1: 'ROAD2', 4: 'LINE', 3: 'CONC', 2: 'CONC2'}
SIGN = {4: 'SIGN', 0: 'BLACK', 'L1': 'BLACK', 'L0': 'STEEL'}
SIGNW = {4: 'SIGNW', 0: 'BLACK', 'L1': 'BLACK', 'L0': 'STEEL'}
RULES = {
    0xB4A1: {3: 'CONC', 4: 'EARTH'}, 0xB4B6: {3: 'CONC', 4: 'EARTH'}, 0xB79C: {4: 'ROAD2', 3: 'CONC', 1: 'CONC2'},
    0xB721: {'L0': 'STEEL', 3: 'ORANGE', 2: 'ORANGE', 0: 'ROAD', 4: 'ORANGE'}, 0xB8EA: {3: 'MEADOW'}, 0xB903: {3: 'MEADOW'},
    0xB914: {3: 'CONC', 4: 'CONC2'}, 0xB939: {3: 'CONC'}, 0xB94F: {0: 'BLUE', 1: 'BLUE', 3: 'BLUE', 4: 'BLUE'}, 0xB99B: {'L0': 'BLUE'},
    0xB9A8: {1: 'BARN', 2: 'BARN', 'L1': 'WHITE', 0: 'ROOF', 3: 'ROOF', 4: 'WHITE'}, 0xBA3D: {1: 'BARN', 2: 'BARN', 0: 'ROOF', 3: 'ROOF'},
    0xBA70: SIGN, 0xBAAE: SIGN, 0xBAEC: SIGN, 0xBB38: SIGN, 0xBC89: SIGN, 0xBCB1: SIGN, 0xBCE7: SIGN,
    0xBB77: SIGNW, 0xBBB1: SIGNW, 0xBBEB: SIGNW, 0xBC4F: SIGNW, 0xBC9F: SIGNW,
    0xBCF9: {0: 'DGREEN'}, 0xBD06: {0: 'DGREEN', 'L1': 'WHITE', 4: 'WHITE'}, 0xBDF7: {3: 'WOOD', 4: 'WHITE'},
    0xBF15: {2: 'BRICK', 3: 'BRICK', 1: 'BRICK', 0: 'ROOF'}, 0xBFB0: {4: 'CONC2', 3: 'WHITE', 2: 'WHITE'},
    0xBFD1: {1: 'STEEL', 0: 'RED', 3: 'STEEL', 2: 'RED', 4: 'RED'}, 0xC018: {4: 'RED', 'L0': 'STEEL'},
    0xC035: {2: 'MEADOW'}, 0xC046: {2: 'MEADOW'},
}
PARTS = {
    0xB67C: 'ROAD ROAD2 ROAD ROAD2 ROAD ROAD2 ROAD LINE LINE LINE RED RED RED RED RED RED RED',
    0xB721: 'STEEL STEEL STEEL STEEL ORANGE ORANGE ORANGE ORANGE ORANGE ORANGE ROAD STEEL STEEL STEEL STEEL ORANGE ORANGE ORANGE ORANGE',
    0xB9A8: 'BARN WHITE BARN WHITE BARN BARN WOOD WHITE WHITE WOOD WHITE WHITE ROOF ROOF ROOF ROOF ROOF ROOF WHITE',
    0xBE3B: 'CREAM WOOD GLASS CREAM CREAM ROOF BRICK BRICK ROOF ROOF CONC ROOF CREAM CREAM CREAM BRICK GLASS GLASS CREAM WHITE BRICK CREAM CREAM',
    0xBF15: 'CREAM CREAM CREAM CREAM ROOF ROOF',
    0xBF41: 'WHITE GLASS GLASS GLASS GLASS RED RED CONC2 WHITE WHITE WHITE',
    0xC057: 'GLASS BLUE BLUE BLUE BLUE BLUE BLACK BLACK BLACK BLACK YELLOW YELLOW',
    0xC0C5: 'BLUE BLUE BLUE BLUE BLUE',
    0xC0EA: 'GLASS STEEL WHITE GLASS ORANGE ORANGE ORANGE ORANGE ORANGE ORANGE ORANGE WHITE WHITE WHITE STEEL WHITE BLACK BLACK BLACK BLACK',
    0xC196: 'STEEL WHITE WHITE WHITE WHITE STEEL WHITE',
    0xC1CD: 'YELLOW GLASS GLASS GLASS GLASS YELLOW YELLOW YELLOW YELLOW YELLOW BLACK BLACK BLACK BLACK',
    0xC24B: 'YELLOW YELLOW YELLOW YELLOW YELLOW',
    0xC26C: 'WHITE WHITE GLASS GLASS BLACK GLASS GLASS WHITE WHITE WHITE WHITE WHITE BLACK BLACK BLACK BLACK',
    0xC2EC: 'WHITE WHITE WHITE WHITE WHITE',
    0xC311: 'GLASS SILVER GLASS SILVER SILVER SILVER SILVER SILVER SILVER BLACK SILVER BLACK BLACK BLACK BLACK'.replace('SILVER', 'STEEL'),
    0xC38C: 'STEEL STEEL STEEL STEEL STEEL',
    0xC3B1: 'RED GLASS GLASS RED RED BLACK RED RED RED BLACK GLASS BLACK BLACK GLASS BLACK BLACK RED BLACK BLACK BLACK BLACK',
    0xC44A: 'RED RED RED RED RED',
}


def level(v):
    return max(0, min(7, int(v * 7 / 255 + 0.5)))


def colours():
    """{index: (r, g, b)} with 3 bits each."""
    out = {}
    for i, (_, light, dark) in enumerate(MATERIALS):
        for s in range(8):
            out[8 * i + s] = tuple(level(d + (l - d) * s / 7) for l, d in zip(light, dark))
    for s in range(8):
        out[SKY + s] = tuple(level(a + (b - a) * s / 7) for a, b in zip(SKY_TOP, SKY_LOW))
    # 0xE3 is transparent on Layer 2
    return {i: (7, 0, 6) if c in ((7, 0, 6), (7, 0, 7)) else c for i, c in out.items()}


def paints():
    from models import models
    out = []
    found, types = models()
    done = []
    for t in range(0, 0xC0, 2):
        p = next(a for a, ts in types.items() if t in ts)
        if p in done:
            continue
        done.append(p)
        m = found[p]
        if p in PARTS:
            names = PARTS[p].split()
        else:
            rule = RULES.get(p, ROAD)
            names = [rule['L%d' % q[1]] if q[0] == 'line' else rule[q[1]] for q in m.parts]
        if len(names) != len(m.parts):
            sys.exit('%04X has %d parts, and %d materials' % (p, len(m.parts), len(names)))
        out.append((p, names))
    return out


def main():
    text = ['#include "view.h"\n', '/* Made by tools/art/paint.py: the material of each part of each model. */', 'const uint8_t paint_table[MOST_PARTS] = {']
    for p, names in paints():
        numbers = ['%d' % N[n] for n in names]
        text += ['    ' + ', '.join(numbers[i:i + 24]) + ',' for i in range(0, len(numbers), 24)]
    text.append('};\n')
    with open(os.path.join(TOP, 'src', 'view', 'paint.c'), 'w') as f:
        f.write('\n'.join(text))


if __name__ == '__main__':
    main()
