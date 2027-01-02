#!/usr/bin/env python3
"""Derive the prototype's graphics from the original game's art, at half size.

Usage: tools/convert_art.py <path to the tiefenreich checkout>

Only the standard library is used. Output: indexed BMP plus JSON in graphics/.
"""

import colorsys
import json
import math
import random
import struct
import sys
import zlib
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "graphics"
ART = Path(__file__).resolve().parent / "box_art"        # made for this game, not from the original
SHARPNESS = 0.7                                    # 0 is a soft picture
KEY = (255, 0, 255)
OUTLINE, HOOD, EYE = (8, 6, 8), (16, 11, 12), (244, 226, 214)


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


def halve(image):
    """Halve an image to the mean of each block."""
    result = []
    for y in range(0, len(image) - 1, 2):
        row = []
        for x in range(0, len(image[0]) - 1, 2):
            block = [p for p in (image[y][x], image[y][x + 1], image[y + 1][x], image[y + 1][x + 1]) if p[3] >= 128]
            if len(block) < 2:
                row.append(None)
                continue
            row.append(tuple(round(sum(p[c] for p in block) / len(block)) for c in range(3)))
        result.append(row)
    return result


def halve_figure(image, sharpness=SHARPNESS):
    """Halve a drawn figure softly, then raise each pixel's contrast against its neighbours, so it stays crisp."""
    soft = halve(image)

    def pixel(x, y):
        if soft[y][x] is None:
            return None
        around = [p for row in soft[max(y - 1, 0):y + 2] for p in row[max(x - 1, 0):x + 2] if p]
        means = [sum(p[c] for p in around) / len(around) for c in range(3)]
        return tuple(max(0, min(255, round(v + sharpness * (v - mean)))) for v, mean in zip(soft[y][x], means))

    return [[pixel(x, y) for x in range(len(soft[0]))] for y in range(len(soft))]


def smooth(image, rounds=3, reach=80):
    """Even out tones that lie close together, so halving leaves calm surfaces; edges stay."""
    for _ in range(rounds):
        padded = [[None] * (len(image[0]) + 2)] + [[None] + [p[:3] if p[3] >= 128 else None for p in row] + [None] for row in image]
        padded.append(padded[0])

        def even(x, y):
            p = padded[y + 1][x + 1]
            if p is None:
                return 0, 0, 0, 0
            near = [q for row in padded[y:y + 3] for q in row[x:x + 3] if q and sum(abs(a - b) for a, b in zip(p, q)) < reach]
            return (*(sum(q[c] for q in near) / len(near) for c in range(3)), 255)

        image = [[even(x, y) for x in range(len(image[0]))] for y in range(len(image))]
    return image


def outlined(frame):
    """Close the dark outline. What is too thin to have an inside, as the staff, keeps its colours."""
    def neighbours(x, y):
        return [frame[b][a] if 0 <= a < len(frame[0]) and 0 <= b < len(frame) else None for a, b in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))]

    edge = [[p and None in neighbours(x, y) for x, p in enumerate(row)] for y, row in enumerate(frame)]

    def beside_inside(x, y):
        return any(0 <= a < len(frame[0]) and 0 <= b < len(frame) and frame[b][a] and not edge[b][a]
                   for a, b in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)))

    return [[OUTLINE if edge[y][x] and beside_inside(x, y) else p for x, p in enumerate(row)] for y, row in enumerate(frame)]


def with_eyes(frame, eyes):
    """Halving blurs the narrow eyes differently in every picture; here each is one bright column in the black hood."""
    frame = [list(row) for row in frame]
    for x, y in eyes:
        for row in frame[y - 1:y + 4]:
            row[x] = HOOD
        for row in frame[y:y + 4]:
            # Beside it stays only the staff's crystal
            row[x - 1:x + 2] = [HOOD if p and p[2] < p[1] + 25 else p for p in row[x - 1:x + 2]]
        for row in frame[y:y + 3]:
            row[x] = EYE
    return frame


def held(frames, still, bottom, side, side_bottom):
    """The original draws hood and staff anew in every step, which flickers at this size. All steps take them from
    one picture: the rows down to bottom, and down to side_bottom from column side on."""
    return [[[(still if y <= bottom or x >= side and y <= side_bottom else frame)[y][x] for x in range(len(frame[0]))]
             for y in range(len(frame))] for frame in frames]


def gleams(p):
    """The sword's blade and the staff's crystal: small shapes that smoothing and outlining would eat."""
    return p and (min(p) > 135 or p[2] > p[1] + 40)


def player_sheet(image, eyes, stills):
    """The player's sheet: eyes by picture as (column, row) of their upper ends, stills by first picture as the
    number of steps, the picture that holds still and its three limits for held."""
    def drawn_in(calm, crisp):
        return [[crisp[y][x] if any(gleams(p) for row in crisp[max(y - 1, 0):y + 2] for p in row[max(x - 1, 0):x + 2]) else p
                 for x, p in enumerate(row)] for y, row in enumerate(calm)]

    calm, crisp = (cells(sheet, 32, 32) for sheet in (halve_figure(smooth(image), 0.35), halve_figure(image)))
    frames = [with_eyes(drawn_in(outlined(a), b), eyes.get(i, ())) for i, (a, b) in enumerate(zip(calm, crisp))]
    for first, (steps, still, *limits) in stills.items():
        frames[first:first + steps] = held(frames[first:first + steps], frames[still], *limits)
    return frames


BOSS_EYES = {"K": (10, 6, 8), "W": (255, 240, 215), "R": (150, 20, 24), "D": (118, 14, 18), "r": (82, 10, 16), "O": (255, 150, 40), "o": (150, 60, 16)}


