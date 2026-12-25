#!/usr/bin/env python3
"""Checks that the GBA's sound tool can read every file in audio/ and that the built sound bank holds them all.

The tool takes a WAV it does not understand as an empty sound, without a warning."""
import struct
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BANK = ROOT / "build/bn_audio_soundbank.bin"
failures = []

files = sorted((ROOT / "audio").glob("*.wav"))
for path in files:
    head = path.read_bytes()[:44]
    if head[12:20] != b"fmt \x10\0\0\0" or head[36:40] != b"data":
        failures.append(f"{path.name}: not a plain PCM WAV, it would be silent")

if BANK.exists() and all(BANK.stat().st_mtime >= path.stat().st_mtime for path in files):
    bank = BANK.read_bytes()
    count = struct.unpack("<H", bank[:2])[0]
    lengths = [struct.unpack("<I", bank[offset + 8:offset + 12])[0] for offset in struct.unpack(f"<{count}I", bank[12:12 + 4 * count])]
    expected = []
    for path in files:
        with wave.open(str(path)) as sound:
            expected.append(sound.getnframes())
    if sorted(lengths) != sorted(expected):
        failures.append(f"sound bank: {sum(n > 0 for n in lengths)} of {len(files)} sounds have content")

print("\n".join(failures) or f"all {len(files)} sounds are readable")
sys.exit(bool(failures))
