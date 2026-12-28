#!/usr/bin/env python3
"""Paints the pictures over the original's: writes art/*/*.png. Then run tools/masks.py make.

The shapes come from the original in original/. What is here is how to colour them.
"""
import math
import os
import sys

from PIL import Image

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path[:0] = [os.path.join(TOP, 'tools', 'art'), os.path.join(TOP, 'tools', 'map')]
import paint                                                    # noqa: E402
from orig import GAME as M                                      # noqa: E402

SKY = paint.SKY + 7
HILL, PANEL = 200, 216
# 200 to 215: snow, rock, wood, each from dark to light. 216 to 255 without 227: the dashboard.
MORE = {
    200: (4, 4, 6), 201: (5, 6, 7), 202: (6, 7, 7), 203: (7, 7, 7),
    204: (2, 1, 3), 205: (3, 2, 4), 206: (4, 3, 5), 207: (5, 4, 5), 208: (6, 5, 6),
    209: (1, 2, 2), 210: (1, 3, 2), 211: (2, 4, 2), 212: (3, 5, 2), 213: (4, 6, 3), 214: (5, 5, 6), 215: (0, 0, 0),
    216: (0, 0, 0), 217: (0, 0, 1), 218: (1, 1, 2), 219: (1, 1, 1), 220: (2, 2, 2), 221: (2, 2, 3), 222: (3, 3, 4), 223: (4, 4, 5),
    224: (5, 5, 6), 225: (6, 6, 7), 226: (7, 7, 7), 228: (3, 2, 0), 229: (5, 3, 0), 230: (7, 5, 0), 231: (7, 7, 2),
    232: (2, 0, 0), 233: (4, 0, 0), 234: (6, 1, 0), 235: (7, 3, 1), 236: (0, 2, 0), 237: (0, 4, 1), 238: (0, 6, 2), 239: (4, 7, 3),
    240: (0, 1, 3), 241: (0, 2, 5), 242: (1, 4, 7), 243: (4, 6, 7), 244: (3, 0, 3), 245: (6, 1, 6), 246: (7, 4, 7), 247: (7, 6, 4),
    248: (2, 1, 0), 249: (4, 2, 1), 250: (6, 4, 2), 251: (7, 5, 3), 252: (1, 3, 1), 253: (2, 4, 1), 254: (3, 5, 1), 255: (4, 6, 2),
}
BLACK, INK = 216, [222, 223, 224, 225, 226]


def palette():
    c = paint.colours()
    c.update(MORE)
    return c


def bits(address, width, rows):
    """rows is the number of the row in memory of each row on the picture."""
    return [[M[address + r * width + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(8 * width)] for r in rows]


def mesh(b, x, y):
    """Is this pixel in an area of alternate pixels?"""
    h, w = len(b), len(b[0])
    good = n = 0
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            if 0 <= y + dy < h and 0 <= x + dx < w and (dx or dy):
                n += 1
                good += b[y + dy][x + dx] == b[y][x] ^ ((dx + dy) & 1)
    return good >= n - 1


def near(b, x, y, r=1):
    h, w = len(b), len(b[0])
    p = [b[j][i] for j in range(max(0, y - r), min(h, y + r + 1)) for i in range(max(0, x - r), min(w, x + r + 1))]
    return sum(p) / len(p)


def hills():
    b = bits(0x9800, 32, range(32))
    out = [[SKY] * 256 for _ in range(32)]
    for x in range(256):
        top = next((y for y in range(32) if b[y][x]), 31)
        for y in range(top, 32):
            light = near(b, x, y) + (0.15 if b[y][(x - 1) % 256] else 0)
            deep = y - top
            if y == 31:
                c = 209
            elif deep == 0:
                c = 203 if y < 18 else 208
            elif y < 11 + (x * 7 % 5) and deep < 9:         # snow on the high tops
                c = 200 + min(3, int(light * 4.2))
            elif y < 24 + (x * 5 % 4) - 2:
                c = 204 + min(4, int(light * 5.5))
            else:
                c = 209 + min(4, int(light * 4.5))
            out[y][x] = c
    return out


def panel():
    b = bits(0x8000, 32, [(y & 7) * 8 + (y >> 3) for y in range(64)])
    attribute = [[M[0x8800 + r * 32 + c] for c in range(32)] for r in range(8)]
    for y in range(64):                                     # most cells have black ink: turn them over
        for x in range(256):
            t = attribute[y >> 3][x >> 3]
            if not t & 7 or (t & 7, t >> 3 & 7) in ((2, 6), (1, 4)):
                b[y][x] ^= 1
    out = [[BLACK] * 256 for _ in range(64)]
    dials = ((99.5, 32), (156.5, 32))
    inside = [[min(math.hypot(x - cx, y - cy) for cx, cy in dials) < 19 for x in range(256)] for y in range(64)]
    grey = [[mesh(b, x, y) and not inside[y][x] for x in range(256)] for y in range(64)]
    for _ in range(2):                                      # and the last dots at the edge of each area
        grey = [[grey[y][x] or not inside[y][x] and (y in (0, 63) or near(b, x, y) < 0.7) and sum(grey[j][i] and b[j][i] == b[y][x]
                 for j in (y - 1, y + 1) for i in (x - 1, x + 1) if 0 <= j < 64 and 0 <= i < 256) > 0
                 and not any(b[j][i] == b[y][x] for j, i in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)) if 0 <= j < 64 and 0 <= i < 256)
                 for x in range(256)] for y in range(64)]
    for y in range(64):
        for x in range(256):
            t = attribute[y >> 3][x >> 3]
            ink, paper = t & 7, t >> 3 & 7
            if not ink or (ink, paper) in ((2, 6), (1, 4)):
                ink, paper = paper, ink
            on = b[y][x]
            if paper == 2:                                  # the row of lamps
                c = 230 + (y % 8 < 3) if on else 233 if y % 8 < 5 else 232
                if on and y % 8 in (7, 0):
                    c = 232
            elif paper == 1:
                c = 239 if on else 241
            elif ink == 7 and grey[y][x]:
                c = 222 if y in (0, 1) else 221 if y < 10 else 220 if y < 40 else 219
                if (x + 2 * y) % 7 == 0:
                    c = max(219, c - 1)
            elif not on:
                r = min(math.hypot(x - cx, y - cy) for cx, cy in dials)
                c = 217 if r < 22 else 218 if r < 24 else BLACK
                if 48 <= x < 72 and (3 < y < 25 or 34 < y < 57) or 184 <= x < 208 and (3 < y < 25 or 34 < y < 57):
                    c = 217
            else:
                c = {7: 226 if y % 8 < 4 else 225, 6: 231 if y % 16 < 8 else 230, 4: 238 if y % 8 < 5 else 237, 1: 242 if y < 5 else 241,
                     3: 246 if y % 8 < 4 else 245, 5: 243, 2: 234}.get(ink, 225)
                if ink == 7 and near(b, x, y) < 0.25:
                    c = 224
                a = math.degrees(math.atan2(y - 32, x - 99.5))
                r = math.hypot(x - 99.5, y - 32)
                if 19.5 < r < 24 and 25 < a < 100:          # too many revolutions
                    c = 234
            out[y][x] = c
    return out


