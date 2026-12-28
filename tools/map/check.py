#!/usr/bin/env python3
"""Decodes every item of map.json and writes pictures and texts to build/map/out.

It stops when an item is outside the file or over another one, when a pointer
leads to nothing, or when a stream does not end where its item ends. Then it
names each range of the original's files that is in no item. usage: check.py [-q]
"""
import json
import os
import sys

from PIL import Image

from models import Model, pointer, TYPES
from orig import DISK, ENGINE, GAME, MUSIC, TOP

OUT = os.path.join(TOP, 'build', 'map', 'out')
ITEMS = json.load(open(os.path.join(TOP, 'tools', 'map', 'map.json')))
AT = {i['id']: i for i in ITEMS}
LETTERS = '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ .:,-!'
# What is in no item: code, and the variables among it.
REST = [
    (0x5DC0, 0x5EFC, 'code: title and options'), (0x6019, 0x6021, 'not used'), (0x6922, 0x6A82, 'code: the tour, and its pointers to the texts'),
    (0x7F3C, 0x7F44, 'not used'), (0x7FFB, 0x7FFF, 'not used'), (0x8900, 0x894A, 'code: start'), (0x8959, 0x9009, 'the picture of the view while it is drawn, and variables'),
    (0x90DA, 0x91FF, 'variables, among bytes that are not used'), (0x9500, 0x95FF, 'low bytes of the clip table, texts and variables in its holes'),
    (0x9600, 0x96FF, 'high bytes of the clip table, variables, product routines'), (0x97C0, 0x97C7, 'not used'),
    (0x9C00, 0xA419, 'points and the order of things while a view is drawn; code from 0x9E12: a pass, what is in view'),
    (0xA423, 0xA697, 'code: the car'), (0xA6A0, 0xAA37, 'code: the car; variables from 0xA949'), (0xB230, 0xB231, 'the end of the track'),
    (0xC4FB, 0xC509, 'patterns of the fill'), (0xC50A, 0xDF57, 'code: products, fill, cut, turn, points, faces, lines, sky, letters'),
    (0xE1F8, 0xE27B, 'code: start of a race'), (0xE296, 0xE2AD, 'code: start of a lap'), (0xE2FD, 0xE871, 'code: tilted sky, letters, cracks'),
    (0xE8B6, 0xE985, 'code: crash with a car, with a fence'), (0xE9CE, 0xEAF7, 'the end of the fences; code: gates'),
    (0xEB50, 0xEFA7, 'code: needles, ground under the car, loop'), (0xF030, 0xF23C, 'code: choice of gears'),
    (0xF437, 0xF475, 'colours of the choice of gears'), (0xF476, 0xF59B, 'code: score, lap, needles'),
    (0xF5BA, 0xFE07, 'code: replay, paths, challenge, messages; the replay is kept from 0xF71C on'),
    (0xFE22, 0xFEB4, 'code: keys and joysticks'), (0xFF41, 0xFF77, 'code: silence; the rest is not used'),
]


def fail(text):
    sys.exit('check.py: ' + text)


def owner(a):
    for i in ITEMS:
        if 'address' in i and not i['id'].startswith('music'):
            first = int(i['address'], 16)
            if first <= a < first + i['length']:
                return i['id']
    return None


