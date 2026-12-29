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
# An emulator of its own: macOS would open the developer's ROM in a running mGBA of the same identity
player="$PWD/build-probe/effects-hidden.app"
if [ ! -d "$player" ]; then
    cp -Rc /Applications/mGBA.app "$player"
    plutil -replace CFBundleIdentifier -string local.tiefenreich.effects-hidden "$player/Contents/Info.plist"
    # mGBA comes to the front by itself; macOS refuses that to a background app
    plutil -replace LSBackgroundOnly -bool true "$player/Contents/Info.plist"
    plutil -remove CFBundleDocumentTypes "$player/Contents/Info.plist" || true
    codesign --force --deep --sign - "$player" 2> /dev/null
fi
if pgrep -f "mGBA .*--script" > /dev/null; then echo "another test emulator is running"; exit 1; fi
trap 'pkill -f "$out/run.gba" || true' EXIT
trap 'exit 1' INT TERM
clang -dynamiclib -framework AppKit ../../tools/no_window.m -o build-probe/no_window.dylib
DYLD_INSERT_LIBRARIES=build-probe/no_window.dylib "$player/Contents/MacOS/mGBA" -C mute=1 -C volume=0 -C videoSync=0 -C audioSync=0 --script "$out/run.lua" "$out/run.gba" > /dev/null 2>&1 &
i=0
while [ ! -f "$out/done" ] && [ $i -lt 90 ]; do sleep 1; i=$((i + 1)); done
cat "$out/log.txt"
