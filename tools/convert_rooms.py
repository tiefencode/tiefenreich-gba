#!/usr/bin/env python3
"""Write include/rooms.h from the original's room scenes, at half size.

Usage: tools/convert_rooms.py <path to the tiefenreich checkout>
"""

import re
import sys
from pathlib import Path

from convert_art import read_png

ROOMS = ["room_01", "room_02", "room_03", "room_04", "room_05", "room_06", "room_07", "room_boss"]

# Moved against the original, where only 8 px were left beside them: enemies need more, and a part of the room
# would be out of their reach (spec.md, ROOM-6)
MOVED = {("room_02", "barrel", 116, 30): (116, 22), ("room_02", "barrel", 184, 138): (184, 146)}


def main():
    source = Path(sys.argv[1])
    shapes = {}
    for scene in sorted((source / "src/rooms/obstacles").glob("*.tscn")):
        text = scene.read_text()
        size = re.search(r"^footprint = Vector2i\((\d+), (\d+)\)", text, re.M)
        picture = read_png(source / f"assets/rooms/obstacles/{scene.stem}.png")
        drawn = [y for y, row in enumerate(picture) if any(p[3] >= 128 for p in row)]
        shapes[scene.stem] = (int(size[1]), int(size[2]), (drawn[-1] - drawn[0] + 1) // 2, "shoot_over = true" in text)
    rooms = []
    for room in ROOMS:
        text = (source / f"levels/depths/{room}.tscn").read_text()
        paths = dict((i, p) for p, i in re.findall(r'^\[ext_resource.*?path="([^"]+)".*?id="([^"]+)"', text, re.M))
        placed = []
        for node in re.split(r"^(?=\[node)", text, flags=re.M)[1:]:
            instance = re.search(r'instance=ExtResource\("([^"]+)"\)', node)
            name = Path(paths[instance[1]]).stem if instance else ""
            if name not in shapes:
                continue
            x, y = map(float, re.search(r"^position = Vector2\(([-\d.]+), ([-\d.]+)\)", node, re.M).groups())
            width, height, drawn, over = shapes[name]
            x, y = round(x) // 2, round(y) // 2
            x, y = MOVED.get((room, name, x, y), (x, y))
            placed.append((name, x, y, width // 2, height // 2, drawn, over))
        count = re.search(r"^enemy_count = (\d+)", text, re.M)
        rooms.append((room, int(count[1]) if count else 0, placed))
    looks = sorted({o[0] for r in rooms for o in r[2]})
    lines = ["#pragma once", "", "// Written by tools/convert_rooms.py from the original's levels/depths", "",
             "namespace game", "{", "", "struct Rect", "{", "    int x;", "    int y;", "    int w;", "    int h;", "};", "",
             "enum class Look : unsigned char", "{"]
    lines += [f"    {look}," for look in looks]
    lines += ["};", "", "struct Obstacle", "{", "    Look look;", "    Rect footprint;", "    int height;", "    bool shoot_over;", "};", ""]
    for room, _, placed in rooms:
        if placed:
            lines.append(f"constexpr Obstacle {room}_obstacles[] = {{")
            lines += [f"    {{ Look::{n}, {{ {x}, {y}, {w}, {h} }}, {d}, {'true' if o else 'false'} }},"
                      for n, x, y, w, h, d, o in placed]
            lines += ["};", ""]
    lines += ["struct RoomLayout", "{", "    const Obstacle* obstacles;", "    int obstacle_count;", "    int enemies;", "};", "",
              "constexpr RoomLayout room_layouts[] = {"]
    lines += [f"    {{ {room + '_obstacles' if placed else 'nullptr'}, {len(placed)}, {count} }}," for room, count, placed in rooms]
    lines += ["};", "", f"constexpr int max_obstacles = {max(len(r[2]) for r in rooms)};", "", "}", ""]
    (Path(__file__).resolve().parent.parent / "include/rooms.h").write_text("\n".join(lines))


if __name__ == "__main__":
    main()
