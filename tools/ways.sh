#!/bin/sh
# Goes drawn ways between floors, well, boss, pause and death in the ROM tools/play.sh built last, and reports a halt.
# Usage: tools/ways.sh <empty output folder> [seed]
set -e
cd "$(dirname "$0")/.."
out="$(cd "$1" && pwd)/"
rom="$PWD/build/tests/ways-$$.gba"              # in a temporary folder mGBA would ask where to copy it
cp tiefenreich-gba-probe.gba "$rom"
probe="0x$(/opt/devkitpro/devkitARM/bin/arm-none-eabi-nm tiefenreich-gba-probe.elf | awk '$3 == "probe" { print $1 }')"
{ echo "local dir, probe, seed = \"$out\", $probe, ${2:-1}"; cat tools/ways.lua; } > "$out/run.lua"
trap 'pkill -f "$rom" || true; rm -f "${rom%.gba}".*' EXIT
trap 'exit 1' INT TERM
DYLD_INSERT_LIBRARIES=build/tests/no_window.dylib build/tests/tiefenreich-hidden.app/Contents/MacOS/mGBA -C mute=1 -C volume=0 -C videoSync=0 -C audioSync=0 --script "$out/run.lua" "$rom" > /dev/null 2>&1 &
i=0
while [ ! -f "$out/done" ] && [ $i -lt 90 ]; do sleep 1; i=$((i + 1)); done
cat "$out/log.txt"
! grep -q STOPPED "$out/log.txt"