def boss_sheet(image, shape, left, top, places):
    """A boss's sheet with calm surfaces. Halving loses the eyes; here all pictures with open eyes get the same, drawn
    as shape with its corner at left, top from the gleam. Places are by picture the left gleam in the original and how
    far the other is from it at half size, so the pair does not jitter."""
    frames = []
    for i, (calm, crisp) in enumerate(zip(cells(halve_figure(smooth(image), 0.5), 64, 64), cells(halve_figure(image), 64, 64))):
        # Teeth and claws stay crisp
        frame = [[b if b and min(b) > 140 else a for a, b in zip(*rows)] for rows in zip(outlined(calm), crisp)]
        if i in places:
            x, y, across = places[i]
            for dy, line in enumerate(shape):
                for dx, c in enumerate(line):
                    if c != ".":
                        for eye in (x // 2, x // 2 + across):
                            frame[y // 2 + top + dy][eye + left + dx] = BOSS_EYES[c]
        frames.append(frame)
    return frames


def settle(sheets, size, eyes):
    """Reduce sheets to one palette of size colours, in which those of the eyes are used by the eyes only."""
    eyes = [BOSS_EYES[c] for c in eyes]
    palette = quantise(histogram(p for frames in sheets for f in frames for row in f for p in row if p not in eyes), size - len(eyes))
    nearest = {None: None} | {c: gba(c) for c in eyes}

    def settled(p):
        if p not in nearest:
            nearest[p] = min(palette, key=lambda c: distance(p, c))
        return nearest[p]

    return [[[[settled(p) for p in row] for row in f] for f in frames] for frames in sheets], palette + [gba(c) for c in eyes]


def distance(a, b):
    return (a[0] - b[0]) ** 2 * 3 + (a[1] - b[1]) ** 2 * 4 + (a[2] - b[2]) ** 2 * 2


def gba(colour):
    return tuple(min(31, round(c / 255 * 31)) * 255 // 31 for c in colour)


def quantise(counts, size, rounds=8, shade=gba):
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
    return sorted({shade(c) for c in palette}, key=sum)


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


def write_palette(name, palette):
    write_bmp(OUT / f"{name}.bmp", [[0] * 8] * 8, ([KEY] + palette + [(0, 0, 0)] * 16)[:16])
    (OUT / f"{name}.json").write_text(json.dumps({"type": "sprite_palette"}, indent=4) + "\n")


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


def seen(colour):
    """The colour in CIELAB, where equal distances look equally different, also in dark pictures."""
    r, g, b = (v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in (c / 255 for c in colour))
    x, y, z = (t ** (1 / 3) if t > 0.008856 else 7.787 * t + 16 / 116
               for t in ((0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.95047, 0.2126 * r + 0.7152 * g + 0.0722 * b,
                         (0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.08883))
    return 116 * y - 16, 500 * (x - y), 200 * (y - z)


def centre(picture, map_width, map_height):
    left, top = (map_width - len(picture[0])) // 2, (map_height - len(picture)) // 2
    full = [[(0, 0, 0)] * map_width for _ in range(map_height)]
    for y, row in enumerate(picture):
        full[top + y][left:left + len(row)] = row
    return full


def write_still(name, picture, map_height=256):
    """Centre a picture in a map 256 px wide, 255 colours for any pixel: twice the video memory, so nothing lies over it."""
    full = [[gba(p) for p in row] for row in centre(picture, 256, map_height)]
    counts = histogram(p for row in full for p in row)
    palette = quantise(counts, 255)
    nearest = {c: 1 + min(range(len(palette)), key=lambda i: distance(c, palette[i])) for c in counts}
    write_bmp(OUT / f"{name}.bmp", [[nearest[p] for p in row] for row in full], ([(0, 0, 0)] + palette + [(0, 0, 0)] * 256)[:256])
    (OUT / f"{name}.json").write_text(json.dumps({"type": "regular_bg", "bpp_mode": "bpp_8"}, indent=4) + "\n")


def write_background(name, picture, map_width, map_height=256, most_palettes=8):
    """Centre a picture in a map of the given size, 15 colours per tile. None in it is transparent."""
    full = centre(picture, map_width, map_height)
    tiles = {}
    for ty in range(map_height // 8):
        for tx in range(map_width // 8):
            tiles[tx, ty] = histogram(full[ty * 8 + y][tx * 8 + x] for y in range(8) for x in range(8))
    used = [t for t in tiles if set(tiles[t]) - {(0, 0, 0)}]
    looks = {c: seen(c) for t in used for c in tiles[t]}

    def mean(counts):
        total = sum(counts.values())
        return tuple(sum(c[i] * n for c, n in counts.items()) / total for i in range(3))

    def nearest(counts, palette):
        """For each colour its place in the palette and how far off that looks."""
        entries = [(*seen(p), i) for i, p in enumerate(palette)]
        result = {}
        for c in counts:
            l, a, b = looks[c]
            off, i = min([((l - x) ** 2 + (a - y) ** 2 + (b - z) ** 2, i) for x, y, z, i in entries])
            result[c] = i, off
        return result

    def fitted(counts, palette, shade):
        """The palette moved to the means of its colours, unused and double places given to the worst shown colours."""
        for _ in range(3):
            groups = [{} for _ in palette]
            for c, (i, _) in nearest(counts, palette).items():
                groups[i][c] = counts[c]
            palette = sorted({shade(mean(g)) for g in groups if g})
            while len(palette) < 15:
                gains = {c: counts[c] * off for c, (_, off) in nearest(counts, palette).items() if shade(c) not in palette}
                if not gains:
                    break
                palette.append(shade(max(gains, key=gains.get)))
        return palette

    centres = quantise(histogram(tuple(round(v) for v in mean(tiles[t])) for t in used), most_palettes, shade=tuple)
    groups = {t: min(range(len(centres)), key=lambda i: distance(mean(tiles[t]), centres[i])) for t in used}
    palettes = [[(0, 0, 0)] for _ in centres]
    # The hardware's shades come last, as they are too coarse to move in small steps
    for shade in [tuple] * 10 + [gba] * 2:
        for g in range(len(palettes)):
            counts = {}
            for t in used:
                if groups[t] == g:
                    for c, n in tiles[t].items():
                        counts[c] = counts.get(c, 0) + n
            palettes[g] = fitted(counts, palettes[g], shade) if counts else [(0, 0, 0)]
        places = [nearest(looks, p) for p in palettes]
        groups = {t: min(range(len(palettes)), key=lambda g: sum(n * places[g][c][1] for c, n in tiles[t].items())) for t in used}
    indices = [[0] * map_width for _ in range(map_height)]
    for (tx, ty), g in groups.items():
        for y in range(ty * 8, ty * 8 + 8):
            for x in range(tx * 8, tx * 8 + 8):
                if full[y][x]:
                    indices[y][x] = g * 16 + 1 + places[g][full[y][x]][0]
    table = []
    for p in palettes:
        table += ([(0, 0, 0)] + p + [(0, 0, 0)] * 16)[:16]
    write_bmp(OUT / f"{name}.bmp", indices, table)
    (OUT / f"{name}.json").write_text(json.dumps({"type": "regular_bg", "bpp_mode": "bpp_4_manual"}, indent=4) + "\n")


def noise(generator, cells):
    """Smooth noise from 0 to 1 that repeats every 64 px."""
    grid = [[generator.random() for _ in range(cells)] for _ in range(cells)]

    def at(x, y):
        x, y = x % 64 * cells / 64, y % 64 * cells / 64
        i, j = int(x), int(y)
        u, v = ((t * t * (3 - 2 * t)) for t in (x - i, y - j))
        rows = [grid[(j + k) % cells][i] * (1 - u) + grid[(j + k) % cells][(i + 1) % cells] * u for k in (0, 1)]
        return rows[0] * (1 - v) + rows[1] * v
    return at


WELL_WATER = (26, 46, 52), (78, 112, 118)          # still, and its streaks of light
CISTERN_WATER = (20, 70, 96), (84, 142, 158)
WATER_LINE = (88, 136, 150)                       # where the Zisterne's water meets obstacles
UNDER_WATER = (22, 54, 70)                         # its water over the floor, as it shows


def under_water(pixel):
    return tuple(round(c * 0.35 + w * 0.65) for c, w in zip(pixel, UNDER_WATER))


def wet(frames, depth=8, follow=False):
    """The same figures standing in water: their lowest rows take its colour. With follow, for obstacles, it runs along
    their lower edge, below a bright line that reaches a little beside them."""
    bottom = max(y for y, row in enumerate(frames[0]) if any(row))
    top = min(y for y, row in enumerate(frames[0]) if any(row))
    depth = min(depth, (bottom + 1 - top) // 3)
    soaked = []
    for frame in frames:
        width = len(frame[0])
        picture = [list(row) for row in frame]
        for x in range(width):
            foot = max((y for y in range(len(frame)) if frame[y][x]), default=0) if follow else bottom
            line = foot + 1 - depth
            if foot < bottom - 10:
                continue
            for y in range(line, len(frame)):
                if frame[y][x]:
                    picture[y][x] = WATER_LINE if follow and y == line else under_water(frame[y][x])
                elif follow and y == line and any(frame[y][max(x - 2, 0):x + 3]):
                    picture[y][x] = WATER_LINE
        soaked.append(picture)
    return soaked


def write_water(name, covers, colours):
    """Water where covers(x, y) says so: still, with a few streaks of light. The streaks are phases of slow waves in
    the first 13 colours, which the game rotates; then comes the still water."""
    steps, still = 13, 14
    generator = random.Random(4)
    bend, shines = noise(generator, 4), noise(generator, 8)
    indices = [[0] * 512 for _ in range(256)]
    for y in range(180):
        for x in range(320):
            if covers(x, y):
                phase = 1 + int(((x + 4 * y) / 64 + bend(x, y)) * steps) % steps
                indices[y + 38][x + 96] = still if shines(x, y) < 0.6 else phase
    light = {0: 1, 1: 0.45, 12: 0.45}
    palette = [tuple(round(a + (b - a) * light.get(i, 0)) for a, b in zip(*colours)) for i in range(still)]
    write_bmp(OUT / f"{name}.bmp", indices, [(0, 0, 0)] + palette + [(0, 0, 0)])
    (OUT / f"{name}.json").write_text(json.dumps({"type": "regular_bg", "bpp_mode": "bpp_4"}, indent=4) + "\n")


def write_flooded(room, place, picture, covers, colours):
    """A room in three layers: what stands out of the water where covers(x, y) says so, the water, and the floor. The
    game shifts the lines of the floor by up to 1 px, so it reaches as far below the first."""
    cells = [[(x, y) for x in range(320)] for y in range(180)]
    write_background(f"{place}_walls", [[None if covers(x, y) else picture[y][x] for x, y in row] for row in cells], 512)
    floor = [[picture[y][x] if any(covers(x + d, y) for d in (-1, 0, 1)) else None for x, y in row] for row in cells]
    write_background(room, floor, 512, most_palettes=4)
    write_water(f"{place}_water", covers, colours)


def write_light(name):
    """A pillar of light, half transparent over the room: opening, wide, and two steps of its shimmer, 64 px each side by
    side. It is brightest in the middle, nearly as dark as the room at its edge, and ends in a pool on the floor in row 200."""
    dark, green, bright = (20, 44, 28), (96, 208, 88), (224, 255, 168)
    palette = [tuple(round(a + (b - a) * t) for a, b in zip(*pair))
               for pair, steps in (((dark, green), 9), ((green, bright), 6)) for t in (i / (steps - 1) for i in range(steps))]
    order = (0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)
    pillars = ((5, 0), (12, 0), (19, 0), (19, 1))
    rows = []
    for y in range(256):
        row = []
        for x in range(256):
            half, step = pillars[x // 64]
            across, down = x % 64 - 31.5, y - 200
            beam = max(0, 1 - (across / half) ** 2) * (0.8 + 0.2 * math.cos(across * 0.9 + step * math.pi)) if down <= 0 else 0
            reach = math.hypot(across / (half + 9), down / (half * 0.32 + 3))
            glow = max(beam, 0.75 * min(1, (1 - reach) * 3) if reach < 1 else 0)
            row.append(min(15, int(glow * 15 + order[y % 4 * 4 + x % 4] / 16)))
        # Beside the pillars the light under the staffs: streaks that repeat every 16 px across and 32 px down
        for x in range(256):
            wave = math.cos(2 * math.pi * (x / 16 + y / 32)) + 0.8 * math.cos(2 * math.pi * (x / 16 - y / 16)) + 0.5 * math.cos(2 * math.pi * y / 8)
            row.append(17 + min(14, max(0, int((wave / 2.3 + 1) / 2 * 15))))
        rows.append(row)
    violets = [tuple(round(a + (b - a) * (i / 14) ** 1.5) for a, b in zip((165, 60, 215), (255, 232, 255))) for i in range(15)]
    write_bmp(OUT / f"{name}.bmp", rows, [(0, 0, 0)] + palette + [(0, 0, 0)] + violets)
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


MOONLIGHT, MOONSHINE = (115, 164, 255), (222, 246, 255)


def outline(frame, step):
    """The moonstone ring's line around a figure. From step 1 to 8 a gleam crosses it, as in the original."""
    def drawn(x, y):
        return 0 <= x < 32 and 0 <= y < 32 and frame[y][x]

    middle = step * 7 - 1
    return [[None if frame[y][x] or not (drawn(x - 1, y) or drawn(x + 1, y) or drawn(x, y - 1) or drawn(x, y + 1)) else
             MOONSHINE if step and abs(x + y - middle) < 6 else MOONLIGHT for x in range(32)] for y in range(32)]


def red_iris(image):
    """The yellow pixels of the eye, found as in the original, in the red of the hearts."""
    def tinted(p):
        hue, saturation, value = colorsys.rgb_to_hsv(*(v / 255 for v in p[:3]))
        return (round(255 * value), round(45 * value), round(50 * value), p[3]) if saturation >= 0.5 and 0.06 <= hue <= 0.19 else p

    return [[tinted(p) for p in row] for row in image]


# Set by hand after the original's eye, as halving it leaves no round shape
EYE_COLOURS = {"o": (0, 0, 0), "W": (246, 238, 238), "P": (197, 172, 172), "M": (156, 115, 139),
               "L": (230, 41, 49), "r": (205, 8, 8), "d": (123, 8, 8), "k": (57, 0, 8)}
SMALL_EYE = ["...ooo...",
             "..oWWWo..",
             ".oWWWWPo.",
             "oWWLrrWPo",
             "oWWrkrWPo",
             "oWWrrdWPo",
             ".oWWWPPo.",
             "..oPPMo..",
             "...ooo..."]
LARGE_EYE = ["...oooo...",
             "..oWWWWo..",
             ".oWWddWPo.",
             "oWWLLrrWPo",
             "oWdLkkrdPo",
             "oWdrkkrdPo",
             "oWWrrrrWPo",
             ".oWWddPPo.",
             "..oPPPMo..",
             "...oooo..."]


def friend_eye(rows):
    return [[EYE_COLOURS.get(mark) for mark in row] for row in rows]


def overlaid(frame, picture, left, top):
    result = [list(row) for row in frame]
    for y, row in enumerate(picture):
        for x, p in enumerate(row):
            result[top + y][left + x] = p or result[top + y][left + x]
    return result


def ward(step):
    """A shot going out at the ring: it turns pale, opens to a circle and breaks up."""
    result = [[None] * 16 for _ in range(16)]
    radius = (0, 4.6, 6.2, 7.4)[step]
    for y in range(16):
        for x in range(16):
            r = math.hypot(x - 7.5, y - 7.5)
            if not step:
                result[y][x] = (255, 255, 255) if r < 1.6 else MOONSHINE if r < 2.8 else MOONLIGHT if r < 4 else None
            elif abs(r - radius) < 0.6 and (step < 2 or abs(math.sin(math.atan2(y - 7.5, x - 7.5) * 4)) < (0.85, 0.45)[step - 2]):
                result[y][x] = MOONSHINE if step == 1 else MOONLIGHT
    return result


def shine(picture, foot_x, foot_y):
    """A slanted strip of sunlight from the upper edge down to a brighter patch on the floor."""
    for y in range(len(picture)):
        middle = foot_x - (foot_y - y) * 0.364
        for x in range(len(picture[0])):
            strip = y <= foot_y and abs(x - middle) < 10
            patch = ((x - foot_x) / 18) ** 2 + ((y - foot_y) / 8) ** 2 < 1
            light = 0.09 * strip + 0.07 * patch
            picture[y][x] = tuple(min(255, round(c + light * s)) for c, s in zip(picture[y][x], (255, 235, 178)))


def water_drop():
    """A drop falling from the ceiling and its splash in three steps."""
    pale, blue = (222, 247, 255), (115, 165, 255)
    dots = (((3, 3, blue), (4, 3, blue), (3, 4, pale), (4, 4, pale), (3, 5, pale), (4, 5, blue)),
            ((2, 6, blue), (3, 5, pale), (4, 5, pale), (5, 6, blue)),
            ((1, 4, pale), (3, 3, blue), (4, 2, pale), (6, 4, blue), (3, 7, blue)),
            ((0, 6, blue), (2, 4, pale), (5, 3, blue), (7, 6, pale)))
    frames = []
    for frame in dots:
        frames.append([[None] * 8 for _ in range(8)])
        for x, y, colour in frame:
            frames[-1][y][x] = colour
    return frames


def spark():
    """A spark rising in the pillar of light: it lights up, shines and goes out."""
    white, pale, green = (255, 255, 255), (238, 238, 123), (189, 197, 49)
    small = ((3, 3, pale),)
    middle = ((3, 3, white), (2, 3, green), (4, 3, green), (3, 2, green), (3, 4, green))
    large = ((3, 3, white), (2, 3, pale), (4, 3, pale), (3, 2, pale), (3, 4, pale),
             (1, 3, green), (5, 3, green), (3, 1, green), (3, 5, green))
    frames = []
    for dots in (small, middle, large):
        frames.append([[None] * 8 for _ in range(8)])
        for x, y, colour in dots:
            frames[-1][y][x] = colour
    return frames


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


SPLINTERS = ("        |  ooooo |oLLLLMo |oMMMMDo | ooooo  |        |        |        ",
             "        |     oo |    oLo |   oLMo |  oLMo  | oLMo   | oDo    |  o     ",
             "   oo   |  oLMo  |  oLMo  |  oLMo  |  oLMo  |  oMDo  |   oo   |        ",
             "        |        |   oo   |  oLMo  |  oMDo  |   oo   |        |        ")


def splinters():
    """Bits of a broken crate: a plank lying, slanted and upright, and a chunk."""
    wood = {"o": (36, 22, 16), "D": (92, 58, 30), "M": (140, 92, 44), "L": (190, 136, 70)}
    return [[[wood.get(c) for c in row] for row in frame.split("|")] for frame in SPLINTERS]


def dust(age):
    """A puff of dust in four steps: rings of small clouds that spread and thin out."""
    result = [[None] * 32 for _ in range(32)]
    spread, size = (4, 7, 9, 11)[age], (6, 5, 3.4, 1.8)[age]
    for i in range(7):
        angle = 2 * math.pi * i / 7 + 0.4 * (i % 2)
        cx, cy = 15.5 + 1.15 * spread * math.cos(angle), 18 + 0.6 * spread * math.sin(angle) - age
        for y in range(32):
            for x in range(32):
                r = math.hypot(x - cx, y - cy)
                if r < size:
                    result[y][x] = (146, 104, 60) if r < size - 1.5 and y < cy + 1 else result[y][x] or (92, 62, 38)
    return result


def lantern_masks():
    """The upper left quarter of the lantern's circle, now and then a pixel wider, as in the demo."""
    return [[[(197, 123, 255) if math.hypot(63.5 - x, 63.5 - y) < radius else None for x in range(64)] for y in range(64)]
            for radius in (44, 45)]


def staff_masks():
    """The mask through which light falls on the floor under a standing staff: segments that turn around a ring, in eight
    steps, as the segmented circle of the original's crystal items. The hardware shows the light where it is not empty."""
    def disc(rx, ry):
        return {(x, y) for y in range(16) for x in range(32) if ((x - 15.5) / rx) ** 2 + ((y - 7.5) / ry) ** 2 <= 1}

    def turn(x, y):
        return math.atan2((y - 7.5) / 7, (x - 15.5) / 15) / (2 * math.pi)

    ring, band = disc(9.5, 4.2) - disc(8.2, 3.2), disc(15.5, 7.5) - disc(12.9, 5.8)
    masks = [ring | {p for p in band if (turn(*p) * 4 - step / 8) % 1 < 0.72} for step in range(8)]
    return [[[(197, 123, 255) if (x, y) in mask else None for x in range(32)] for y in range(16)] for mask in masks]


BUTTON_A = ("    oooooo    |  ooggggggoo  | oggggggggggo | ogggwwwwgggo |"
            "ogggwwggwwgggo|ogggwwggwwgggo|ogggwwwwwwgggo|ogggwwggwwgggo|"
            "ogggwwggwwgggo|ogggwwggwwgggo| oggggggggggo | oddggggggddo |"
            "  ooddddddoo  |    oooooo    ")


def button_a():
    colours = {"o": (16, 8, 8), "w": (246, 238, 238), "g": (90, 82, 82), "d": (65, 49, 65)}
    return place([[colours.get(c) for c in row] for row in BUTTON_A.split("|")], 16, 16, bottom=False)


def bar(width, share, colour, left=1, right=1):
    """One cell of a bar: dark frame, filled up to share pixels."""
    result = [[None] * width for _ in range(8)]
    for y in range(2, 6):
        for x in range(width):
            edge = y in (2, 5) or (left and x == 0) or (right and x == width - 1)
            result[y][x] = (16, 12, 20) if edge else colour if x - left < share else (60, 48, 60)
    return result


# Of its letters and their shade, counted from 0 without the transparent one
FONT_PLACES = 11, 13


def font(path, colours):
    """Butano's variable 8 x 16 font with the German letters and the ã it lacks. Text uses two colours, those given take other places."""
    data = path.read_bytes()
    start, height = struct.unpack("<I", data[10:14])[0], struct.unpack("<i", data[22:26])[0]
    palette = [(data[i + 2], data[i + 1], data[i]) for i in range(54, 54 + 64, 4)]
    # The transparent one as in every other sheet, or the hardware would need two palettes
    palette = [KEY] + [colours.get(i, c) for i, c in enumerate(palette[1:])]
    lines = [data[start + 4 * y:start + 4 * y + 4] for y in reversed(range(height))]
    rows = [[v for byte in line for v in (byte >> 4, byte & 15)] for line in lines]
    glyphs = {c: rows[(ord(c) - 33) * 16:(ord(c) - 32) * 16] for c in "ao"}
    bright, dark = 14, 12
    dots = [[{"e": bright, "c": dark}.get(c, 0) for c in row] for row in ("eec.eec.", "ccc.ccc.")]
    sharp = [".eeeec..", "eecceec.", "eec.eec.", "eeceecc.", "eec.eec.", "eec.eec.", "eeceecc.", "cccccc.."]
    for c in "ao":
        rows += glyphs[c][:4] + dots + glyphs[c][6:]
    blank = [[0] * 8]
    rows += blank * 5 + [[{"e": bright, "c": dark}.get(c, 0) for c in row] for row in sharp] + blank * 3
    # An a with the tilde of the n, which comes 13th after the letters of ASCII
    n = (94 + 13) * 16
    rows += rows[n:n + 6] + glyphs["a"][6:]
    write_bmp(OUT / "font.bmp", rows, palette)
    (OUT / "font.json").write_text(json.dumps({"type": "sprite", "height": 16}, indent=4) + "\n")

    # The countdown's 1, 2 and 3: the same letters three times as large, in the middle of 32 x 64
    numbers = []
    for c in "123":
        glyph = rows[(ord(c) - 33) * 16:(ord(c) - 32) * 16]
        used = [(x, y) for y in range(16) for x in range(8) if glyph[y][x]]
        left, right = min(x for x, _ in used), max(x for x, _ in used)
        top, bottom = min(y for _, y in used), max(y for _, y in used)
        x0, y0 = 16 - 3 * (right - left + 1) // 2, 32 - 3 * (bottom - top + 1) // 2
        number = [[0] * 32 for _ in range(64)]
        for x, y in used:
            for i in range(9):
                number[y0 + 3 * (y - top) + i // 3][x0 + 3 * (x - left) + i % 3] = glyph[y][x]
        numbers += number
    write_bmp(OUT / "countdown.bmp", numbers, palette)
    (OUT / "countdown.json").write_text(json.dumps({"type": "sprite", "height": 64}, indent=4) + "\n")
    return palette[1:]


def tinted(image, tint):
    """A spell book in its colour, its pages as they are, as the original does."""
    return [[p if 7 <= x < 32 and 24 <= y < 32 else (*(round(v * t) for v, t in zip(p, tint)), p[3])
             for x, p in enumerate(row)] for y, row in enumerate(image)]


def slot(size, radius):
    """The frame of the carried item as in Whining of Meli-Sack, halved: a light rim, and its half transparent back with a shadow."""
    def inside(x, y, edge):
        low, high = edge + radius - 0.5, size - edge - radius - 0.5
        dx, dy = max(low - x, x - high, 0), max(low - y, y - high, 0)
        return dx * dx + dy * dy <= radius * radius if radius else dx == dy == 0
    rim, back = ([[None] * 32 for _ in range(32)] for _ in range(2))
    left = (32 - size) // 2
    for y in range(size):
        for x in range(size):
            if inside(x, y, 0):
                grey = round(255 * (0.95 - 0.4 * y / (size - 1)))
                edge = min(x, y, size - 1 - x, size - 1 - y) < 1 or not all(inside(x + i, y + j, 0) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                if edge:
                    rim[left + y][left + x] = (grey, grey, grey)
                # The hardware blends all by half, so every other pixel makes it a quarter
                if (x + y) % 2:
                    back[left + y][left + x] = (0, 0, 0)
                if not inside(x, y + 1, 0):
                    back[left + y + 1][left + x] = (0, 0, 0)
    return rim, back


def map_cell(fill, rim, symbol=()):
    """A room of the map with a dark symbol in its middle."""
    result = [[None] * 32 for _ in range(16)]
    for y in range(1, 14):
        for x in range(6, 25):
            side, end = x in (6, 24), y in (1, 13)
            if not (side and end):
                result[y][x] = rim if side or end else fill
    for y, row in enumerate(symbol, 7 - len(symbol) // 2):
        for x, pixel in enumerate(row, 12):
            if pixel == "#":
                result[y][x] = (40, 36, 48)
    return result


def panel(picture, left, top, width, height, radius=11):
    """A rounded panel of the pause screen, dark with a light rim."""
    def inside(x, y, edge):
        dx = max(left + radius - x, x - (left + width - 1 - radius), 0)
        dy = max(top + radius - y, y - (top + height - 1 - radius), 0)
        if not (left + edge <= x < left + width - edge and top + edge <= y < top + height - edge):
            return False
        return not (dx and dy) or dx * dx + dy * dy <= (radius - edge + 0.3) ** 2

    for y in range(top, top + height):
        for x in range(left, left + width):
            for edge, colour in ((1, (206, 206, 214)), (2, (110, 110, 124)), (3, (44, 41, 58))):
                if inside(x, y, edge):
                    picture[y][x] = colour


def menu(panels, places):
    """The pause screen behind its texts and icons."""
    picture = [[(0, 0, 0)] * 240 for _ in range(160)]
    for box in panels:
        panel(picture, *box)
    for left, top in places:
        for y in range(20):
            for x in range(20):
                side, end = x in (0, 19), y in (0, 19)
                if not (side and end):
                    picture[top + y][left + x] = (74, 70, 92) if side or end else (56, 53, 72)
    return picture


# The game on the game box: "#" is a dark pixel, "." a light one, which the figures leave clear and draw as "o"
# The bricks are dark and the joints light, at the bottom and the right of each: so one wall fits beside and under any
# other, without double lines or open edges
BOX_TILES = """
........ ###.#### .#.#.#.#
........ ###.#### .#.#.#.#
........ ###.#### ########
........ ........ .#.#.#.#
........ #######. .#.#.#.#
........ #######. ########
........ #######. .#.#.#.#
........ ........ .#.#.#.#
"""
# The marks of the ups: damage, rate, speed and health, the line above them in the menu, a heart that heals
BOX_ICONS = """
......## ........ .####... ######## ........ .##.##..
.....### ........ .####... ##.##.## ........ #######.
....###. ##.##.## .####... #......# ........ #######.
#..###.. ##.##.## .#####.. #......# ######## #######.
####.... ##.##.## .####### ##....## ........ .#####..
.###.... ........ .####### ###..### ######## ..###...
####.... ........ ........ ######## ........ ...#....
#..#.... ........ .####### ........ ........ ........
"""
BOX_FIGURES = """
..####.. ..####.. ..####.. ..####.. ........ ...#.... ........ ..####.. .##.##.. .##.##.. oo..oo.. ........ .#...... ........ .....##. ..####..
.######. .######. .######. .######. ........ .#####.. ........ .#....#. #######. #..#..#. oo..oo.. oo..oo.. ..#.###. ........ .....### ..####..
.#.##.#. .######. .###.#.. .###.#.. .#...... ...#.... ........ .##..##. #######. #.....#. ........ ........ #####.## ##....## ....#### ...##...
.######. .######. .######. .######. .####### ...#.... ...##... ..#..#.. #######. #.....#. ........ ........ .####### ######## ...###.. ...##...
..####.. ..####.. ..####.. ..####.. .#...... ...#.... ...##... .######. .#####.. .#...#.. ........ ........ .####### ######## ..###... ...##...
.######. .######. .#####.. .#####.. .#...... ...#.... ........ ...##... ..###... ..#.#... ........ ........ #####.## ##....## ####.... ...##...
#.####.# #.####.# .######. .######. ........ ...#.... ........ ..####.. ...#.... ...#.... ........ ........ #.#.###. ........ ###..... ..####..
..#..##. .##..#.. ..#..#.. ...##... ........ ...#.... ........ ..#..##. ........ ........ ........ ........ .#...... ........ .##..... ..####..
"""

# Twice as large: the big skeleton, the same dazed, and the slime of the last room
BOX_GIANTS = """
....########.... ....########.... ................
...#........#... ...#........#... ................
..#..........#.. ..#..........#.. ................
..#.###..###.#.. ..#.#.#..#.#.#.. ................
..#.###..###.#.. ..#..#....#..#.. ................
..#....##....#.. ..#.#.#..#.#.#.. ................
...#........#... ...#........#... .....######.....
....#.#..#.#.... ....#.#..#.#.... ...##......##...
.....######..... .....######..... ..#..........#..
##.....##.....## .......##....... ..#..#....#..#..
#.############.# ...##########... .#...#....#...#.
#......##......# ..#....##....#.. .#............#.
...##########... ..#.########.#.. .#...#.##.#...#.
.......##....... .......##....... .#....#..#....#.
.....######..... .....######..... ..#..........#..
....##....##.... ....##....##.... ..############..
"""


def box_pictures(path):
    """The picture of the game on the game box in 8 x 8 tiles: a clear one, floor, wall, door, the characters from ! to z,
    the title row by row and the marks of the ups. As sprites: the figure from the front, from behind and from the side in two steps, the sword
    to the side and down, the shot, a skeleton, a heart full and empty,
    the eyes in the title's gate open and half shut, the player lying, a turning bone, the digits."""
    data = path.read_bytes()
    start, height = struct.unpack("<I", data[10:14])[0], struct.unpack("<i", data[22:26])[0]
    lines = [data[start + 4 * y:start + 4 * y + 4] for y in reversed(range(height))]
    glyphs = [[2 * (v == 1) for byte in line for v in (byte >> 4, byte & 15)] for line in lines]

    # The font's small letters are thinner than its capitals, so each pixel also fills the one to its right. An m would
    # fill up
    def glyph(c):
        if c == "m":
            return [[2 * (p == "#") for p in row] for row in ["........"] * 2 + ["######.."] + ["#.#.##.."] * 4 + ["........"]]
        rows = glyphs[(ord(c) - 33) * 8:(ord(c) - 32) * 8]
        return [[max(row[max(x - 1, 0):x + 1]) for x in range(8)] for row in rows] if c.islower() else rows

    # The font leaves its last row free; the first one keeps the letters off a wall above them
    def lower(tile):
        return tile[-1:] + tile[:-1]

    def tiles(text):
        return [[[{"#": 2, "o": 1}.get(c, 0) for c in row] for row in tile] for tile in zip(*(row.split() for row in text.split("\n")[1:-1]))]

    title = [[2 * (p[1] < 100) for p in row] for row in read_png(ART / "title.png")]
    palette = ([KEY, (165, 190, 60), (24, 48, 24)] + [(0, 0, 0)] * 16)[:16]
    background = tiles(BOX_TILES) + [lower(glyph(chr(c))) for c in range(ord("!"), ord("z") + 1)] + cells(title, 8, 8) + tiles(BOX_ICONS)
    write_bmp(OUT / "box_tiles.bmp", [[0] * 8] * 8 + [[p or 1 for p in row] for tile in background for row in tile], palette)
    (OUT / "box_tiles.json").write_text(json.dumps({"type": "regular_bg_tiles", "bpp_mode": "bpp_4"}, indent=4) + "\n")
    write_bmp(OUT / "box_shades.bmp", [[0] * 8] * 8, palette)
    (OUT / "box_shades.json").write_text(json.dumps({"type": "bg_palette", "bpp_mode": "bpp_4", "colors_count": 16}, indent=4) + "\n")
    figures = tiles(BOX_FIGURES) + [glyph(c) for c in "0123456789"]
    write_bmp(OUT / "box_figures.bmp", [row for tile in figures for row in tile], palette)
    (OUT / "box_figures.json").write_text(json.dumps({"type": "sprite", "height": 8}, indent=4) + "\n")
    write_bmp(OUT / "box_giants.bmp", [row for tile in tiles(BOX_GIANTS) for row in tile], palette)
    (OUT / "box_giants.json").write_text(json.dumps({"type": "sprite", "height": 16}, indent=4) + "\n")


def main():
    source = Path(sys.argv[1])
    assets = source / "assets"
    OUT.mkdir(exist_ok=True)

    def half(path):
        return halve_figure(read_png(assets / path))

    front = {i: ((14, 14), (18, 14)) for i in (0, 5, 9)} | {8: ((15, 14), (19, 14))} | {i: ((14, 15), (18, 15)) for i in (37, 44)}
    staff_sheet = player_sheet(read_png(assets / "player/player.png"),
                               front | {36: ((15, 15), (19, 15)), 12: ((20, 14),), 16: ((21, 14),), 20: ((21, 16),), 21: ((20, 17),)},
                               {0: (2, 0, 18, 21, 31), 4: (4, 5, 18, 21, 26), 12: (2, 12, 17, 22, 31), 16: (4, 16, 17, 22, 24),
                                24: (2, 24, 17, 23, 31), 28: (4, 28, 17, 23, 27)})
    sword_sheet = player_sheet(read_png(assets / "player/player_sword.png"),
                               front | {36: ((14, 15), (18, 15)), 12: ((20, 14),), 16: ((20, 14),), 20: ((20, 17),), 21: ((21, 17),)},
                               {0: (2, 0, 18, 32, 0), 4: (4, 5, 18, 32, 0), 12: (2, 12, 17, 32, 0), 16: (4, 16, 17, 32, 0),
                                24: (2, 24, 17, 32, 0), 28: (4, 28, 17, 32, 0)})
    # The colours are those of the plainly halved original. The few pixels of the staff's crystal count more, or the
    # browns of the cloak take all colours
    staff_plain, sword_plain = (cells(half(f"player/{name}.png"), 32, 32) for name in ("player", "player_sword"))
    crystal = [[[p for p in row if p and p[2] > p[1] + 50] for row in frame] for frame in staff_plain]
    palette = shared_palette([staff_plain, wet(staff_plain)] + [crystal] * 6)
    # Two of its own under water, or the legs there become one patch; the two the dry figure misses least make room
    dry = histogram(p for f in staff_sheet for row in f for p in row)
    while len(palette) > 13:
        palette.remove(min(palette, key=lambda out: sum(n * min(distance(c, p) for p in palette if p != out) for c, n in dry.items())))
    palette += quantise(histogram(under_water(p) for f in staff_plain for row in f[-9:] for p in row if p), 2)
    write_sprite("player", staff_sheet, (32, 32), palette)
    write_sprite("player_wet", wet(staff_sheet), (32, 32), palette)
    palette = shared_palette([sword_plain, wet(sword_plain)])
    write_sprite("player_sword", sword_sheet, (32, 32), palette)
    write_sprite("player_sword_wet", wet(sword_sheet), (32, 32), palette)
    # What shows of it above the well's water
    write_sprite("player_wading", [frame[:23] + [[None] * 32] * 9 for frame in sword_sheet], (32, 32), palette)

    # One palette for all of them, so a wave's colour takes only one more; the tints are the original's
    figures = {name: cells(half(f"enemies/{file}.png"), 32, 32)
               for name, file in (("zombie", "zombie"), ("warrior", "skeleton_warrior"), ("mage", "skeleton_mage"))}
    palette = shared_palette(list(figures.values()) + [wet(figure) for figure in figures.values()])
    for name, figure in figures.items():
        write_sprite(name, figure, (32, 32), palette)
        write_sprite(f"{name}_wet", wet(figure), (32, 32), palette)
    # In their colours, as it comes among them: so it takes no palette more. No water where it lives
    write_sprite("small_spider", cells(half("enemies/spider.png"), 32, 32), (32, 32), palette)
    write_sprite("thrower", cells(half("enemies/skeleton.png"), 32, 32), (32, 32), palette)
    # As large as the original's skeleton throws it
    bone = [[(*p, 255) if p else (0, 0, 0, 0) for p in row] for row in resize(read_png(assets / "enemies/projectiles/bone_0.png"), 20, 20)]
    write_sprite("bone", [place(halve_figure(bone), 16, 16, bottom=False)], (16, 16), palette)
    # The water keeps its colour on them
    dry = {min(palette, key=lambda c: distance(p, c)) for figure in figures.values() for p in histogram(p for f in figure for row in f for p in row)}
    water = set(palette) - dry
    # The alchemist and its cauldron live in the places of the font's palette that no text uses, as none of the 16 is left.
    # The glow takes the water's places, which the tints of a coloured wave leave out
    wizard = cells(half("enemies/alchimyst.png"), 32, 32)
    pot = [row[4:28] for row in read_png(assets / "enemies/projectiles/cauldron.png")[6:25]]
    pots = [[[pixel[:3] if pixel[3] >= 128 else None for x in range(w) for pixel in [pot[(2 * y + 1) * 19 // (2 * h)][(2 * x + 1) * 24 // (2 * w)]]]
             for y in range(h)] for w, h in ((16, 13), (21, 17))]
    glows = [p for picture in pots for row in picture for p in row if p and p[0] > max(p[2] + 70, 120)]
    glow_places = [i for i, colour in enumerate(palette) if colour in water]
    grey_places = [i for i in range(15) if i not in glow_places and i not in FONT_PLACES]
    greys, glows = quantise(histogram(p for f in wizard for row in f for p in row if p), len(grey_places)), quantise(histogram(glows), len(glow_places))
    font_colours = dict(zip(grey_places, greys)) | dict(zip(glow_places, glows))
    for name, tint in (("yellow", (1, 0.9, 0.25)), ("red", (0.85, 0.2, 0.2)), ("blue", (0.45, 0.6, 1)), ("green", (0.4, 0.9, 0.3)), ("black", (0.4, 0.4, 0.4))):
        write_palette(f"enemy_{name}", [colour if colour in water else tuple(round(v * t) for v, t in zip(colour, tint)) for colour in palette])

    boss = boss_sheet(read_png(assets / "bosses/slime_boss.png"), (".KK.", "KKWK", "KRRK", "KRRK", ".KK."), -2, -1,
                      {0: (54, 76, 11), 1: (55, 73, 11), 2: (56, 74, 11), 3: (54, 77, 11),
                       8: (53, 57, 14), 9: (53, 51, 15), 10: (53, 51, 15), 11: (55, 81, 11)})
    slimelet = [place(c, 32, 32) for c in cells(half("enemies/slimelet.png"), 20, 20)]
    glob = [half("enemies/projectiles/slime_glob.png")]
    (boss, slimelet, glob), palette = settle([boss, slimelet, glob], 15, "WR")
    write_sprite("boss", boss, (64, 64), palette)
    write_sprite("slimelet", slimelet, (32, 32), palette)
    write_sprite("glob", glob, (16, 16), palette)

    # They live in the water only. Its colours are chosen apart, or they show as grey dots in the fur
    rat = boss_sheet(read_png(assets / "bosses/rat_boss.png"), (".KK.", "KWKK", "KKKK", "rDDr"), -1, -1,
                     {0: (63, 74, 15), 1: (64, 71, 15), 2: (65, 73, 15), 3: (63, 71, 15), 4: (62, 72, 15), 5: (57, 58, 15), 6: (68, 74, 15),
                      7: (65, 75, 15), 8: (62, 69, 15), 9: (60, 37, 15), 10: (60, 42, 15), 11: (64, 69, 15), 12: (72, 59, 14), 13: (76, 68, 12)})
    ratling = [place(c, 32, 32) for c in cells(half("enemies/ratling.png"), 24, 16)]
    bag = [place(half("enemies/projectiles/plague_bag.png"), 32, 32, bottom=False)]
    (rat, ratling, bag), palette = settle([rat, ratling, bag], 11, "WD")
    palette += quantise(histogram(under_water(p) for f in rat for row in f[-12:] for p in row if p), 3)
    palette.sort(key=sum)                          # so the water stays darker than the fur while it burns
    write_sprite("rat", wet(rat), (64, 64), palette)
    write_sprite("ratling", wet(ratling, 4), (32, 32), palette)
    write_sprite("bag", bag, (32, 32), palette)

    spider = boss_sheet(read_png(assets / "bosses/spider_boss.png"), (".rr.", "rRWr", "rRRr", ".rr."), -2, -1,
                        {i: (x, y, 5) for i, x, y in
                         ((0, 62, 93), (1, 62, 91), (2, 62, 90), (3, 62, 91), (4, 62, 93), (5, 62, 101), (6, 62, 86), (7, 62, 80), (8, 63, 93),
                          (9, 63, 77), (10, 63, 76), (11, 63, 86), (12, 62, 93), (13, 60, 71), (14, 60, 71), (15, 61, 84), (16, 62, 93), (17, 58, 93))})
    spiderling = [place(c, 32, 32) for c in cells(half("enemies/spiderling.png"), 16, 16)]
    web = [place(half("enemies/projectiles/web_ball.png"), 32, 32, bottom=False)]
    (spider, spiderling, web), palette = settle([spider, spiderling, web], 15, "W")
    write_sprite("spider", spider, (64, 64), palette)
    write_sprite("spiderling", spiderling, (32, 32), palette)
    write_sprite("web", web, (32, 32), palette)

    troll = boss_sheet(read_png(assets / "bosses/troll_boss.png"), ("KOo", ".K."), -1, 0,
                       {i: (x, y, 6) for i, x, y in
                        ((0, 76, 72), (1, 76, 71), (2, 76, 69), (3, 76, 69), (7, 76, 71), (8, 72, 72), (9, 73, 73), (10, 81, 73), (11, 80, 72))})
    bones = [place(half(f"enemies/projectiles/{name}.png"), 32, 32, bottom=False) for name in ("bone_ball_arc", "bone_pile")]
    (troll, bones), palette = settle([troll, bones], 15, "O")
    write_sprite("troll", troll, (64, 64), palette)
    write_sprite("bones", bones, (32, 32), palette)

    hearts = [place(half(f"ui/heart_{state}.png"), 16, 16, bottom=False) for state in ("empty", "half", "full")]
    drops = [place(half(f"pickups/{name}.png"), 16, 16, bottom=False) for name in ("heart_half", "heart", "key", "crystal")]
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
    write_sprite("slot", slot(22, 4), (32, 32), palette)
    write_sprite("staff_mask", staff_masks(), (32, 16), palette)
    write_sprite("lantern_mask", lantern_masks(), (64, 64), palette)
    write_sprite("button_a", [button_a()], (16, 16), palette)
    # The friends take these colours, as no palette is left for their own. The original tints the eye's iris, too
    write_sprite("eye", [place(friend_eye(SMALL_EYE), 16, 16, bottom=False)], (16, 16), palette)
    wings = cells(halve_figure(red_iris(read_png(assets / "items/eye_flying.png"))), 24, 16)
    write_sprite("eye_flying", [overlaid(place(f, 32, 16), friend_eye(LARGE_EYE), 11, 4) for f in wings], (32, 16), palette)
    # Three quarters as large as its sheet, as in the original
    skunk = [resize(f, 36, 36) for f in cells(read_png(assets / "items/skunk_figure.png"), 48, 48)]
    skunk = [place(halve_figure([[(*p, 255) if p else (0, 0, 0, 0) for p in row] for row in f]), 32, 32) for f in skunk]
    write_sprite("skunk", skunk, (32, 32), palette)
    # The palette has no colour of the water, so what is below it does not show at all
    write_sprite("skunk_wet", [f[:27] + [[p and (197, 172, 172) for p in f[27]]] + [[None] * 32] * 4 for f in skunk], (32, 32), palette)

    staff = [place(half("player/staff.png"), 16, 32)]
    purple = [orb((255, 255, 255), (250, 200, 255), (222, 110, 255))]
    # The original tints them (1, 0.8, 0.55) with the ember beetle; in colours the chestnut and the red ones have
    warm = [orb((255, 255, 255), (246, 205, 98), (255, 120, 100))]
    slime = [orb((255, 255, 255), (240, 240, 120), (200, 190, 40))]
    red = [orb((255, 255, 255), (255, 120, 100), (200, 20, 24))]
    # In colours the others have, as the palette is full
    white = [orb((255, 255, 255), (235, 235, 245), (150, 170, 180))]
    fire = [orb((240, 240, 120), (246, 205, 98), (255, 120, 100))]
    # Whatever poisons
    poison = [orb((240, 240, 120), (90, 214, 66), (90, 214, 66))]
    # Dark, but with a light rim, or it would hardly show on the floor
    slowing = [orb((255, 255, 255), (57, 49, 57), (255, 255, 255))]
    bone = [orb((255, 255, 255), (255, 255, 255), (164, 131, 41))]
    # Its yellow is the slime's, as the palette is full
    health = [bar(8, n, (200, 190, 40), 0, 0) for n in range(9)]
    palette = shared_palette([staff, wet(staff)])
    write_sprite("staff", staff, (16, 32), palette)
    write_sprite("staff_wet", wet(staff), (16, 32), palette)
    slashes = [slash(direction, width) for direction in ((1, 0), (0, 1)) for width in (5, 3)]
    drops_of_water = water_drop()
    # The lights and the drops need 12 colours, the chestnut takes the rest
    lights = shared_palette([purple, slime, red, poison, health, slashes, drops_of_water])
    chestnut = halve_figure(read_png(assets / "items/chestnut.png"))
    # Only in its own colours and the lights' black: their yellow and green would speckle it
    dark = min(lights, key=sum)
    browns = quantise(histogram(p for row in chestnut for p in row if p and sum(p) > 120), 15 - len(lights))
    chestnut = [[p and min([dark, *browns], key=lambda c: math.dist(c, p)) for p in row] for row in chestnut]
    palette = lights + browns
    write_sprite("chestnut", [chestnut], (16, 16), palette)
    write_sprite("drop", drops_of_water, (8, 8), palette)
    write_sprite("spark", spark(), (8, 8), palette)
    write_sprite("slash", slashes, (32, 32), palette)
    write_sprite("shot", purple + warm + poison, (8, 8), palette)
    write_sprite("ward", [ward(step) for step in range(4)], (16, 16), palette)
    # The rows of a living, unhurt figure: first with the plain line, then with each step of the gleam
    for name, sheet in (("player_outline", staff_sheet), ("player_sword_outline", sword_sheet)):
        write_sprite(name, [outline(frame, step) for step in range(9) for frame in sheet[:36]], (32, 32), palette)
    write_sprite("enemy_shot", slime + red + white + fire + poison + bone + slowing, (8, 8), palette)
    write_sprite("health_bar", health, (8, 8), palette)

    groups = (("arch", "block_moss", "block_overgrown", "block_stack", "pillar_cross", "pillar_vine", "sarcophagus",
               "statue_niche", "tablet", "wall_broken", "wall_niche", "column_base", "column_stump"),
              ("rock_spire", "rocks_pile", "rocks_small", "ruin_fern"),
              ("banner", "barrel", "crate", "pots"))
    chests = [place(half(f"pickups/chest_{state}.png"), 32, 32) for state in ("closed", "locked", "open", "locked_open")]
    # The few golden pixels of the lock count more, or the browns take all colours
    gold = [[[p for p in row if p and p[0] > p[2] + 90] for row in chest] for chest in chests]
    for group in groups:
        pictures = {name: half(f"rooms/obstacles/{name}.png") for name in group}
        with_chests = "crate" in group
        soaked = {name: wet([picture], follow=True)[0] for name, picture in pictures.items()}
        palette = shared_palette([list(pictures.values()), list(soaked.values())] +
                                 ([chests, wet(chests, follow=True)] + [gold] * 12 if with_chests else []))
        if with_chests:
            write_sprite("chest", chests, (32, 32), palette)
            write_sprite("chest_wet", wet(chests, follow=True), (32, 32), palette)
            write_sprite("splinter", splinters(), (8, 8), palette)
            write_sprite("plague_bag", [halve_figure(read_png(assets / "items/plague_bag.png"))], (16, 16), palette)
            # Thrown, its pieces are the same
            write_sprite("wine_barrel", [halve_figure(read_png(assets / "items/wine_barrel.png"))], (16, 16), palette)
            write_sprite("dust", [dust(age) for age in range(4)], (32, 32), palette)
        for name, picture in pictures.items():
            # A picture with nothing above its lowest 32 rows takes half the video memory
            width, height = 32 if len(picture[0]) <= 32 else 64, 64 if any(p for row in picture[:-32] for p in row) else 32
            for sheet, look in ((name, picture), (f"{name}_wet", soaked[name])):
                write_sprite(sheet, [place(look[-height:], width, height)], (width, height), palette)

    doors = [half(f"rooms/door_{state}.png") for state in ("closed", "locked", "open", "stairs")]
    # The water runs into the doorway from where it ends at the wall; the side doors stand 2 px further from the floor
    wet_doors, wet_side_doors = ([[[p and (p if y < edge else under_water(p)) for p in row]
                                   for y, row in enumerate(d)] for d in doors] for edge in (14, 16))
    palette = shared_palette([doors, wet_doors])
    for name, upright, side in (("", doors, doors), ("_wet", wet_doors, wet_side_doors)):
        write_sprite(f"door{name}", [place(d, 64, 32, bottom=False) for d in upright], (64, 32), palette)
        write_sprite(f"door_side{name}", [place(turn(d), 32, 64, bottom=False) for d in side], (32, 64), palette)

    # In the order of game::Item
    items = {"feather": "wind_feather", "sneakers": "sneaker", "dried_meat": "dried_meat", "stew": "broth", "bread": "bread",
             "bean": "magic_bean", "needle": "needle", "box": "tv", "music_box": "radio",
             "snake": "three_tounged_snake", "ball": "bouncy_ball_2", "arrow": "ghost_arrow", "chestnut": "chestnut",
             "frog": "inflated_frog", "package": "package", "goblin_juice": "mate", "ferry_coin": "coin_ferryman", "key_ring": "keys",
             "evil_spell": "evil_spell", "eel": "wavy_eel", "evergreen": "evergreen_heart", "map": "map", "ring": "ring_moon",
             "eye": "eye", "skunk": "skunk", "fire_beetle": "fire_beetle",
             "wine_barrel": "wine_barrel", "wasp_nest": "wasp_nest", "dartboard": "false_wine",
             "lantern": "lantern", "rotten_egg": "bad_egg", "ham": "ham", "plague_bag": "plague_bag", "belladonna": "belladonna"}
    pictures = {name: halve_figure(read_png(assets / f"items/{file}.png")) for name, file in items.items()}
    pictures["game_box"] = [[p[:3] if p[3] >= 128 else None for p in row] for row in read_png(ART / "item.png")]
    pictures["eye"] = halve_figure(red_iris(read_png(assets / "items/eye.png")))
    # The pause shows all items at once, and their palettes nearly fill the hardware's 16
    alike = [("box", "music_box", "package", "goblin_juice", "key_ring"), ("chestnut", "ferry_coin", "frog", "evil_spell"),
             ("feather", "eel", "belladonna", "game_box"), ("ball", "fire_beetle"), ("stew", "evergreen"), ("snake", "map", "wasp_nest"), ("arrow", "ring"),
             ("sneakers", "eye"), ("needle", "skunk", "dartboard"), ("dried_meat", "wine_barrel", "rotten_egg"),
             ("bread", "lantern", "plague_bag"), ("bean", "ham")]
    palettes = {name: shared_palette([[pictures[other] for other in group]]) for group in alike for name in group}
    for name, picture in pictures.items():
        write_sprite(f"item_{name}", [picture], (16, 16), palettes.get(name))

    # The one-use items, in the order of game::PickupKind, share one palette, as one may lie while another is carried
    book = read_png(assets / "items/book_2.png")
    uses = {f"{name}_book": [halve_figure(tinted(book, tint))]
            for name, tint in (("speed", (1.15, 1.1, 0.3)), ("range", (0.45, 0.65, 1.2)), ("damage", (1.15, 0.35, 0.4)), ("rate", (1.25, 0.65, 0.2)))}
    uses |= {name: [halve_figure(read_png(assets / f"items/{file}.png"))] for name, file in (("herbs", "glas_herbs"), ("glass_ball", "glass_ball"), ("cross", "cross"))}
    # Each book keeps a light and a dark of its own colour, the rest is shared
    covers = [quantise(histogram(p for row in uses[f"{name}_book"][0][3:12] for p in row), 4)[1:4:2] for name in ("speed", "range", "damage", "rate")]
    palette = sum(covers, []) + quantise(histogram(p for frames in (uses["herbs"], uses["glass_ball"], uses["speed_book"]) for row in frames[0] for p in row), 7)
    for name, picture in uses.items():
        write_sprite(f"item_{name}", picture, (16, 16), palette)

    # The map's rooms: unknown, visited, the player's, the boss's before and after the visit, and those with
    # something left behind in gold; the symbols are the original's, which it draws from shapes
    dot = ["..###..", ".#####.", "#######", "#######", "#######", ".#####.", "..###.."]
    heart = [".##.##.", "#######", "#######", "#######", ".#####.", "..###..", "...#..."]
    chest = ["#######", "#######", ".......", "#######", "#######", "#######", "#######"]
    diamond = ["...#...", "..###..", ".#####.", "#######", ".#####.", "..###..", "...#..."]
    gold = (232, 184, 80), (255, 224, 136)
    write_sprite("map", [map_cell((56, 52, 70), (92, 88, 108)), map_cell((96, 104, 84), (150, 160, 130)),
                         map_cell((214, 214, 190), (255, 255, 255), dot), map_cell((96, 36, 48), (136, 60, 72)),
                         map_cell((166, 31, 31), (224, 88, 80)), *(map_cell(*gold, symbol) for symbol in (heart, chest, diamond))], (32, 16))
    write_background("menu", menu(((4, 4, 136, 88), (144, 4, 92, 88), (4, 96, 232, 58)),
                                  [(11 + 22 * x, 102 + 24 * y) for y in range(2) for x in range(10)]), 256)
    write_background("menu_debug", menu(((4, 4, 232, 150),), ()), 256)
    letters = font(OUT.parent / "third_party/butano/common/graphics/common_variable_8x16_font.bmp", font_colours)
    write_sprite("alchemist", [[[p and min(greys, key=lambda c: distance(p, c)) for p in row] for row in f] for f in wizard], (32, 32), letters)
    write_sprite("cauldron", [place(picture, 32, 32, bottom=False) for picture in pots], (32, 32), letters)
    write_sprite("shadow", [ellipse(17, 6, 32, 16), ellipse(23, 8, 32, 16)], (32, 16), letters)
    write_sprite("boss_shadow", [ellipse(56, 14, 64, 32)], (64, 32), letters)

    def solid(picture):
        return [[p or (0, 0, 0) for p in row] for row in picture]

    for theme in ("depths", "cistern", "crypt", "threshold"):
        picture = solid(halve(read_png(assets / f"rooms/{theme}/background.png")))
        if theme == "crypt":
            # Two cages hang on short chains from the upper edge, beside the banners
            for cage, x in (("cage_01", 44), ("cage_02", 256)):
                paste(picture, half(f"rooms/crypt/{cage}.png")[12:], x, 0)
        if theme == "threshold":
            for x, y in ((92, 128), (120, 128), (236, 96)):
                shine(picture, x, y)
        if theme == "cistern":
            # 6 px up every wall, over a floor from (22, 22) to (297, 157)
            write_flooded("room_cistern", "cistern", picture, lambda x, y: 16 <= x < 304 and 16 <= y < 164, CISTERN_WATER)
        else:
            write_background(f"room_{theme}", picture, 512)
    title = solid(resize(read_png(assets / "ui/title_background.png"), 284, 160))
    title = [row[22:262] for row in title]
    paste(title, resize(read_png(assets / "ui/title.png"), 216, 72), 12, 2)
    write_still("title", title)
    for name in ("forest", "ruins"):
        picture = solid(resize(read_png(assets / f"ui/story/{name}.png"), 284, 160))
        write_still(f"story_{name}", [row[22:262] for row in picture])
    # Larger than the screen, so its shaking shows no edge
    picture = solid(resize(read_png(assets / "ui/story/collapse.png"), 302, 170))
    write_still("story_collapse", [row[23:279] for row in picture])
    write_light("light")
    write_flooded("well", "well", solid(halve(read_png(assets / "rooms/well/background.png"))),
                  lambda x, y: (x - 160) ** 2 + (y - 90) ** 2 < 71 ** 2 and not (143 <= x < 178 and y < 47), WELL_WATER)
    # The shaft falls on as long as wanted: below row 304 it repeats the 96 rows above, where its stones fit best
    shaft = solid(resize(read_png(assets / "ui/story/shaft.png"), 192, 576))[:304]
    while len(shaft) < 464:
        shaft.append(shaft[-96])
    write_still("story_shaft", shaft + [[(0, 0, 0)] * 192] * 48, 512)
    write_sprite("falling_figure", [place(half("ui/story/falling_figure.png"), 64, 64, bottom=False)], (64, 64))
    # Below it the black it comes from. Its opening is transparent, all other black is not, as the small game lies behind it
    device = [[None if p[:3] == KEY else tuple(max(v, 1) for v in p[:3]) for p in row] for row in read_png(ART / "device.png")]
    write_background("game_box", device + [[(1, 1, 1)] * 240 for _ in range(512 - len(device))], 256, 512)
    box_pictures(OUT.parent / "third_party/butano/common/graphics/common_fixed_8x8_font.bmp")
    write_background("courtyard", solid(halve(read_png(assets / "rooms/surface/background.png"))), 512)


if __name__ == "__main__":
    main()
