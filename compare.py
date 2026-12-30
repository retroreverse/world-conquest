"""Compare the built CHRCONQ.DLL with the original, segment by segment.

    python3 compare.py      exit 0 only when byte-identical to a fresh extraction from the release archive
"""
import subprocess, sys, tempfile
from hashlib import sha256
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import prepare
from ne import NE


def diff(x, y): return sum(p != q for p, q in zip(x, y)) + abs(len(x) - len(y))


def table(ne, s):
    """The segment's stored relocation table, count word included."""
    p = s['start'] + s['size']
    return ne.b[p:p + 2 + 8 * s['nrel']] if s['nrel'] else b''


def main():
    built = prepare.HERE / prepare.DLL
    with tempfile.TemporaryDirectory(dir=prepare.OBJ) as d:
        fresh = Path(d) / prepare.DLL
        fresh.write_bytes(prepare.member(prepare.DLL))
        rc = subprocess.run(['cmp', '-s', str(fresh), str(built)]).returncode
        A, B = NE(fresh), NE(built)
    for tag, n in (('original', A), ('built', B)):
        print(f'{tag:8} {len(n.b)} bytes  sha256 {sha256(n.b).hexdigest()}')
    assert sha256(A.b).hexdigest() == prepare.SHA, 'not the original DLL'
    first = lambda n: min(s['start'] for s in n.segs if s['size'])
    print(f'header and NE tables: {diff(A.b[:first(A)], B.b[:first(B)])} of {first(A)} bytes differ')
    print('seg kind    size(o/b)   data-diff  relocs(o/b)  reloc-diff')
    differing = 0
    for a, b in zip(A.segs, B.segs):
        d, r = diff(a['data'], b['data']), diff(table(A, a), table(B, b))
        differing += bool(d or r or a['flags'] != b['flags'] or a['alloc'] != b['alloc'])
        print(f'{a["n"]:3} {"code" if a["code"] else "data"} {a["size"]:6}/{b["size"]:<6} {d:9}  '
              f'{a["nrel"]:5}/{b["nrel"]:<5} {r:9}')
    print(f'segments {len(A.segs)}/{len(B.segs)}, {differing} differing; '
          f'relocation records {sum(s["nrel"] for s in A.segs)}/{sum(s["nrel"] for s in B.segs)}')
    print(f'cmp -s exit {rc}: ' + ('IDENTICAL' if rc == 0 else 'DIFFERENT'))
    return rc


if __name__ == '__main__':
    sys.exit(main())
