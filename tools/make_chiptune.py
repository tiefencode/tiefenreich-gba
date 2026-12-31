#!/usr/bin/env python3
"""Writes the tune of the game on the game box as register writes for the Game Boy's own four voices, dmg_audio/box_theme.vgm,
and the short fanfare of its end, dmg_audio/box_victory.vgm.

The tune is the original's piece "eerie" by hand: its cycle of four bars, 12 s, with its chords, bass, drums and the notes over them.

Usage: tools/make_chiptune.py [a WAV file to hear it without a Game Boy]"""
import struct
import sys
import wave
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "dmg_audio"
STEP = 11                                          # frames of a sixteenth, 0.19 s in the original
NAMES = {"C": 0, "C#": 1, "D": 2, "D#": 3, "E": 4, "F": 5, "F#": 6, "G": 7, "G#": 8, "A": 9, "A#": 10, "B": 11}

# Sixteenths: a note begins, "-" holds it, "." is silent. The last quarter of each bar stands out, without bass
LEAD = """A#4 - - - - - - - E4 - - F#4 G4 - F4 -
          E4 - - - - - - D#4 E4 - - - F4 - - E4
          D4 - - - - - - - E4 - - F#4 A4 - - -
          A#4 - - - - - - F4 D4 - - - A#4 - - -"""
CALLS = """. . . . . . . . . . . . G4 - F4 -
           . . . . . . . . . . . . F4 - - E4
           . . . . . . . . . . . . A4 - - -
           . . . . . . . . . . . . A#4 - - -"""
BASS = """G2 - - G2 - - G2 - G2 - - - . . F2 -
          E2 - - E2 - - E2 - E2 - - - . . . .
          D2 - - D2 - - D2 - A2 - - - . . G2 -
          G2 - - G2 - - G2 - G2 - - - . . . ."""
CHORDS = (("G3 B3 D4", 8), ("G3 A#3 E4", 6), ("F3 A3 C4", 2), ("E3 G#3 B3", 4), ("E3 G3 B3", 8), ("F3 F4", 4),
          ("D3 F#3 A3", 8), ("E3 A3 C#4", 6), ("D3 G3 B3", 2), ("G3 A#3 D4", 12), ("A#3 A#4", 4))
DRUMS = "k.k...h.h...s... k.k...h.h...s... k.k...h.h...s... k.k...h.h...s.h."
# Envelope and noise of a drum
SOUNDS = {"k": (0x91, 0x65), "s": (0x72, 0x43), "h": (0x31, 0x21)}
TRIANGLE = [min(i, 31 - i) for i in range(32)]


def pitch(note):
    """The frequency in Hz."""
    return 440 * 2 ** ((NAMES[note[:-1]] + 12 * int(note[-1]) - 57) / 12)


def divider(frequency, clock):
    return 2048 - round(clock / frequency)


def song():
    """The writes of every frame: register and value, for the voices 1 and 2 (pulses), 3 (wave) and 4 (noise)."""
    frames = [[] for _ in range(2 * 64 * STEP)]
    arpeggio = [notes.split()[i % len(notes.split())] for notes, length in CHORDS for i in range(length)]
    drums = DRUMS.replace(" ", "")
    for step in range(128):
        writes, place = frames[step * STEP], step % 64
        # The first time around only the calls are heard over the chords
        for note in [(CALLS if step < 64 else LEAD).split()[place]]:
            if note not in "-.":
                x = divider(2 * pitch(note), 131072)
                writes += [(0x11, 0x80), (0x12, 0xA4 if place % 16 >= 12 else 0x87), (0x13, x & 255), (0x14, 0x80 | x >> 8)]
        x = divider(pitch(arpeggio[place]), 131072)
        writes += [(0x16, 0x40), (0x17, 0x71), (0x18, x & 255), (0x19, 0x80 | x >> 8)]
        note = BASS.split()[place]
        if note == ".":
            writes += [(0x1C, 0x00)]
        elif note != "-":
            # An octave up, as the small speaker swallows what is lower
            x = divider(2 * pitch(note), 65536)
            writes += [(0x1C, 0x20), (0x1D, x & 255), (0x1E, 0x80 | x >> 8)]
        if drums[place] != ".":
            envelope, noise = SOUNDS[drums[place]]
            writes += [(0x21, envelope), (0x22, noise), (0x23, 0x80)]
    return frames


# The fanfare, one line per voice, in steps of FANFARE_STEP frames: two calls upwards, a turn, and a last chord that rings
FANFARE_STEP = 7
FANFARE = ("""G4 . G4 G4 C5 - - - E5 - - - D5 - C5 - D5 - - D5 E5 - F5 - G5 - - - - - . . A5 - G5 - F5 - E5 - F5 - E5 - D5 - C5 - D5 - G4 - B4 - D5 - C5 - - - - - - - - - - -""",
           """E4 . E4 E4 G4 - - - C5 - - - A4 - A4 - B4 - - B4 C5 - D5 - E5 - - - - - . . F5 - E5 - D5 - C5 - D5 - C5 - A4 - A4 - B4 - D4 - G4 - B4 - E4 - G4 - C5 - E5 - G5 - - -""",
           """C3 . C3 C3 C3 - G2 - C3 - G2 - F2 - F2 - G2 - G2 - G2 - G2 - C3 - G2 - C3 - . . F2 - C3 - F2 - C3 - D3 - A2 - D3 - A2 - G2 - D3 - G2 - B2 - C3 - - - C3 - - - C3 - - -""",
           """s . s s k . h . k . h . k . h . s . . s s . h . k . . . s s s s k . h . s . h . k . h . s . h . k . h . s s s s k . . . . . . . . . . .""")


