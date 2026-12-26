#!/usr/bin/env python3
"""Checks that the GBA's sound tool can read every file in audio/ and that the built sound bank holds them all.

The tool takes a WAV it does not understand as an empty sound, without a warning."""
import struct
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BANK = ROOT / "build/bn_audio_soundbank.bin"
HALVES = 8                                         # in audio/music.xm
failures = []

files = sorted((ROOT / "audio").glob("*.wav"))
for path in files:
    head = path.read_bytes()[:44]
    if head[12:20] != b"fmt \x10\0\0\0" or head[36:40] != b"data":
        failures.append(f"{path.name}: not a plain PCM WAV, it would be silent")

if BANK.exists() and all(BANK.stat().st_mtime >= path.stat().st_mtime for path in [*files, ROOT / "audio/music.xm"]):
    bank = BANK.read_bytes()
    count = struct.unpack("<H", bank[:2])[0]
    lengths = [struct.unpack("<I", bank[offset + 8:offset + 12])[0] for offset in struct.unpack(f"<{count}I", bank[12:12 + 4 * count])]
    expected = []
    for path in files:
        with wave.open(str(path)) as sound:
            expected.append(sound.getnframes())
    for length in expected:
        if length in lengths:
            lengths.remove(length)
        else:
            failures.append(f"sound bank: a sound of {length} samples is missing")
    if len(lengths) != HALVES or not 300000 < min(lengths) <= max(lengths) < 1 << 19:
        failures.append(f"sound bank: the music has samples of {lengths} instead of {HALVES} long ones the mixer can play")

print("\n".join(failures) or f"all {len(files)} sounds are readable")
sys.exit(bool(failures))
