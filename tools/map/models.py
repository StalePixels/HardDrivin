"""Decodes the models: vertices, faces and lines."""
from orig import GAME as M

TYPES = range(0, 0xC0, 2)
# A group of vertices is one corner and its mirror images. Bit, then the signs of x, y and z, in the order that they are made.
SIGNS = ((0, 1, 1, 1), (1, -1, 1, 1), (3, -1, -1, 1), (2, 1, -1, 1), (6, 1, -1, -1), (7, -1, -1, -1), (5, -1, 1, -1), (4, 1, 1, -1))


class Model:
    """radius, flat (seen from above only), shift, points [(x, y, z)], faces and lines in their order."""

    def __init__(self, address):
        a = self.address = address
        self.radius, b = M[a], M[a + 1]
        self.flat, self.shift = b >> 7, (b & 127) - 1
        a += 2
        self.points, self.groups = [], []
        while M[a]:
            flags, x, y, z = M[a], M.signed(a + 1), M.signed(a + 2), M.signed(a + 3)
            self.groups.append((flags, x, y, z))
            self.points += [(sx * x, sy * y, sz * z) for bit, sx, sy, sz in SIGNS if flags >> bit & 1]
            a += 4
        a += 1
        self.points_end = a
        self.parts = []                 # ('face', pattern, [points]) or ('line', with the face before it, colour, [points])
        while M[a]:
            h, n = M[a], M[a] & 15
            at = [M[a + 1 + i] for i in range(n)]
            if any(p % 5 for p in at) or any(p // 5 >= len(self.points) for p in at) or not n:
                raise ValueError('%04x: part at %04x leads to no point: %02x %s' % (address, a, h, at))
            at = [p // 5 for p in at]
            self.parts.append(('line', h >> 6 & 1, h >> 4 & 3, at, a) if h & 128 else ('face', h >> 4 & 7, 0, at, a))
            a += 1 + n
        self.end = a + 1


def pointer(t):
    return M.word(0x9700 + t)


def models():
    """{address: Model}, and the types of each."""
    out, types = {}, {}
    for t in TYPES:
        p = pointer(t)
        types.setdefault(p, []).append(t)
        if p not in out:
            out[p] = Model(p)
    return out, types


if __name__ == '__main__':
    found, types = models()
    last = None
    for p in sorted(found):
        m = found[p]
        gap = '' if last in (None, p) else '  after a gap of %d' % (p - last)
        print('%04x-%04x types %s radius %d shift %d%s: %d points, %d faces, %d lines%s' % (
            p, m.end, ' '.join('%02x' % t for t in types[p]), m.radius, m.shift, ' flat' if m.flat else '', len(m.points),
            sum(q[0] == 'face' for q in m.parts), sum(q[0] == 'line' for q in m.parts), gap))
        last = m.end