def fanfare():
    first, second, bass, drums = (line.split() for line in FANFARE)
    assert len(first) == len(second) == len(bass) == len(drums), [len(line.split()) for line in FANFARE]
    frames = [[] for _ in range(len(first) * FANFARE_STEP + 40)]
    for step in range(len(first)):
        writes = frames[step * FANFARE_STEP]
        last = step >= len(first) - 12
        for notes, base, duty in ((first, 0x11, 0x80), (second, 0x16, 0x40)):
            if notes[step] == ".":
                writes += [(base + 1, 0x00)]
            elif notes[step] != "-":
                x = divider(pitch(notes[step]), 131072)
                writes += [(base, duty), (base + 1, 0xA7 if last else 0xA4), (base + 2, x & 255), (base + 3, 0x80 | x >> 8)]
        if bass[step] == ".":
            writes += [(0x1C, 0x00)]
        elif bass[step] != "-":
            x = divider(2 * pitch(bass[step]), 65536)
            writes += [(0x1C, 0x20), (0x1D, x & 255), (0x1E, 0x80 | x >> 8)]
        if drums[step] != ".":
            envelope, noise = SOUNDS[drums[step]]
            writes += [(0x21, envelope), (0x22, noise), (0x23, 0x80)]
    frames[len(first) * FANFARE_STEP] += [(0x1C, 0x00)]
    return frames


def write_vgm(frames, name):
    start = [(0x26, 0x80), (0x24, 0x77), (0x25, 0xFF), (0x10, 0x00), (0x12, 0x00), (0x1A, 0x00)]
    start += [(0x30 + i, TRIANGLE[2 * i] << 4 | TRIANGLE[2 * i + 1]) for i in range(16)] + [(0x1A, 0x80)]

    def written(writes):
        return b"".join(bytes((0xB3, register - 0x10, value)) for register, value in writes)

    intro = written(start)
    body = b"".join(written(writes) + b"\x62" for writes in frames) + b"\x66"
    head = bytearray(0x100)
    head[0:4], head[8:12] = b"Vgm ", struct.pack("<I", 0x171)
    head[4:8] = struct.pack("<I", len(head) + len(intro) + len(body) - 4)
    head[0x18:0x1C] = head[0x20:0x24] = struct.pack("<I", 735 * len(frames))
    head[0x1C:0x20] = struct.pack("<I", len(head) + len(intro) - 0x1C)
    head[0x34:0x38], head[0x80:0x84] = struct.pack("<I", len(head) - 0x34), struct.pack("<I", 0x400000)
    (OUT / f"{name}.vgm").write_bytes(bytes(head) + intro + body)


def write_wav(frames, path, rate=32768, rounds=2):
    """The four voices as the Game Boy makes them, near enough to judge the tune."""
    registers, phases, ages, volumes = {}, [0.0] * 3, [0] * 4, [0] * 4
    noise, noise_phase, samples, position = 0x7FFF, 0.0, bytearray(), 0.0
    for frame in [f for _ in range(rounds) for f in frames]:
        for register, value in frame:
            registers[register] = value
            for voice, trigger in enumerate((0x14, 0x19, 0x1E, 0x23)):
                if register == trigger:
                    ages[voice] = 0
                    volumes[voice] = registers.get((0x12, 0x17, 0x1C, 0x21)[voice], 0) >> 4
        end = position + rate / 60
        while position < end:
            total = 0.0
            for voice, (low, envelope, duty) in enumerate(((0x13, 0x12, 0.5), (0x18, 0x17, 0.25))):
                if low in registers:
                    x = (registers[low + 1] & 7) << 8 | registers[low]
                    phases[voice] = (phases[voice] + 131072 / (2048 - x) / rate) % 1
                    period = registers[envelope] & 7
                    level = max(0, volumes[voice] - (int(ages[voice] * 64 / rate / period) if period else 0))
                    total += level if phases[voice] < duty else -level
                    ages[voice] += 1
            if registers.get(0x1C) and 0x1D in registers:
                x = (registers[0x1E] & 7) << 8 | registers[0x1D]
                phases[2] = (phases[2] + 65536 / (2048 - x) / rate) % 1
                total += (TRIANGLE[int(phases[2] * 32)] - 7.5) * 2
            if 0x22 in registers:
                kind = registers[0x22]
                noise_phase += 524288 / ((kind & 7) or 0.5) / 2 ** ((kind >> 4) + 1) / rate
                while noise_phase >= 1:
                    noise_phase -= 1
                    noise = noise >> 1 | ((noise ^ noise >> 1) & 1) << 14
                period = registers[0x21] & 7
                level = max(0, volumes[3] - int(ages[3] * 64 / rate / period))
                total += level if noise & 1 else -level
                ages[3] += 1
            samples += int(total * 500).to_bytes(2, "little", signed=True)
            position += 1
    with wave.open(path, "wb") as sound:
        sound.setparams((1, 2, rate, 0, "NONE", ""))
        sound.writeframes(bytes(samples))


if __name__ == "__main__":
    write_vgm(song(), "box_theme")
    write_vgm(fanfare(), "box_victory")
    if len(sys.argv) > 1:
        write_wav(song() + fanfare(), sys.argv[1], rounds=1)
