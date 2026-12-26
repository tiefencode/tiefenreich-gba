#!/bin/sh
# Builds the demo with measuring code and runs a script in a silent mGBA: measure.lua by default, or play_random.lua.
set -e
cd "$(dirname "$0")"
nice make -j2 BUILD=build-probe TARGET=effects-probe EXTRAFLAGS=-DPROBE > /dev/null
out="$PWD/build-probe/run/"
rm -rf "$out" && mkdir -p "$out"
cp effects-probe.gba "$out/run.gba"
address() { /opt/devkitpro/devkitARM/bin/arm-none-eabi-nm effects-probe.elf | awk -v name="$1" '$3 == name { print "0x" $1 }'; }
{
    echo "local dir, probe, wanted, clock = \"$out\", $(address probe), $(address probe_effect), $(address probe_t)"
    cat "${1:-measure.lua}"
} > "$out/run.lua"
if pgrep -x mGBA > /dev/null; then echo "another mGBA is running"; exit 1; fi
trap 'pkill -f "$out/run.gba" || true' EXIT
trap 'exit 1' INT TERM
open -g -n -a mGBA --args -C mute=1 -C volume=0 -C videoSync=0 -C audioSync=0 --script "$out/run.lua" "$out/run.gba"
i=0
while [ ! -f "$out/done" ] && [ $i -lt 90 ]; do sleep 1; i=$((i + 1)); done
cat "$out/log.txt"
