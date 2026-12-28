"""The original's memory as the game has it, and where each byte is in the file.

HARD.DAT is at 0x5DC0, MUSIC.DAT at 0xC0C0 in RAM bank 3, ENGINE at 0xEA60 in the same bank.
"""
import os

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FILE = os.path.join(TOP, 'original', "Hard Drivin'.dsk")
DISK = open(FILE, 'rb').read()
RESERVED = 1                                    # tracks before the directory
SECTOR = 512
BLOCK = 1024


def place(n):
    """Offset in the file of byte n of the disk, from the first block on."""
    track, rest = divmod(n, 9 * SECTOR)
    return 256 + (track + RESERVED) * (9 * SECTOR + 256) + 256 + rest


def directory():
    """{name: [offset of each 128-byte record]}, with the +3DOS headers."""
    files = {}
    for n in range(64):
        e = DISK[place(n * 32):place(n * 32) + 32]
        if e[0] > 15:
            continue
        name = bytes(c & 127 for c in e[1:9]).decode().strip() + '.' + bytes(c & 127 for c in e[9:12]).decode().strip()
        files.setdefault(name, {})[e[12]] = (e[15], [b for b in e[16:32] if b])
    out = {}
    for name, parts in files.items():
        out[name] = [place(blocks[r // 8] * BLOCK + r % 8 * 128) for _, (count, blocks) in sorted(parts.items()) for r in range(count)]
    return out


FILES = directory()


class Memory:
    """One file of the disk at its address: bytes, words and places."""

    def __init__(self, name, address):
        records = FILES[name]
        head = DISK[records[0]:records[0] + 128]
        self.name, self.first = name, address
        self.length = head[16] + 256 * head[17]
        self.last = address + self.length
        self.where = [o + i for o in records[1:] for i in range(128)][:self.length]
        self.data = bytes(DISK[o] for o in self.where)

    def __getitem__(self, a):
        if isinstance(a, slice):
            return self.data[a.start - self.first:a.stop - self.first]
        return self.data[a - self.first]

    def word(self, a):
        return self[a] | self[a + 1] << 8

    def signed(self, a):
        return (self[a] ^ 128) - 128

    def sword(self, a):
        return (self.word(a) ^ 0x8000) - 0x8000

    def pieces(self, a, length):
        """[(offset in the file, length)] of a range of memory."""
        out = []
        for o in self.where[a - self.first:a - self.first + length]:
            if out and out[-1][0] + out[-1][1] == o:
                out[-1][1] += 1
            else:
                out.append([o, 1])
        return out


GAME = Memory('HARD.DAT', 0x5DC0)
MUSIC = Memory('MUSIC.DAT', 0xC0C0)
ENGINE = Memory('ENGINE.', 0xEA60)
