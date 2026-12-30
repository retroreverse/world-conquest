"""Function by function, compare code segment 2 of the built CHRCONQ.DLL with the released one.

    fdiff.py              table of functions that differ
    fdiff.py NAME ...     differences of those functions

Functions of the built DLL come from the link map; the reference is split at its prologues.
Addresses, branch targets and relocated fields are normalised.  Constants of the activation check are not shown."""
import difflib, re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from dis import listing
HERE = Path(__file__).resolve().parents[1]; sys.argv.insert(1, '2')
HIDDEN = '_make_code'


def publics(seg):
    out = {}
    for line in (HERE / 'obj/CHRCONQ.MAP').read_text('cp437').splitlines():
        m = re.match(r'\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(?:idle\s+|res\s+)?(\S+)\s*$', line)
        if m and int(m[1], 16) == seg: out[int(m[2], 16)] = m[3]
    return out


def split(rows, starts):
    funcs, cur = [], None
    for r in rows:
        if r[0] in starts: cur = []; funcs.append(cur)
        if cur is not None: cur.append(r)
    return funcs


def norm(f):
    base, out = f[0][0], []
    for off, n, text, note in f:
        m = re.fullmatch(r'(j\w+|call|loop\w*|dw) 0x([0-9a-f]+)', text)
        if m:
            t = int(m[2], 16)
            inside = base <= t <= f[-1][0]
            text = f'{m[1]} +{t - base:04x}' if inside and m[1] != 'call' else f'{m[1]} far'
        text = re.sub(r'(ds:|push |,|cs:\[bx[+-])0x([0-9a-f]{3,4})\b(?=\]?$|,)', r'\1#\2', text)
        out.append(text + (' ; ' + note if note else ''))
    return out


def locals_map(a, b):
    """{offset in b: offset in a} when the functions differ in the places of local variables only."""
    if len(a) != len(b): return None
    pair = {}
    for x, y in zip(a, b):
        p, q = (re.findall(r'\[bp(?:\+si|\+di)?-0x([0-9a-f]+)\]', l) for l in (x, y))
        blank = lambda l: re.sub(r'(\[bp(?:\+si|\+di)?)-0x[0-9a-f]+\]', r'\1-]', l)
        if blank(x) != blank(y) or len(p) != len(q): return None
        for m, n in zip(p, q):
            if pair.setdefault(n, m) != m: return None
    return {int(k, 16): int(v, 16) for k, v in sorted(pair.items(), key=lambda t: int(t[0], 16))}


def shape(lines):
    return [re.sub(r'\+[0-9a-f]{4}$', '+', re.sub(r'#[0-9a-f]+|S\d+:[0-9A-F]+', '#', l)) for l in lines]


# where the functions of the released DLL start
STARTS = [0x0000, 0x0157, 0x0410, 0x38f9, 0x39c9, 0x3aa9, 0x3b3e, 0x3c65, 0x3d26, 0x3f2f, 0x400c, 0x4081, 0x40b2, 0x40ca,
          0x412d, 0x416b, 0x5c61, 0x5e2c, 0x60f9, 0x618f, 0x6258]


def functions(path, starts):
    return [listing(path, 2, a, b) for a, b in zip(starts, starts[1:])]


def main():
    names = publics(2); own = sorted(names)
    fr = functions(HERE / 'ref/CHRCONQ.DLL', STARTS)
    size = len(__import__('ne').NE(HERE / 'CHRCONQ.DLL').segs[1]['data'])
    fo = functions(HERE / 'CHRCONQ.DLL', own + [size])
    assert len(fo) == len(fr)
    total = lambda f: f[-1][0] + f[-1][1] - f[0][0]
    for x, y, start in zip(fr, fo, own):
        name = names[start]; a, b = norm(x), norm(y)
        if a == b: continue
        if len(sys.argv) == 2:
            m = locals_map(shape(a), shape(b))
            print(f'{name:16} ref {x[0][0]:04x} size {total(x)}, built {start:04x} size {total(y)}'
                  + (' locals (built:ref) ' + ' '.join(f'{k:x}:{v:x}' for k, v in m.items()) if m else ''))
        elif name in sys.argv[2:]:
            print(f'=== {name}')
            if name == HIDDEN:
                hide = lambda ls: [re.sub(r'^(add dl,|mov bx,|imul \w+,\w+,).*', r'\1?', l) for l in ls]
                a, b = hide(a), hide(b)
            for l in difflib.unified_diff(shape(a), shape(b), 'ref', 'built', lineterm='', n=3): print(l)


if __name__ == '__main__':
    main()
