#!/usr/bin/env bash
# Kinematics, camera, layout, collision and clip checks. No editor is launched.
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
dest=Saved/Tests
mkdir -p "$dest"
for test in Movement Footwork Boundary Camera Court Attention; do
    printf '\n-- %s --\n' "$test"
    "${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -pedantic "Tests/$test.cpp" -o "$dest/$test"
    "$dest/$test" 2>&1 | tee "$dest/$test.txt"
done
printf '\nAll six portable suites passed. These checks do not start Unreal Engine.\n'

