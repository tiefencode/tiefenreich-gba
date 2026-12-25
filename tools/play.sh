#!/bin/sh
# Plays the built ROM from title to ending in a background mGBA and reports load and missed frames.
# The player's hearts are refilled on the way: the run checks flow and speed, not balance.
# Usage: tools/play.sh <empty output folder>
set -e
cd "$(dirname "$0")/.."
out="$(cd "$1" && pwd)/"
# Built apart, so the ROM the developer may be playing stays untouched
probe=tiefenreich-gba-probe
make -j8 BUILD=build-probe TARGET=$probe USERFLAGS="-DBN_CFG_SPRITES_MAX_SORT_LAYERS=128 -DBN_CFG_AUDIO_MAX_SOUND_CHANNELS=8 -DPROBE" > "$out/build.txt" 2>&1
cp $probe.gba "$out/play.gba"
symbols="$(/opt/devkitpro/devkitARM/bin/arm-none-eabi-nm $probe.elf)"
address() { echo "$symbols" | awk -v name="$1" '$3 == name { print "0x" $1 }'; }
[ -n "$(address probe)" ] || { echo "the build has no probe"; exit 1; }
[ -n "$(address _ZN4game12_GLOBAL__N_1L9walk_mapsE)" ] || { echo "the build has no walk maps"; exit 1; }
mkdir -p build/tests
clang++ -std=c++20 -Iinclude tools/offsets.cpp -o build/tests/offsets
{
    echo "local dir, game, probe = \"$out\", $(address _ZZ4mainE4game), $(address probe)"
    echo "local at = { $(build/tests/offsets) }"
    echo "local walk_maps = $(address _ZN4game12_GLOBAL__N_1L9walk_mapsE)"
    echo "local channels, bank = $(address mm_mix_channels), $(address bn_audio_soundbank_bin)"
    echo "local hurt_sounds = { $(python3 -B tools/sound_ranges.py build-probe player_hurt) }"
    cat tools/play.lua
} > "$out/run.lua"
open -g -n -a mGBA --args -C videoSync=0 -C audioSync=0 --script "$out/run.lua" "$out/play.gba"
i=0
while [ ! -f "$out/done" ] && [ $i -lt 55 ]; do sleep 1; i=$((i + 1)); [ $i -lt 8 ] || [ -f "$out/log.txt" ] || { echo "the script did not start"; break; }; done
# Only the emulator of this run, never one the developer has open
pkill -f "$out/play.gba" || true
cat "$out/log.txt"
