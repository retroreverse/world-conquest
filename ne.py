"""Minimal reader for 16-bit NE images: segments, relocations (chains expanded), entries, names."""
import struct
from pathlib import Path


class NE:
    WIDTH = {0: 1, 2: 2, 3: 4, 5: 2, 11: 6, 13: 4}

    def __init__(self, path):
        b = self.b = (path if hasattr(path, 'read_bytes') else Path(path)).read_bytes()
        u = lambda p: struct.unpack_from('<H', b, p)[0]
        h = self.h = struct.unpack_from('<I', b, 60)[0]
        assert b[h:h + 2] == b'NE'
        w = lambda p: u(h + p)
        pas = lambda p: b[p + 1:p + 1 + b[p]].decode('latin1')
        self.shift = w(0x32)
        self.mods = [pas(h + w(0x2a) + u(h + w(0x28) + i * 2)) for i in range(w(0x1e))]
        self.entries = {}; p = h + w(4); ordinal = 1
        while b[p]:
            count, seg = b[p], b[p + 1]; p += 2
            if not seg: ordinal += count; continue
            for _ in range(count):
                if seg == 255: es = b[p + 3]; off = u(p + 4); p += 6
                else: es = seg; off = u(p + 1); p += 3
                self.entries[ordinal] = (es, off); ordinal += 1
        self.names = []
        for start in (h + w(0x26), struct.unpack_from('<I', b, h + 0x2c)[0]):
            p = start
            while b[p]:
                s = pas(p); p += 1 + b[p]; self.names.append((s, u(p))); p += 2
        self.segs = []; self.rels = []
        for i in range(w(0x1c)):
            sector, length, flags, alloc = struct.unpack_from('<4H', b, h + w(0x22) + 8 * i)
            start = sector << self.shift; size = (length or 65536) if sector else 0
            self.segs.append(dict(n=i + 1, start=start, size=size, flags=flags, alloc=alloc,
                                  code=not flags & 1, data=b[start:start + size]))
            nrel = 0
            if flags & 0x100 and sector:
                p = start + size; nrel = u(p); p += 2
                for _ in range(nrel):
                    typ, fl, src, a, t = struct.unpack_from('<BBHHH', b, p); p += 8
                    kind = fl & 3
                    if kind == 0:
                        target = ('int',) + (self.entries[t] if a & 255 == 255 else (a & 255, t))
                    elif kind == 1: target = ('imp', self.mods[a - 1], t)
                    elif kind == 2: target = ('impname', self.mods[a - 1], pas(h + w(0x2a) + t))
                    else: target = ('os', a, t)
                    at = src; seen = set()
                    while True:
                        assert at not in seen
                        seen.add(at)
                        self.rels.append(dict(seg=i + 1, off=at, type=typ & 15, add=bool(fl & 4), target=target))
                        if fl & 4: break
                        nxt = u(start + at)
                        if nxt == 0xffff: break
                        at = nxt
            self.segs[-1]['nrel'] = nrel
