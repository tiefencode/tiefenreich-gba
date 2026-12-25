#!/usr/bin/env python3
"""Derive the prototype's graphics from the original game's art, at half size.

Usage: tools/convert_art.py <path to the tiefenreich checkout>

Only the standard library is used. Output: indexed BMP plus JSON in graphics/.
"""

import json
import math
import struct
import sys
import zlib
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "graphics"
KEY = (255, 0, 255)


def read_png(path):
    data = path.read_bytes()
    position, chunks, header, palette, alpha = 8, b"", None, None, b""
    while position < len(data):
        length, kind = struct.unpack(">I4s", data[position:position + 8])
        body = data[position + 8:position + 8 + length]
        position += 12 + length
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", body)
        elif kind == b"PLTE":
            palette = body
        elif kind == b"tRNS":
            alpha = body
        elif kind == b"IDAT":
            chunks += body
    width, height, depth, colour, _, _, interlace = header
    if depth != 8 or interlace:
        raise ValueError(f"unsupported PNG: {path}")
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[colour]
    raw, stride = zlib.decompress(chunks), width * channels
    previous, rows, offset = bytearray(stride), [], 0
    for _ in range(height):
        kind, line = raw[offset], bytearray(raw[offset + 1:offset + 1 + stride])
        offset += 1 + stride
        for i in range(stride):
            left = line[i - channels] if i >= channels else 0
            up = previous[i]
            corner = previous[i - channels] if i >= channels else 0
            if kind == 1:
                line[i] = (line[i] + left) & 255
            elif kind == 2:
                line[i] = (line[i] + up) & 255
            elif kind == 3:
                line[i] = (line[i] + (left + up) // 2) & 255
            elif kind == 4:
                guess = left + up - corner
                best = min((abs(guess - left), 0, left), (abs(guess - up), 1, up), (abs(guess - corner), 2, corner))
                line[i] = (line[i] + best[2]) & 255
        previous = line
        row = []
        for x in range(width):
            p = line[x * channels:(x + 1) * channels]
            if colour == 6:
                row.append(tuple(p))
            elif colour == 2:
                row.append((*p, 255))
            elif colour == 3:
                row.append((*palette[p[0] * 3:p[0] * 3 + 3], alpha[p[0]] if p[0] < len(alpha) else 255))
            else:
                row.append((p[0], p[0], p[0], p[1] if colour == 4 else 255))
        rows.append(row)
    return rows


def halve(image, smooth=False):
    """Halve an image; a sprite keeps the real pixel nearest to each block's mean, so it stays crisp."""
    result = []
    for y in range(0, len(image) - 1, 2):
        row = []
        for x in range(0, len(image[0]) - 1, 2):
            block = [p for p in (image[y][x], image[y][x + 1], image[y + 1][x], image[y + 1][x + 1]) if p[3] >= 128]
            if len(block) < 2:
                row.append(None)
                continue
            mean = tuple(sum(p[c] for p in block) / len(block) for c in range(3))
            if smooth:
                row.append(tuple(round(c) for c in mean))
            else:
                row.append(min(block, key=lambda p: (distance(p, mean), sum(p[:3])))[:3])
        result.append(row)
    return result


def distance(a, b):
    return (a[0] - b[0]) ** 2 * 3 + (a[1] - b[1]) ** 2 * 4 + (a[2] - b[2]) ** 2 * 2


def gba(colour):
    return tuple(min(31, round(c / 255 * 31)) * 255 // 31 for c in colour)


def quantise(counts, size, rounds=8):
    """Pick up to size colours for a {colour: count} histogram: median cut, then k-means."""
    boxes = [list(counts)]
    while len(boxes) < size:
        def spread(box):
            return max((max(c[i] for c in box) - min(c[i] for c in box)) for i in range(3)) * math.sqrt(sum(counts[c] for c in box))
        boxes.sort(key=spread)
        box = boxes.pop()
        if len(box) < 2:
            boxes.append(box)
            break
        axis = max(range(3), key=lambda i: max(c[i] for c in box) - min(c[i] for c in box))
        box.sort(key=lambda c: c[axis])
        half, total, cut = sum(counts[c] for c in box) / 2, 0, 1
        for i, c in enumerate(box[:-1]):
            total += counts[c]
            cut = i + 1
            if total >= half:
                break
        boxes += [box[:cut], box[cut:]]
    palette = [box[0] for box in boxes if box]
    for _ in range(rounds):
        groups = [[0, 0, 0, 0] for _ in palette]
        for c, n in counts.items():
            g = groups[min(range(len(palette)), key=lambda i: distance(c, palette[i]))]
            for i in range(3):
                g[i] += c[i] * n
            g[3] += n
        palette = [tuple(g[i] / g[3] for i in range(3)) if g[3] else p for g, p in zip(groups, palette)]
    return sorted({gba(c) for c in palette}, key=sum)


def histogram(pixels):
    counts = {}
    for p in pixels:
        if p is not None:
            counts[p] = counts.get(p, 0) + 1
    return counts


def write_bmp(path, indices, palette):
    width, height = len(indices[0]), len(indices)
    table = b"".join(struct.pack("4B", c[2], c[1], c[0], 0) for c in palette)
    pixels = b"".join(bytes(row) + bytes(-width % 4) for row in reversed(indices))
    offset = 54 + len(table)
    head = b"BM" + struct.pack("<IHHI", offset + len(pixels), 0, 0, offset)
    info = struct.pack("<IiiHHIIiiII", 40, width, height, 1, 8, 0, len(pixels), 0, 0, len(palette), 0)
    path.write_bytes(head + info + table + pixels)


def write_sprite(name, frames, size):
    """Stack frames of one size below each other, sharing 15 colours."""
    width, height = size
    palette = quantise(histogram(p for f in frames for row in f for p in row), 15)
    nearest = {None: 0}
    rows = []
    for frame in frames:
        assert len(frame) == height and all(len(row) == width for row in frame), name
        for row in frame:
            for p in row:
                if p not in nearest:
                    nearest[p] = 1 + min(range(len(palette)), key=lambda i: distance(p, palette[i]))
            rows.append([nearest[p] for p in row])
    write_bmp(OUT / f"{name}.bmp", rows, ([KEY] + palette + [(0, 0, 0)] * 16)[:16])
    (OUT / f"{name}.json").write_text(json.dumps({"type": "sprite", "height": height}, indent=4) + "\n")


def cells(image, width, height):
    return [[row[x:x + width] for row in image[y:y + height]]
            for y in range(0, len(image), height) for x in range(0, len(image[0]), width)]


def place(image, width, height, bottom=True):
    """Centre an image in a larger transparent cell, standing on its bottom edge or centred."""
    left = (width - len(image[0])) // 2
    top = height - len(image) if bottom else (height - len(image)) // 2
    result = [[None] * width for _ in range(height)]
    for y, row in enumerate(image):
        for x, p in enumerate(row):
            result[top + y][left + x] = p
    return result


def turn(image):
    return [list(row) for row in zip(*image[::-1])]


def paste(target, image, left, top):
    for y, row in enumerate(image):
        for x, p in enumerate(row):
            if p is not None and 0 <= top + y < len(target) and 0 <= left + x < len(target[0]):
                target[top + y][left + x] = p


def write_room(source):
    """The room with its doors: 320 x 180 in a 512 x 256 map, 15 colours per tile from 8 palettes."""
    room = halve(read_png(source / "assets/rooms/depths/background.png"), smooth=True)
    shut = halve(read_png(source / "assets/rooms/door_closed.png"))
    opened = halve(read_png(source / "assets/rooms/door_open.png"))
    paste(room, shut, 140, 2)
    paste(room, turn(opened), 300, 70)
    paste(room, turn(turn(shut)), 140, 158)
    paste(room, turn(turn(turn(opened))), 0, 70)
    room = [[p or (0, 0, 0) for p in row] for row in room]
    # The room sits in the middle of the map, so the room's centre is the background's centre
    left, top = 96, 38
    full = [[(0, 0, 0)] * 512 for _ in range(256)]
    paste(full, room, left, top)
    full = [[gba(p) for p in row] for row in full]
    tiles = {}
    for ty in range(32):
        for tx in range(64):
            tiles[tx, ty] = histogram(full[ty * 8 + y][tx * 8 + x] for y in range(8) for x in range(8))
    used = [t for t in tiles if len(tiles[t]) > 1 or (0, 0, 0) not in tiles[t]]

    def mean(counts):
        total = sum(counts.values())
        return tuple(sum(c[i] * n for c, n in counts.items()) / total for i in range(3))

    centres = quantise(histogram(tuple(round(v) for v in mean(tiles[t])) for t in used), 8)
    groups = {t: min(range(len(centres)), key=lambda i: distance(mean(tiles[t]), centres[i])) for t in used}
    palettes = []
    for _ in range(4):
        palettes = []
        for g in range(len(centres)):
            counts = {}
            for t in used:
                if groups[t] == g:
                    for c, n in tiles[t].items():
                        counts[c] = counts.get(c, 0) + n
            palettes.append(quantise(counts, 15, 4) if counts else [(0, 0, 0)])
        for t in used:
            groups[t] = min(range(len(palettes)), key=lambda g: sum(
                n * min(distance(c, p) for p in palettes[g]) for c, n in tiles[t].items()))
    indices = [[0] * 512 for _ in range(256)]
    for (tx, ty), counts in tiles.items():
        if (tx, ty) not in groups:
            continue
        g = groups[tx, ty]
        nearest = {c: g * 16 + 1 + min(range(len(palettes[g])), key=lambda i: distance(c, palettes[g][i])) for c in counts}
        for y in range(8):
            for x in range(8):
                indices[ty * 8 + y][tx * 8 + x] = nearest[full[ty * 8 + y][tx * 8 + x]]
    table = []
    for p in palettes:
        table += ([(0, 0, 0)] + p + [(0, 0, 0)] * 16)[:16]
    write_bmp(OUT / "room.bmp", indices, table)
    (OUT / "room.json").write_text(json.dumps({"type": "regular_bg", "bpp_mode": "bpp_4_manual"}, indent=4) + "\n")


def ellipse(width, height, cell_width, cell_height):
    result = [[None] * cell_width for _ in range(cell_height)]
    for y in range(cell_height):
        for x in range(cell_width):
            dx, dy = (x + 0.5 - cell_width / 2) / (width / 2), (y + 0.5 - cell_height / 2) / (height / 2)
            if dx * dx + dy * dy <= 1:
                result[y][x] = (8, 8, 16)
    return result


def orb():
    """The player's glowing orb, drawn by a shader in the original, in its first shot colour."""
    result = [[None] * 8 for _ in range(8)]
    for y in range(8):
        for x in range(8):
            r = math.hypot(x - 3.5, y - 3.5)
            if r < 1.5:
                result[y][x] = (255, 255, 255)
            elif r < 2.6:
                result[y][x] = (250, 200, 255)
            elif r < 3.7:
                result[y][x] = (222, 110, 255)
    return result


def main():
    source = Path(sys.argv[1])
    assets = source / "assets"
    OUT.mkdir(exist_ok=True)
    write_sprite("player", cells(halve(read_png(assets / "player/player.png")), 32, 32), (32, 32))
    write_sprite("zombie", cells(halve(read_png(assets / "enemies/zombie.png")), 32, 32), (32, 32))
    hearts = [halve(read_png(assets / f"ui/heart_{state}.png")) for state in ("empty", "half", "full")]
    write_sprite("heart", [place(h, 16, 16, bottom=False) for h in hearts], (16, 16))
    write_sprite("shot", [orb()], (8, 8))
    write_sprite("shadow", [ellipse(17, 6, 32, 16), ellipse(23, 8, 32, 16)], (32, 16))
    for name in ("pillar_cross", "pillar_vine", "block_moss", "banner", "statue_niche", "barrel", "crate"):
        write_sprite(name, [place(halve(read_png(assets / f"rooms/obstacles/{name}.png")), 32, 64)], (32, 64))
    write_sprite("sarcophagus", [place(halve(read_png(assets / "rooms/obstacles/sarcophagus.png")), 64, 64)], (64, 64))
    write_room(source)


if __name__ == "__main__":
    main()
