# Release Notes — world-conquest — Worldgroup 3.x NT Port (CHRCONQ.DLL)

## What's Fixed / New in This Release

- **New Worldgroup 3.x NT Port:** Added Worldgroup 3.x NT build (`CHRCONQ.DLL`, 40,960 B) with `CHRCONQ.H` and `wg3_compat.c`.

## DOS vs NT Behavioral & Compatibility Choices

- Uses standard Worldgroup 3.x `usroff()` / `uacoff()` and `nt/wg3_compat.c` (mapping legacy DOS Btrieve `opnbtv`/`qeqbtv`/`slobtv` calls to WG3 DFA `dfaOpen`/`dfaQueryEQ`/`dfaStepLO` and `rtihdlr` to `rtkick`) so the same game source builds cleanly for both DOS and NT.
- Original DOS byte-exact baseline remains frozen on the `byte-exact` tag/branch.

## Sysop Installation

1. Back up your existing module `.DLL`, `.MSG`/`.MCV`, and `.DAT` files.
2. Unzip the matching release package (`*-dos.zip` for MajorBBS 6.2 / Worldgroup 2 DOS, or `*-nt.zip` for Worldgroup 3.x NT) into your BBS server directory.
3. Run `CNF` / Worldgroup Configuration to verify module options and restart the BBS.
4. To reproduce the original unmodified shipping binary, check out the frozen `byte-exact` tag/branch in this Git repository.
