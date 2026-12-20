#!/usr/bin/env python3
"""Fail if the current branch modifies files that firmware PRs must not touch
(hardware documentation, schematic, BOM/README hardware tables are reviewed
by hand; the DX7 engine and host benchmark; third-party submodules).

  python3 firmware/tools/check_scope.py [--base origin/main]
"""
import argparse
import subprocess
import sys

PROTECTED = [
    "docs/pinout.md",
    "docs/hardware/",
    "docs/schematic/",
    "docs/images/",
    "docs/licensing.md",
    "host/bench/",
    "third_party/",
    "board/",
    "LICENSE",
]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", default="origin/main")
    args = ap.parse_args()
    root = subprocess.run(["git", "rev-parse", "--show-toplevel"], check=True,
                          capture_output=True, text=True).stdout.strip()
    merge_base = subprocess.run(["git", "merge-base", args.base, "HEAD"], check=True,
                                capture_output=True, text=True, cwd=root).stdout.strip()
    changed = subprocess.run(["git", "diff", "--name-only", merge_base], check=True,
                             capture_output=True, text=True, cwd=root).stdout.split()
    bad = [f for f in changed if any(f == p or f.startswith(p) for p in PROTECTED)]
    print(f"{len(changed)} file(s) changed since {args.base} ({merge_base[:10]})")
    for f in bad:
        print("FAIL: protected path modified:", f)
    if bad:
        return 1
    print("check_scope: no protected path modified")
    return 0


if __name__ == "__main__":
    sys.exit(main())
