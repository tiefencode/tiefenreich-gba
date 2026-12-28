#!/bin/sh
# Goes drawn ways between floors, well, boss, pause and death in the ROM tools/play.sh built last, and reports a halt.
# Usage: tools/ways.sh <empty output folder> [seed]
set -e
cd "$(dirname "$0")/.."
out="$(cd "$1" && pwd)/"
cp tiefenreich-gba-probe.gba "$out/play.gba"
probe="0x$(/opt/devkitpro/devkitARM/bin/arm-none-eabi-nm tiefenreich-gba-probe.elf | awk '$3 == "probe" { print $1 }')"
{ echo "local dir, probe, seed = \"$out\", $probe, ${2:-1}"; cat tools/ways.lua; } > "$out/run.lua"
trap 'pkill -f "$out/play.gba" || true' EXIT
trap 'exit 1' INT TERM
open -g -n build/tests/tiefenreich-probe.app --args -C mute=1 -C volume=0 -C videoSync=0 -C audioSync=0 --script "$out/run.lua" "$out/play.gba"
i=0
while [ ! -f "$out/done" ] && [ $i -lt 90 ]; do sleep 1; i=$((i + 1)); done
cat "$out/log.txt"
! grep -q STOPPED "$out/log.txt"
