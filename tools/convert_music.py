#!/usr/bin/env python3
"""Cuts one seamless loop out of each of the original's pieces and writes them as one module, audio/music.xm.

The module plays each loop ten times, fades it out and goes on to the next, so the game only starts and pauses it.
The GBA's mixer loses its place in a sample of 2^19 values or more, so a loop is two samples played in turn.

Usage: tools/convert_music.py <path to the tiefenreich checkout>"""
import array
import math
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

RATE = 16000
REPEATS = 10
LOUDNESS = 7000                                    # root mean square of 32768
FADE = RATE // 2                                   # over which a loop's end blends into its start
SPEED = 8                                          # ticks of a row
ROW = SPEED * 314 * 4156 / 4096                    # samples the mixer takes in a row, by its own rounded tick and pitch
FADE_ROWS = 9
SPARE = 64                                         # of the other half behind each half, against a gap between them
# Where the piece sounds most alike before and after the seam, found by comparing its spectrum: start and length in s
LOOPS = {"calm": (74.70, 42), "eerie": (90.05, 60), "lonely": (208.05, 48), "louder": (250.35, 48)}


def samples_of(path):
    with tempfile.TemporaryDirectory() as folder:
        plain = f"{folder}/piece.wav"
        subprocess.run(["afconvert", "-f", "WAVE", "-d", f"LEI16@{RATE}", "-c", "1", path, plain], check=True)
        with wave.open(plain) as sound:
            return array.array("h", sound.readframes(sound.getnframes()))


def loop_of(samples, start, seconds):
    """The loop as signed 8 bit samples, its length moved by up to 30 ms to where the waves fit best."""
    first, window = round(start * RATE), RATE // 2
    before = samples[first - window:first + window:4]

    def likeness(length):
        after = samples[first - window + length:first + window + length:4]
        return sum(x * y for x, y in zip(before, after)) / math.sqrt(sum(y * y for y in after) + 1)

    middle = seconds * RATE
    length = max(range(middle - 480, middle + 481, 3), key=likeness) & ~3
    loop = [float(v) for v in samples[first:first + length]]
    for i in range(FADE):
        turn = (i + 0.5) / FADE * math.pi / 2
        loop[length - FADE + i] = loop[length - FADE + i] * math.cos(turn) + samples[first - FADE + i] * math.sin(turn)
    gain = LOUDNESS / math.sqrt(sum(v * v for v in loop) / length)
    return [v * gain / 256 for v in loop]


def halves_of(loop):
    """The loop in two samples that last a whole number of rows, stretched for it by less than half a percent."""
    rows = round(len(loop) / 2 / ROW)
    half = round(rows * ROW)
    step = len(loop) / (2 * half)
    stretched = []
    for i in range(2 * half):
        place = i * step
        left = int(place)
        value = loop[left] + (loop[(left + 1) % len(loop)] - loop[left]) * (place - left)
        stretched.append(max(-128, min(127, round(value))))
    return rows, stretched[:half + SPARE], stretched[half:] + stretched[:SPARE]


def pattern(number, rows, fades=False):
    """The sample's note first, a fade at the end if wanted, nothing in between."""
    fade = FADE_ROWS if fades else 0
    cells = [bytes((0x83, 49, number))] + [b"\x80"] * (rows - 1 - fade) + [bytes((0x98, 0x0A, 0x01))] * fade
    data = b"".join(cell + b"\x80" for cell in cells)
    return struct.pack("<IBHH", 9, 0, rows, len(data)) + data


def instrument(name, samples):
    size, title = len(samples), name.encode().ljust(22, b"\0")
    semitones = 12 * math.log2(RATE / 8363)
    fine = round((semitones - int(semitones)) * 128)
    head = struct.pack("<I22sBHI", 263, title, 0, 1, 40).ljust(263, b"\0")
    sample = struct.pack("<IIIBbBBbB22s", size, 0, 0, 64, fine, 0, 128, int(semitones), 0, title)
    return head + sample + bytes((b - a) & 255 for a, b in zip([0] + samples, samples))


def main():
    source = Path(sys.argv[1]) / "assets/audio/music"
    order, patterns, instruments = [], [], []
    for name, (start, seconds) in LOOPS.items():
        rows, *halves = halves_of(loop_of(samples_of(source / f"{name}.ogg"), start, seconds))
        first, second = len(instruments) + 1, len(instruments) + 2
        # music_parts in view.cpp is the length of this
        order += [len(patterns), len(patterns) + 1] * (REPEATS - 1) + [len(patterns), len(patterns) + 2]
        patterns += [pattern(first, rows), pattern(second, rows), pattern(second, rows, fades=True)]
        instruments += [instrument(name, half) for half in halves]
    head = b"Extended Module: " + b"tiefenreich".ljust(20, b"\0") + b"\x1a" + b"convert_music.py".ljust(20, b"\0")
    head += struct.pack("<HI8H", 0x104, 276, len(order), 0, 2, len(patterns), len(instruments), 1, SPEED, 125)
    head += bytes(order).ljust(256, b"\0")
    target = Path(__file__).resolve().parent.parent / "audio/music.xm"
    target.write_bytes(head + b"".join(patterns) + b"".join(instruments))


if __name__ == "__main__":
    main()
