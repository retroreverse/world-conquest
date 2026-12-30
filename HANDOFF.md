# World Conquest 1.0a (The Major BBS 6 DOS) / world-conquest-dos: HANDOFF (2026-12-23)

**Status: byte-identical.** `CHRCONQ.DLL` is TLINK's own output, 37,525 bytes, `cmp -s` exit 0. No post-link step.
SHA-256, built and released: `0ca4ef21c3fbb6f6c4371ad26e42d398fe772cbab947a8982344e9a02b26708b`.

    python3 build.py          # deletes obj/, ref/ and the DLL, rebuilds everything, compares; exit 0 = identical
    python3 compare.py        # whole file against a fresh extraction, then segment by segment
    python3 tools/fdiff.py    # functions that differ (nothing when identical)

- Archive (only read): `2 Modules/Games/World Conquest/World Conquest 1.0a DOS.zip`, inner `CHRCONQ.ZIP`. The DLL there is
  dated 1994-03-04 and calls itself v1.0a; the `FILE_ID.DIZ` beside it says v1.0b, and the message file is of 1996-05-06.

## Files

- `SRC/CHRCONQ.C`, `SRC/CHRCONQ.DEF`: the game, one C file, no inline assembly.
- `SRC/LICTABLE.H`, `SRC/LICENSE.H`: the activation check (its table and its function), included by `CHRCONQ.C`.
  **Do not publish or commit them.** The same goes for `CHRCONQ.DLL`, `ref/` and `obj/` (vendor files).
- `prepare.py` (staging), `dos.py` (DOSBox runner), `ne.py` (NE reader). `obj/` holds the last build and the link map.
- `tools/dis.py` prints constants as they are: do not run it over the activation check (segment 2, 5E2C-60F8).

The message numbers (`CHRCONQ.H`) come from the release's `CHRCONQ.MSG`, through the SDK's `BBSMSX`.

## Toolchain

All vendor tools, run in DOSBox Staging from the read-only kit `research/point-patches-fromtag/work/td/build/drive`.

| | |
|---|---|
| Compiler | Borland C++ 3.1 `BCC.EXE` (`87c6dfbad817`), options of the SDK's `MAKDLL.CFG` (`prepare.py`, `CFG`) |
| Linker | TLINK 5.1 (`ab8b8b96c1bd`), `/Twd /s /n` |
| Start-up object | Phar Lap 286 `BC3\LIB\C0PHDLL.OBJ` (`6a22aed8ab93`), the vendor's own; no `C0WGDLL.OBJ` |
| Libraries | Phar Lap `PHAPI.LIB` (`9a3858381611`); Major BBS 6.2 `GALIMP.LIB` (`f2dbdf67b221`), `GSBLIMP.LIB` (`b2d1d7eba42b`) |
| SDK | The Major BBS 6.2 headers and `BBSMSX.EXE` (`dec916da1c16`) |

Flags: `-2 -P-c -d -mh! -h -Tt -O -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op`, plus warning switches and `-g255`.
`FPDMY` and `MATHH`, which BBSopoly needs, must be left out here: with them segment 1 is 1,652 bytes instead of 424.
Other Borland versions were not tried. The ten compiler warnings are `atol()` results stored in `int`.

## What is certain and what is not

The match proves code and data, not names, comments or layout. Two things follow the compiler: the uninitialised
variables are declared in reverse order of their addresses, and every branch of `play()` calls `outprf(usrnum)` itself.

## Found in the original, and kept (marked in the source where short)

- `reinforce` counts each country under the continent of the next one, and starts one entry before the game's countries.
- An attack with a country number out of range falls through to the "move armies after a conquest" case.
- `AD` (add armies) also updates the maps for a country number that was never set.
- `begin_game` shows the countries to all six seats, also the empty ones.
- `hang_up` does nothing for players of the first game (index 0 is taken for "no game").
- `is_won` tests `!status&LEFT`, which is always false; the PLAYING test does the work.

Not done: the DLL was not run on a BBS. Nothing outside this directory was changed, apart from scratch files. Nothing committed.
