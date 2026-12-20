#!/usr/bin/env python3
"""Build and run the host unit tests in tests/host with the host C compiler
(cc, or $CC). These test the hardware-independent platform code."""
import os
import shlex
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
FW = os.path.dirname(HERE)

TESTS = {
    "test_memmap": ["tests/host/test_memmap.c", "Platform/Src/platform_memmap.c"],
    "test_fault_record": ["tests/host/test_fault_record.c", "Platform/Src/platform_fault_record.c"],
}
CFLAGS = ["-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-Wconversion",
          "-Wno-sign-conversion", "-fsanitize=undefined,address", "-IPlatform/Inc"]


def main():
    cc = shlex.split(os.environ.get("CC", "cc"))
    status = 0
    with tempfile.TemporaryDirectory() as tmp:
        for name, srcs in TESTS.items():
            exe = os.path.join(tmp, name)
            cmd = cc + CFLAGS + [os.path.join(FW, s) for s in srcs] + ["-o", exe]
            cmd = [c.replace("-IPlatform/Inc", "-I" + os.path.join(FW, "Platform/Inc")) for c in cmd]
            print("build:", name)
            subprocess.run(cmd, check=True)
            r = subprocess.run([exe])
            if r.returncode != 0:
                status = 1
    return status


if __name__ == "__main__":
    sys.exit(main())
