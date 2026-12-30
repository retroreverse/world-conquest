"""Clean build of CHRCONQ.DLL (World Conquest 1.0a, for The Major BBS 6 DOS), then the comparison.

    python3 build.py        # exit 0 only if the DLL is byte-identical

Deletes obj/, ref/ and CHRCONQ.DLL, stages everything again (prepare.py), then in headless DOSBox Staging: BBSMSX,
BCC, TLINK.  TLINK's output is the DLL; nothing is changed after the link and nothing is taken from the original DLL.
"""
import shutil, subprocess, sys
from hashlib import sha256
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import dos, prepare

HERE, OBJ = prepare.HERE, prepare.OBJ
TOOLS = {'BC31/BIN/BCC.EXE': '87c6dfbad817', 'BC31/BIN/TLINK.EXE': 'ab8b8b96c1bd', 'BBSV6/BBSMSX.EXE': 'dec916da1c16',
         'RUN286/BC3/LIB/C0PHDLL.OBJ': '6a22aed8ab93', 'RUN286/BC3/LIB/PHAPI.LIB': '9a3858381611',
         'BBSV6/DLIB/GALIMP.LIB': 'f2dbdf67b221', 'BBSV6/DLIB/GSBLIMP.LIB': 'b2d1d7eba42b'}


def main():
    out = HERE / prepare.DLL
    out.unlink(missing_ok=True)
    for d in (OBJ, prepare.REF): shutil.rmtree(d, ignore_errors=True)
    OBJ.mkdir()
    for tool, sha in TOOLS.items():
        assert sha256((dos.KIT / tool).read_bytes()).hexdigest().startswith(sha), f'{tool} is not the expected file'
    prepare.main()
    rc = dos.run(OBJ, 'RUN.BAT')
    for d in OBJ.glob('xdg-*'): shutil.rmtree(d)
    bad = rc != 0
    for o in prepare.OBJECTS:
        lines = (OBJ / f'{o}.LOG').read_text('latin1').splitlines()
        errors = [l for l in lines if l.startswith(('Error', 'Fatal'))]
        warnings = [l for l in lines if l.startswith('Warning')]
        made = (OBJ / f'{o}.OBJ').exists()
        bad |= bool(errors) or not made
        print(f'{o}: {len(errors)} errors, {len(warnings)} warnings, object {"made" if made else "MISSING"}')
        for l in errors + warnings: print('   ', l)
    link = (OBJ / 'LINK.LOG').read_text('latin1') if (OBJ / 'LINK.LOG').exists() else 'Error: not run'
    for l in link.splitlines():
        if 'rror' in l or 'arning' in l: print('TLINK:', l)
    if bad or not (OBJ / 'LINK.OK').exists(): print('build failed'); return 1
    shutil.copyfile(OBJ / prepare.DLL, out)
    return subprocess.run([sys.executable, '-B', str(HERE / 'compare.py')]).returncode


if __name__ == '__main__':
    sys.exit(main())