def picture(i):
    a, w, h = int(i['address'], 16), i['width_bytes'], i['height']
    data = GAME[a:a + w * h]
    order = i['order']
    rows = list(range(h))
    if order == 'screen':
        rows = [(y & 7) * (h // 8) + (y >> 3) for y in range(h)]
    elif order != 'rows':
        rows = [(y & 7) * 6 + (y >> 3) if y < 48 else 48 + (y & 7) * 3 + ((y - 48) >> 3) for y in range(h)]
    im = Image.frombytes('1', (w * 8, h), b''.join(data[r * w:r * w + w] for r in rows))
    im.save(os.path.join(OUT, i['id'].replace('/', '-') + '.png'))


def text(i, out):
    a = int(i['address'], 16)
    end = a + i['length']
    for _ in range(i['count']):
        s = ''
        while True:
            c = GAME[a]
            k = c & 127
            if k >= (57 if i['font'] == 'large' else 54):
                fail('%s has the letter %d' % (i['id'], k))
            s += LETTERS[k] if k < len(LETTERS) else '<%d>' % k
            a += 1
            if c & 128:
                break
        out.write('%s: %s\n' % (i['id'], s))
    if a != end:
        fail('%s ends at %04X' % (i['id'], a))


def main():
    os.makedirs(OUT, exist_ok=True)
    used = bytearray(len(DISK))
    for i in ITEMS:
        for p in i['pieces']:
            if p['offset'] + p['length'] > len(DISK):
                fail(i['id'] + ' is outside the file')
            for o in range(p['offset'], p['offset'] + p['length']):
                if used[o]:
                    fail('%s is over another item at %d' % (i['id'], o))
                used[o] = 1
    with open(os.path.join(OUT, 'texts.txt'), 'w') as out:
        for i in ITEMS:
            if i['kind'] == 'picture':
                picture(i)
            elif i['kind'] == 'text':
                text(i, out)
            elif i['kind'] == 'model':
                a = int(i['address'], 16)
                if Model(a).end != a + i['length']:
                    fail(i['id'] + ' does not end where its item ends')
    for t in TYPES:
        if not (owner(pointer(t)) or '').startswith('models/') or int(AT[owner(pointer(t))]['address'], 16) != pointer(t):
            fail('type %02X leads to no model' % t)
    first = int(AT['track/pieces']['address'], 16)
    for n in range(AT['track/pieces']['count']):
        if GAME[first + 8 * n + 6] not in TYPES:
            fail('piece %d of the track has no such type' % n)
    if GAME[first + AT['track/pieces']['length'] + 1] != 0x80:
        fail('the track does not end after its item')
    for n in range(13):
        for a in (GAME.word(0x900A + 16 * n), GAME.word(0xE27C + 2 * n)):
            if owner(a) != 'path/traffic' or (a - 0x7282) % 9:
                fail('car %d starts at no node' % n)
    for n in range(25):
        a = GAME.word(0xEAF8 + 2 * n)
        if a != 0xB230 and (owner(a) != 'track/pieces' or (a - first) % 8):
            fail('gate %d leads to no piece' % n)
    for n in range(6):                          # the order lists, to their ends
        a = MUSIC.word(0xC821 + 2 * n)
        while MUSIC[a] != 0xFF:
            c = MUSIC[a]
            if c < 0x80:
                if c >= 35:
                    fail('order list %d asks for pattern %d' % (n, c))
                p = MUSIC[0xC7DB + c] | MUSIC[0xC7FE + c] << 8
                while MUSIC[p] != 0xFF:
                    c = MUSIC[p]
                    p += 2 if c < 0x7E or c == 0x7F else 4 if c == 0x7E or c >= 0xC0 and c != 0xC2 else 1
                a += 1
            else:
                a += 1 if 0x80 <= c < 0xC0 else 2
    bare = [a for a in range(GAME.first, GAME.last) if not used[GAME.where[a - GAME.first]]]
    for a in bare:
        if not any(x <= a <= y for x, y, _ in REST):
            fail('%04X is in no item, and nobody says what it is' % a)
    if '-q' not in sys.argv:
        print(len(ITEMS), 'items are right. In no item:')
        for x, y, what in REST:
            print('  HARD.DAT  %04X-%04X  %s' % (x, y, what))
        print('  MUSIC.DAT C0C0-D253  but for its items: code of the player, its variables, patterns and instruments')
        print('  ENGINE    EA60-EB27  code: the sound of the engine')
        print('  the disk  TRANSFER (code that copies MUSIC and ENGINE to bank 3), DISK and LOADER (BASIC), the directory, 0xE5 to the end')


if __name__ == '__main__':
    main()
