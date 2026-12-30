#!/usr/bin/env python3
"""Checks that the enemies of a wave share one palette: another one would not fit among the 16 in a full fight."""
import sys
from pathlib import Path

GRAPHICS = Path(__file__).resolve().parent.parent / "graphics"
palettes = {name: (GRAPHICS / f"{name}.bmp").read_bytes()[54:54 + 16 * 4]
            for name in ("zombie", "zombie_wet", "warrior", "warrior_wet", "mage", "mage_wet", "small_spider")}
odd = [name for name, palette in palettes.items() if palette != palettes["zombie"]]
print(f"other colours than the zombie: {', '.join(odd)}" if odd else "the enemies share one palette")
sys.exit(bool(odd))
