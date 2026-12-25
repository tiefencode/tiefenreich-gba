#!/usr/bin/env python3
"""Prints where the sounds whose name starts with a prefix lie in the built sound bank, as Lua tables.

Usage: tools/sound_ranges.py <build folder> <prefix>"""
import re
import struct
import sys
from pathlib import Path

build = Path(sys.argv[1])
bank = (build / "bn_audio_soundbank.bin").read_bytes()
count = struct.unpack("<H", bank[:2])[0]
starts = [*struct.unpack(f"<{count}I", bank[12:12 + 4 * count]), len(bank)]
for name, number in re.findall(r"sound_item (\w+)\((\d+)\)", (build / "bn_sound_items.h").read_text()):
    if name.startswith(sys.argv[2]):
        print(f"{{ {starts[int(number)]}, {starts[int(number) + 1]} }},")
