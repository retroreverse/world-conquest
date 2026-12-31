#!/usr/bin/env python3
"""Cross-platform Worldgroup 3.x NT build (CHRCONQ.DLL) using Borland C++ 5.0 (BCC32 + TLINK32)."""
import os
import shutil, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / 'SRC'
OBJ = HERE / 'obj'
OUT = HERE / 'out'

DEDOS = Path(os.environ.get('RETRO_WORKSPACE', '.'))
BC = DEDOS / 'research/nt-gsbl/toolchain/BC5'
LINK_BC = DEDOS / 'research/nt-gsbl/toolchain/BC50'
WG3_INC = DEDOS / 'reconstructions/lord-nt-decomp/vendor/inc'
SDK_LIB = DEDOS / 'research/elwynor-rebuilds/ezeglobs/build/nt-sdk'

sys.path.insert(0, str(DEDOS / 'reconstructions/mutants-nt-decomp/build/whole-dll'))
import borland

SOURCES = ['CHRCONQ.C']
EXPORT_SYM = 'init__chrconq'
DLL_NAME = 'CHRCONQ.DLL'
EXTRA_INC = [ROOT / p for p in []]
CFLAGS = ['-c', '-3', '-Od', '-k-', '-a4', '-K', '-w-', '-DGCWINNT',
          '-DBTVFILE=DFAFILE', '-DMSGFILE=HMCVFILE',
          '-Dfar=', '-D_far=', '-D__far=', '-Dnear=', '-Dhuge=']

def main():
    for d in (OBJ, OUT):
        if d.exists():
            shutil.rmtree(d)
        d.mkdir(parents=True)
    inc_dirs = [HERE, SRC, *EXTRA_INC, WG3_INC, BC / 'INCLUDE']
    src_paths = [SRC / s for s in SOURCES] + [HERE / 'wg3_compat.c']
    borland.bcc32(src_paths, OBJ, CFLAGS, inc_dirs, str(OBJ / 'BCC32.LOG'))

    def_path = OBJ / (Path(DLL_NAME).stem + '.DEF')
    def_path.write_text(f'LIBRARY {Path(DLL_NAME).stem}\nEXPORTS\n    _{EXPORT_SYM} @1\n')

    libs = [LINK_BC / 'LIB/cw32mti.lib', LINK_BC / 'LIB/import32.lib',
            SDK_LIB / 'wgserver.lib', SDK_LIB / 'galgsbl.lib', SDK_LIB / 'galme.lib']
    objs = ([LINK_BC / 'LIB/c0d32.obj']
            + [OBJ / (Path(s).stem + '.obj') for s in SOURCES]
            + [OBJ / 'wg3_compat.obj'])
    out_dll = OUT / DLL_NAME
    rsp = OBJ / 'LINK.RSP'
    rsp.write_text(
        '-V3.10 -Tpd -ap -m -s -L' + borland.win(LINK_BC / 'LIB') + ' ' +
        '+'.join(map(borland.win, objs)) + ',' + borland.win(out_dll) + ',' +
        borland.win(OUT / (Path(DLL_NAME).stem + '.MAP')) + ',' +
        '+'.join(map(borland.win, libs)) + ',' + borland.win(def_path) + '\n')
    borland.tlink32(rsp, out_dll, str(OBJ / 'TLINK32.LOG'), clock=False)
    print(f'BUILT NT DLL: {out_dll} ({out_dll.stat().st_size} bytes)')
    return 0

if __name__ == '__main__':
    sys.exit(main())
