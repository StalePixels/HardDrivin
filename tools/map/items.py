#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the original, with its place in the file. docs/map.md explains them."""
import json
import os

from models import models
from orig import ENGINE, GAME, MUSIC, TOP

items = []


def add(m, name, kind, a, end, **more):
    items.append(dict(id=name, kind=kind, address='0x%04X' % a, length=end - a,
                      pieces=[{'file': 1, 'offset': o, 'length': n} for o, n in m.pieces(a, end - a)], **more))


def text_end(a, count=1):
    while count:
        count -= GAME[a] >> 7
        a += 1
    return a


TEXTS = [  # address, how many texts one after the other, name, font
    (0x5EFD, 7, 'credits', 'small'), (0x5FD1, 4, 'controls', 'small'), (0x6A83, 1, 'story1', 'small'), (0x6B53, 1, 'story2', 'small'),
    (0x6C52, 1, 'story3', 'small'), (0x7F45, 11, 'challenge', 'small'), (0x894B, 2, 'panel', 'small'), (0x952B, 1, 'start', 'large'),
    (0x953C, 1, 'auto', 'large'), (0x956B, 1, 'noshift', 'small'), (0x9573, 1, 'stick', 'large'), (0x9578, 1, 'offroad', 'large'),
    (0x959B, 1, 'last', 'small'), (0x9632, 1, 'replay', 'large'), (0x966B, 1, 'begin', 'large'), (0x97C8, 3, 'gate', 'large'),
    (0xA41A, 1, 'over', 'large'), (0xE2AE, 6, 'race', 'large'), (0xEB2A, 2, 'laps', 'small'), (0xF23D, 7, 'gears', 'small'),
    (0xF284, 2, 'manual', 'small'), (0xF290, 9, 'boxes', 'large'), (0xFE08, 1, 'challenger', 'small'), (0xFE14, 1, 'won', 'large'), (0xFE1D, 1, 'beat', 'small'), (0xFECD, 2, 'side', 'small'),
    (0xFEEE, 3, 'options', 'small'), (0xFF2F, 1, 'cursor', 'small'),
]
TABLES = [
    ('play/cars', 'table', 0x900A, 13, 16, 'node, phase, speed, type, lane; the rest is not used'),
    ('play/rise', 'table', 0x916A, 6, 1, 'the height of each type from 0xA8 on, less 256'),
    ('maths/squares', 'table', 0x9200, 256, 1, 'quarter squares for signed products'), ('maths/sine', 'table', 0x9300, 256, 1, '127 * sine'),
    ('maths/roots', 'table', 0x9400, 256, 1, 'square roots'),
    ('models/types', 'words', 0x9700, 96, 2, 'the model of each type'), ('play/top', 'words', 0xA698, 4, 2, 'the top speed of each gear'),
    ('play/lengths', 'words', 0xC46F, 21, 2, 'half the length of each kind of piece'), ('play/widths', 'words', 0xC499, 21, 2, 'half the width'),
    ('play/slopes', 'table', 0xC4C3, 14, 4, 'rise, 0, height in the middle'), ('play/firstnodes', 'words', 0xE27C, 13, 2, 'where each car starts'),
    ('play/cracks', 'table', 0xE872, 17, 4, 'x, y, x, y of the lines of a broken windscreen, then 0'),
    ('play/fences', 'table', 0xE986, 9, 8, 'x from, x to, z from, z to, in words, then 0x8000'),
    ('play/gates', 'words', 0xEAF8, 25, 2, 'the first piece of the track of each gate'),
    ('play/lean', 'table', 0xEFA8, 52, 2, 'pitch and roll on a slope, for each quarter turn'),
    ('play/leanturn', 'table', 0xF010, 8, 4, 'pitch and roll in a banked turn, by eighths'),
    ('panel/marker', 'words', 0xF59C, 15, 2, 'the pixels of the steering marker'), ('play/turns', 'table', 0xFEB5, 6, 4, 'half the angle, 0, radius'),
]
PICTURES = [
    ('panel/panel', 0x8000, 32, 64, 'screen'), ('hills/hills', 0x9800, 32, 32, 'rows'), ('map/map', 0x6022, 32, 72, '8 rows of pixels of 6 rows of letters, then 8 of 3'),
    ('panel/wheel', 0xF2CF, 10, 32, 'rows'),
]


def build():
    for name, m in (('HARD', GAME), ('MUSIC', MUSIC), ('ENGINE', ENGINE)):
        o = m.where[0] - 128
        items.append(dict(id='disk/' + name.lower(), kind='header', length=128, pieces=[{'file': 1, 'offset': o, 'length': 128}]))
    for a, n, name, font in TEXTS:
        add(GAME, 'text/' + name, 'text', a, text_end(a, n), count=n, font=font)
    for name, kind, a, count, size, what in TABLES:
        add(GAME, name, kind, a, a + count * size, count=count, size=size, what=what)
    for name, a, w, h, order in PICTURES:
        add(GAME, name, 'picture', a, a + w * h, width_bytes=w, height=h, order=order)
    add(GAME, 'panel/colours', 'attributes', 0x8800, 0x8900, width=32, height=8)
    add(GAME, 'panel/wheelcolours', 'attributes', 0xF40F, 0xF40F + 40, width=10, height=4)
    add(GAME, 'font/small', 'font', 0xDF58, 0xE030, count=54, size=4, what='two rows in a byte, the upper one in the low half')
    add(GAME, 'font/large', 'font', 0xE030, 0xE1F8, count=57, size=8)
    add(GAME, 'path/champion', 'path', 0x6D60, 0x7282, count=146)
    add(GAME, 'path/traffic', 'path', 0x7282, 0x7F3C, count=362)
    add(GAME, 'track/pieces', 'track', 0xAA38, 0xB230, count=255)
    found, types = models()
    for a, m in sorted(found.items()):
        add(GAME, 'models/%02x' % types[a][0], 'model', a, m.end, types=['%02X' % t for t in types[a]])
    add(MUSIC, 'music/tunes', 'words', 0xC821, 0xC82D, count=6, what='three order lists for each of the two tunes')
    add(MUSIC, 'music/patterns', 'table', 0xC7DB, 0xC821, count=35, what='low bytes of the places of the patterns, then the high bytes')
    add(MUSIC, 'music/notes', 'words', 0xCA3A, 0xCAE4, count=85, what='the period of each note')


def main():
    build()
    items.sort(key=lambda i: i['pieces'][0]['offset'])
    with open(os.path.join(TOP, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')


if __name__ == '__main__':
    main()
