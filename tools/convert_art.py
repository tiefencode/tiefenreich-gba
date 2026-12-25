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


def brightness(p):
    return p[0] * 3 + p[1] * 5 + p[2] * 2


def halve_figure(image, lights=False):
    """Halve a drawn figure: its dark outline stays closed, and small lights in the dark, such as eyes, stay lit."""
    height, width = len(image) // 2, len(image[0]) // 2
    blocks = [[[p for p in (*image[y * 2][x * 2:x * 2 + 2], *image[y * 2 + 1][x * 2:x * 2 + 2]) if p[3] >= 128]
               for x in range(width)] for y in range(height)]

    def solid(x, y):
        return 0 <= x < width and 0 <= y < height and len(blocks[y][x]) >= 2

    def pixel(x, y):
        block = blocks[y][x]
        if not solid(x, y):
            return None
        dark, bright = min(block, key=brightness)[:3], max(block, key=brightness)[:3]
        if brightness(dark) < 450 and not all(solid(x + i, y + j) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))):
            return dark
        if lights and brightness(bright) > 1500:
            around = [brightness(p) for row in blocks[max(y - 1, 0):y + 2] for b in row[max(x - 1, 0):x + 2] for p in b]
            mean = sum(around) / len(around)
            if mean < 900 and brightness(bright) > mean + 700:
                return bright
        lit = [p for p in block if brightness(p) >= 350]
        if len(lit) < 2:
            return dark
        mean = tuple(sum(p[c] for p in lit) / len(lit) for c in range(3))
        return min(lit, key=lambda p: (distance(p, mean), sum(p[:3])))[:3]

    return [[pixel(x, y) for x in range(width)] for y in range(height)]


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


def shared_palette(sheets):
    return quantise(histogram(p for frames in sheets for f in frames for row in f for p in row), 15)


def write_sprite(name, frames, size, palette=None):
    """Stack frames of one size below each other; the 15 colours are their own or shared with other sheets."""
    width, height = size
    palette = palette or shared_palette([frames])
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


