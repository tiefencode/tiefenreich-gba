#!/bin/sh
# Builds and runs the host tests of the game rules and checks the sounds.
set -e
cd "$(dirname "$0")/.."
mkdir -p build/tests
clang++ -std=c++20 -fconstexpr-steps=100000000 -Wall -Wextra -Wno-format-extra-args -Wno-format-security -fsanitize=address,undefined -g -Iinclude src/world.cpp tests/test_world.cpp -o build/tests/test_world
build/tests/test_world
python3 -B tools/check_sounds.py
