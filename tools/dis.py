"""Disassemble a code segment of a DLL, with relocations by name:  dis.py DLL SEG [START END]

objdump (16-bit) does the decoding.  Imported ordinals are named from the SDK import libraries."""
import os
import re, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from ne import NE
LIBS = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/point-patches-fromtag/work/td/build/drive/BBSV6/DLIB'


def imports():
    """Ordinals of the import libraries: the IMPDEF records say name, module and ordinal."""
    names = {}
    for lib in ('GALIMP.LIB', 'GSBLIMP.LIB'):
        b = (LIBS / lib).read_bytes()
        for m in re.finditer(rb'\x88..\x00\xa0\x01\x01', b, re.S):
            p = m.end(); n = b[p]; name = b[p + 1:p + 1 + n].decode('latin1'); p += 1 + n
            n = b[p]; mod = b[p + 1:p + 1 + n].decode('latin1'); p += 1 + n
            names[mod.split('.')[0], b[p] | b[p + 1] << 8] = name
    return names


def listing(path, seg, start=0, end=None):
    ne, names = NE(path), imports()
    s = ne.segs[seg - 1]; d = bytearray(s['data']); at = {}
    for r in ne.rels:
        if r['seg'] != seg: continue
        w = NE.WIDTH[r['type']]
        for i in range(w): d[r['off'] + i] = 0
        t = r['target']
        if t[0] == 'int': n = f'S{t[1]}:{t[2]:04X}' if r['type'] != 2 else f'seg S{t[1]}'
        elif t[0] == 'imp': n = names.get((t[1], t[2]), f'{t[1]}.{t[2]}') + (' seg' if r['type'] == 2 else '')
        elif t[0] == 'impname': n = t[2]
        else: n = 'fixup'
        at[r['off']] = n
    end = end or len(d)
    def decode(lo, hi):
        with tempfile.NamedTemporaryFile() as f:
            f.write(d); f.flush()
            out = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i8086', '-M', 'intel', '-z', '-w',
                                  f'--start-address={lo}', f'--stop-address={hi}', f.name],
                                 capture_output=True, text=True).stdout
        for line in out.splitlines():
            m = re.match(r'\s*([0-9a-f]+):\t([0-9a-f ]+?)\s*\t(.*)', line)
            if not m: continue
            a = int(m[1], 16); n = len(m[2].split())
            notes = [at[a + i] for i in range(n) if a + i in at]
            yield a, n, re.sub(r'\s+', ' ', m[3]).strip(), ' '.join(notes)

    rows, pos, tables = [], start, {}
    while pos < end:
        for row in decode(pos, end):
            a, n, text, note = row
            if a in tables: break
            rows.append(row); pos = a + n
            m = re.match(r'jmp WORD PTR cs:\[(?:bx|di|si)([+-])0x([0-9a-f]+)\]', text)
            if m: tables[int(m[1] + m[2], 16) & 0xffff] = a
        if pos in tables:       # a switch table: words that point back into the function
            jump, low = tables[pos], pos
            word = lambda p: d[p] | d[p + 1] << 8
            while pos + 1 < end and jump - 0x800 < word(pos) < low and pos - low < 256 \
                    and not (d[pos] == 0xC8 and d[pos + 3] == 0) and d[pos:pos + 3] != b'\x55\x8b\xec':
                rows.append((pos, 2, f'dw 0x{word(pos):x}', '')); pos += 2
            if pos == low: rows.append((pos, 1, f'db 0x{d[pos]:x}', '')); pos += 1
        elif pos < end: pos = end
    return rows


if __name__ == '__main__':
    a = sys.argv
    for off, n, text, note in listing(a[1], int(a[2]), *(int(x, 16) for x in a[3:5])):
        print(f'{off:04x} {text}' + (f'   ; {note}' if note else ''))