def wheel():
    b = bits(0xF2CF, 10, range(32))
    out = [[BLACK] * 80 for _ in range(32)]
    for y in range(32):
        for x in range(80):
            if b[y][x]:
                if y < 7:
                    c = 231 if y < 4 else 230
                elif (x < 9 or x > 70) and y > 15:
                    c = 250 if near(b, x, y) > 0.9 else 249
                elif y > 26:
                    c = 222 if y < 29 else 221
                else:
                    c = 224 if y and not b[y - 1][x] else 222 if y < 31 and b[y + 1][x] else 220
            else:
                c = 248 if (x < 9 or x > 70) and y > 18 and near(b, x, y) > 0.5 else BLACK
            out[y][x] = c
    return out


MAP_ROWS = [(y & 7) * 6 + (y >> 3) if y < 48 else 48 + (y & 7) * 3 + ((y - 48) >> 3) for y in range(72)]
LABELS = ((72, 8, 104, 16), (168, 0, 232, 8), (18, 24, 78, 32), (144, 24, 176, 32), (86, 55, 152, 64))


def track_map():
    b = bits(0x6022, 32, MAP_ROWS)
    out = [[0] * 256 for _ in range(72)]
    for y in range(72):
        for x in range(256):
            label = any(l <= x < r and t <= y < u for l, t, r, u in LABELS)
            grass = 252 + min(3, y // 16)
            if label and near(b, x, y, 1) != 0.5 and not mesh(b, x, y):
                c = 231 if b[y][x] else 233
            elif mesh(b, x, y):
                c = grass
            elif b[y][x]:
                c = 251 if near(b, x, y, 2) > 0.8 else 226
            else:
                c = 220 if near(b, x, y, 1) < 0.35 else 219
            out[y][x] = c
    back = [None] * 72                                      # in the order of the original's memory
    for y, r in enumerate(MAP_ROWS):
        back[r] = out[y]
    return back, out


def save(path, rows):
    p = palette()
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette([v * 255 // 7 for i in range(256) for v in p.get(i, (7, 0, 6))])
    im.putdata([v for r in rows for v in r])
    path = os.path.join(TOP, path)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)
    return im


def write_palette():
    """gfx/palettes/game.nxp: RRRGGGBB, then the low bit of blue."""
    p, data = palette(), bytearray()
    for i in range(256):
        r, g, b = p.get(i, (7, 0, 6))
        data += bytes((r << 5 | g << 2 | b >> 1, b & 1))
    os.makedirs(os.path.join(TOP, 'gfx', 'palettes'), exist_ok=True)
    with open(os.path.join(TOP, 'gfx', 'palettes', 'game.nxp'), 'wb') as f:
        f.write(data)


def main():
    write_palette()
    natural = track_map()
    ims = [save('art/panel/panel.png', panel()), save('art/hills/hills.png', hills()), save('art/panel/wheel.png', wheel())]
    save('art/map/map.png', natural[0])
    ims.append(save('build/art/map.png', natural[1]))
    sheet = Image.new('RGB', (1024, 960))
    y = 0
    for im in ims:
        im = im.convert('RGB').resize((im.width * 4, im.height * 4), 0)
        sheet.paste(im, (0, y))
        y += im.height + 8
    sheet.save(os.path.join(TOP, 'build', 'art', 'sheet.png'))


if __name__ == '__main__':
    main()
