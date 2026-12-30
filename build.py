#!/usr/bin/env python3
"""Unified build & byte-exact verification entry point.

Usage:
    python3 build.py                   # build & verify all configured targets
    python3 build.py --target dos      # build & verify DOS target(s) only
    python3 build.py --target nt       # build & verify NT target(s) only
    python3 build.py --target utils    # build & verify support utilities only
    BUILD_TARGET=nt python3 build.py   # environment variable override
"""
import argparse, os, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
TARGETS = {'dos': [('dos', '.', ['python3', 'orig_build.py'])], 'nt': [('nt-wg3', 'nt', ['python3', 'build.py'])], 'utils': []}

def run_cmd(label, rel_dir, cmd):
    cwd = ROOT / rel_dir
    print(f"=== [{label}] ({rel_dir}) -> {' '.join(cmd)} ===", flush=True)
    r = subprocess.run(cmd, cwd=cwd)
    if r.returncode != 0:
        print(f"FAIL [{label}] exit={r.returncode}", file=sys.stderr)
    return r.returncode

def main():
    ap = argparse.ArgumentParser(description="Build and verify unified MBBS/WG module")
    ap.add_argument("--target", default=os.environ.get("BUILD_TARGET", "all"),
                    choices=["all", "dos", "nt", "utils"])
    args = ap.parse_args()
    groups = ["dos", "nt", "utils"] if args.target == "all" else [args.target]
    rc = 0
    ran = 0
    for g in groups:
        for label, rel_dir, cmd in TARGETS.get(g, []):
            ran += 1
            res = run_cmd(label, rel_dir, cmd)
            if res != 0:
                rc = res
    if ran == 0:
        print(f"No targets configured for --target {args.target}")
    sys.exit(rc)

if __name__ == "__main__":
    main()
