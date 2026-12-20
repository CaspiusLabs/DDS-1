#!/usr/bin/env sh
# Clean build test: configure and build Debug and Release from scratch, then
# run all host-side validation. Run from anywhere:
#
#   firmware/tools/clean_build_test.sh
#
# Requires cmake >= 3.22, ninja, arm-none-eabi-gcc, python3 and a host cc.
set -eu

FW="$(cd "$(dirname "$0")/.." && pwd)"
cd "$FW"

arm-none-eabi-gcc --version | head -n 1
cmake --version | head -n 1

for preset in debug release; do
  echo "=== $preset: clean configure and build"
  rm -rf "build/$preset"
  cmake --preset "$preset"
  cmake --build --preset "$preset"
  ctest --preset "$preset"
  for ext in elf hex bin map; do
    test -s "build/$preset/dds1_firmware.$ext" || { echo "missing dds1_firmware.$ext"; exit 1; }
  done
done

if git -C "$FW" rev-parse --verify -q origin/main >/dev/null; then
  python3 tools/check_scope.py --base origin/main
fi

echo "=== clean build test passed"
