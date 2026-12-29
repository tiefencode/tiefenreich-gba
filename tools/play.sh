#!/bin/sh
# Plays the built ROM from title to ending in a background mGBA without sound and reports load and missed frames.
# The player's hearts are refilled on the way: the run checks flow and speed, not balance.
# Usage: tools/play.sh <empty output folder> [floor to start on, 1 for the whole run]
set -e
cd "$(dirname "$0")/.."
out="$(cd "$1" && pwd)/"
# Built apart, so the ROM the developer may be playing stays untouched
probe=tiefenreich-gba-probe
nice -n 15 make -j2 BUILD=build-probe TARGET=$probe EXTRAFLAGS=-DPROBE > "$out/build.txt" 2>&1
# mGBA asks where to copy a ROM that lies in a temporary folder, so it never runs from the output folder
rom="$PWD/build/tests/play-$$.gba"
mkdir -p build/tests
cp $probe.gba "$rom"
symbols="$(/opt/devkitpro/devkitARM/bin/arm-none-eabi-nm $probe.elf)"
address() { echo "$symbols" | awk -v name="$1" '$3 == name { print "0x" $1 }'; }
[ -n "$(address probe)" ] || { echo "the build has no probe"; exit 1; }
[ -n "$(address _ZN4game12_GLOBAL__N_1L9walk_mapsE)" ] || { echo "the build has no walk maps"; exit 1; }
clang++ -std=c++20 -Iinclude tools/offsets.cpp -o build/tests/offsets
{
    echo "local dir, game, probe = \"$out\", $(address _ZZ4mainE4game), $(address probe)"
    echo "local at = { $(build/tests/offsets) }"
    echo "local walk_maps = $(address _ZN4game12_GLOBAL__N_1L9walk_mapsE)"
    echo "local channels, bank = $(address mm_mix_channels), $(address bn_audio_soundbank_bin)"
    echo "local hurt_sounds = { $(python3 -B tools/sound_ranges.py build-probe player_hurt) }"
    echo "local first_level = ${2:-1} - 1"
    cat tools/play.lua
} > "$out/run.lua"
# An emulator of its own: macOS would open the developer's ROM in a running mGBA of the same identity, this one
player=build/tests/tiefenreich-hidden.app
if [ ! -d $player ]; then
    cp -Rc /Applications/mGBA.app $player
    plutil -replace CFBundleIdentifier -string local.tiefenreich.hidden $player/Contents/Info.plist
    plutil -replace CFBundleName -string tiefenreich-hidden $player/Contents/Info.plist
    # mGBA comes to the front by itself; macOS refuses that to a background app
    plutil -replace LSBackgroundOnly -bool true $player/Contents/Info.plist
    plutil -remove CFBundleDocumentTypes $player/Contents/Info.plist || true
    codesign --force --deep --sign - $player 2> /dev/null
fi
# Only the emulator of this run, never one the developer has open or has taken over, and also when the run is broken off
trap '[ -f "$out/taken" ] || pkill -f "$rom" || true; rm -f "${rom%.gba}".*' EXIT
trap 'exit 1' INT TERM
clang -dynamiclib -framework AppKit tools/no_window.m -o build/tests/no_window.dylib
DYLD_INSERT_LIBRARIES=build/tests/no_window.dylib $player/Contents/MacOS/mGBA -C mute=1 -C volume=0 -C videoSync=0 -C audioSync=0 --script "$out/run.lua" "$rom" > /dev/null 2>&1 &
i=0
while [ ! -f "$out/done" ] && [ $i -lt 110 ]; do sleep 1; i=$((i + 1)); [ $i -lt 8 ] || [ -f "$out/log.txt" ] || { echo "the script did not start"; break; }; done
cat "$out/log.txt"
