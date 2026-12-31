#!/bin/sh
# Builds and runs the host tests of the game rules, side by side, and checks the sounds.
set -e
cd "$(dirname "$0")/.."
mkdir -p build/tests
flags="-std=c++20 -fconstexpr-steps=200000000 -Wall -Wextra -Wno-format-extra-args -Wno-format-security -fsanitize=address,undefined -fno-sanitize-recover=all -g -Iinclude"
jobs=""
for file in src/world.cpp src/floor.cpp src/items.cpp src/box_game.cpp tests/test_world.cpp tests/test_run.cpp tests/test_prepare.cpp tests/test_levels.cpp tests/test_box.cpp; do
    clang++ $flags -c "$file" -o "build/tests/$(basename "$file" .cpp).o" &
    jobs="$jobs $!"
done
for job in $jobs; do wait "$job"; done
jobs=""
for test in test_world test_run test_prepare test_levels test_box; do
    (cd build/tests && clang++ $flags world.o floor.o items.o box_game.o $test.o -o $test && ./$test) &
    jobs="$jobs $!"
done
for job in $jobs; do wait "$job"; done
python3 -B tools/check_sounds.py
python3 -B tools/check_palettes.py
