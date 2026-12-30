#!/usr/bin/env python3
"""Checks that the enemies of a wave share one palette, and the alchemist, its cauldron and the shadows the font's: another
one would not fit among the 16 in a full fight."""
import sys
from pathlib import Path

GRAPHICS = Path(__file__).resolve().parent.parent / "graphics"
odd = []

for names in (("zombie", "zombie_wet", "warrior", "warrior_wet", "mage", "mage_wet", "small_spider", "thrower", "bone"),
              ("font", "countdown", "alchemist", "cauldron", "shadow", "boss_shadow")):
    palettes = [(GRAPHICS / f"{name}.bmp").read_bytes()[54:54 + 16 * 4] for name in names]
    odd += [f"other colours than the {names[0]}: {name}" for name, palette in zip(names, palettes) if palette != palettes[0]]

print("\n".join(odd) or "the enemies share their palettes")
sys.exit(bool(odd))