def resize(image, width, height):
    """Shrink a picture by any factor, averaging the covered pixels."""
    result = []
    for y in range(height):
        rows = image[y * len(image) // height:max((y + 1) * len(image) // height, y * len(image) // height + 1)]
        line = []
        for x in range(width):
            left, right = x * len(image[0]) // width, (x + 1) * len(image[0]) // width
            block = [p for row in rows for p in row[left:max(right, left + 1)]]
            solid = [p for p in block if p[3] >= 128]
            line.append(tuple(round(sum(p[i] for p in solid) / len(solid)) for i in range(3))
                        if len(solid) * 2 >= len(block) else None)
        result.append(line)
    return result


def write_background(name, picture, map_width):
    """Centre a picture in a map of the given width and 256 px height, 15 colours per tile from 8 palettes."""
    left, top = (map_width - len(picture[0])) // 2, (256 - len(picture)) // 2
    full = [[(0, 0, 0)] * map_width for _ in range(256)]
    paste(full, picture, left, top)
    full = [[gba(p) for p in row] for row in full]
    tiles = {}
    for ty in range(32):
        for tx in range(map_width // 8):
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
    indices = [[0] * map_width for _ in range(256)]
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
    write_bmp(OUT / f"{name}.bmp", indices, table)
    (OUT / f"{name}.json").write_text(json.dumps({"type": "regular_bg", "bpp_mode": "bpp_4_manual"}, indent=4) + "\n")


def ellipse(width, height, cell_width, cell_height):
    result = [[None] * cell_width for _ in range(cell_height)]
    for y in range(cell_height):
        for x in range(cell_width):
            dx, dy = (x + 0.5 - cell_width / 2) / (width / 2), (y + 0.5 - cell_height / 2) / (height / 2)
            if dx * dx + dy * dy <= 1:
                result[y][x] = (8, 8, 16)
    return result


def orb(core, ring, rim):
    """A glowing orb, drawn by a shader in the original."""
    result = [[None] * 8 for _ in range(8)]
    for y in range(8):
        for x in range(8):
            r = math.hypot(x - 3.5, y - 3.5)
            result[y][x] = core if r < 1.5 else ring if r < 2.6 else rim if r < 3.7 else None
    return result


def slash(direction, width):
    """The arc of a sword strike, a shader-like drawing in the original: a white band with a coloured rim."""
    result = [[None] * 32 for _ in range(32)]
    for y in range(32):
        for x in range(32):
            # The cell's middle lies 11 px before the player
            dx, dy = x - 15.5 + 11 * direction[0], y - 15.5 + 11 * direction[1]
            ahead, aside = dx * direction[0] + dy * direction[1], abs(dx * direction[1] + dy * direction[0])
            if ahead < aside:
                continue
            depth, band = 22 - math.hypot(dx, dy), width * (1 - (math.atan2(aside, ahead) / (math.pi / 4)) ** 2)
            if 0 <= depth <= band:
                result[y][x] = (222, 110, 255) if depth < 1 else (255, 255, 255)
    return result


def bar(width, share, colour, left=1, right=1):
    """One cell of a bar: dark frame, filled up to share pixels."""
    result = [[None] * width for _ in range(8)]
    for y in range(2, 6):
        for x in range(width):
            edge = y in (2, 5) or (left and x == 0) or (right and x == width - 1)
            result[y][x] = (16, 12, 20) if edge else colour if x - left < share else (60, 48, 60)
    return result


def main():
    source = Path(sys.argv[1])
    assets = source / "assets"
    OUT.mkdir(exist_ok=True)

    def half(path, lights=False):
        return halve_figure(read_png(assets / path), lights)

    staff_sheet = cells(half("player/player.png", lights=True), 32, 32)
    sword_sheet = cells(half("player/player_sword.png", lights=True), 32, 32)
    # The few pixels of the staff's crystal count more, or the browns of the cloak take all colours
    crystal = [[[p for p in row if p and p[2] > p[1] + 50] for row in frame] for frame in staff_sheet]
    palette = shared_palette([staff_sheet] + [crystal] * 12)
    write_sprite("player", staff_sheet, (32, 32), palette)
    write_sprite("player_sword", sword_sheet, (32, 32))
    write_sprite("zombie", cells(half("enemies/zombie.png"), 32, 32), (32, 32))

    boss = cells(half("bosses/slime_boss.png"), 64, 64)
    slimelet = [place(c, 32, 32) for c in cells(half("enemies/slimelet.png"), 20, 20)]
    glob = [half("enemies/projectiles/slime_glob.png")]
    palette = shared_palette([boss, slimelet, glob])
    write_sprite("boss", boss, (64, 64), palette)
    write_sprite("slimelet", slimelet, (32, 32), palette)
    write_sprite("glob", glob, (16, 16), palette)

    hearts = [place(half(f"ui/heart_{state}.png"), 16, 16, bottom=False) for state in ("empty", "half", "full")]
    drops = [place(half(f"pickups/{name}.png"), 16, 16, bottom=False) for name in ("heart_half", "heart", "key")]
    key = [place(half("ui/key.png"), 16, 16, bottom=False)]
    crystal = place(half("ui/crystal.png"), 16, 16, bottom=False)
    dim = [[tuple(c // 3 for c in p) if p else None for p in row] for row in crystal]
    takes = [bar(16, n * 14 / 8, (200, 120, 255)) for n in range(9)]
    icons = hearts + drops + key + [crystal, dim]
    palette = shared_palette([icons, takes])
    write_sprite("heart", hearts, (16, 16), palette)
    write_sprite("pickup", drops, (16, 16), palette)
    write_sprite("key", key, (16, 16), palette)
    write_sprite("crystal", [crystal, dim], (16, 16), palette)
    write_sprite("take_bar", takes, (16, 8), palette)

    staff = [place(half("player/staff.png"), 16, 32)]
    purple = [orb((255, 255, 255), (250, 200, 255), (222, 110, 255))]
    slime = [orb((255, 255, 255), (240, 240, 120), (200, 190, 40))]
    health = [bar(8, n, (190, 200, 50), 0, 0) for n in range(9)]
    palette = shared_palette([staff])
    write_sprite("staff", staff, (16, 32), palette)
    slashes = [slash(direction, width) for direction in ((1, 0), (0, 1)) for width in (5, 3)]
    palette = shared_palette([purple, slime, health, slashes])
    write_sprite("slash", slashes, (32, 32), palette)
    write_sprite("shot", purple, (8, 8), palette)
    write_sprite("enemy_shot", slime, (8, 8), palette)
    write_sprite("health_bar", health, (8, 8), palette)
    write_sprite("shadow", [ellipse(17, 6, 32, 16), ellipse(23, 8, 32, 16)], (32, 16))
    write_sprite("boss_shadow", [ellipse(56, 14, 64, 32)], (64, 32))

    groups = (("arch", "block_moss", "block_overgrown", "block_stack", "pillar_cross", "pillar_vine", "sarcophagus",
               "statue_niche", "tablet", "wall_broken", "wall_niche", "column_base", "column_stump"),
              ("rock_spire", "rocks_pile", "rocks_small", "ruin_fern"),
              ("banner", "barrel", "crate", "pots"))
    for group in groups:
        pictures = {name: half(f"rooms/obstacles/{name}.png") for name in group}
        palette = shared_palette([list(pictures.values())])
        for name, picture in pictures.items():
            width = 32 if len(picture[0]) <= 32 else 64
            write_sprite(name, [place(picture, width, 64)], (width, 64), palette)

    doors = [half(f"rooms/door_{state}.png") for state in ("closed", "locked", "open", "stairs")]
    palette = shared_palette([doors])
    write_sprite("door", [place(d, 64, 32, bottom=False) for d in doors], (64, 32), palette)
    write_sprite("door_side", [place(turn(d), 32, 64, bottom=False) for d in doors], (32, 64), palette)

    def solid(picture):
        return [[p or (0, 0, 0) for p in row] for row in picture]

    write_background("room", solid(halve(read_png(assets / "rooms/depths/background.png"), smooth=True)), 512)
    title = solid(resize(read_png(assets / "ui/title_background.png"), 284, 160))
    title = [row[22:262] for row in title]
    paste(title, resize(read_png(assets / "ui/title.png"), 216, 72), 12, 2)
    write_background("title", title, 256)
    court = solid(halve(read_png(assets / "rooms/surface/background.png"), smooth=True))
    write_background("ending", [row[40:280] for row in court[10:170]], 256)


if __name__ == "__main__":
    main()
