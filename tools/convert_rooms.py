#!/usr/bin/env python3
"""Write include/rooms.h from the original's room scenes, at half size.

Usage: tools/convert_rooms.py <path to the tiefenreich checkout>
"""

import re
import sys
from pathlib import Path

# The floors in the order of a run with the number of their rooms; the empty boss room is the same on all of them
LEVELS = (("depths", 7), ("cistern", 9), ("crypt", 9), ("threshold", 10))
ROOMS = [(level, theme, f"room_{i:02}") for level, (theme, count) in enumerate(LEVELS) for i in range(1, count + 1)]

# Moved against the original, where only 8 px were left beside them: enemies need more, and a part of the room
# would be out of their reach (spec.md, ROOM-6)
# In room 07 the barrels, which the original's player pushes away, would shut off the chest (spec.md, CHEST-4)
MOVED = {("depths", "room_02", "barrel", 116, 30): (116, 22), ("depths", "room_02", "barrel", 184, 138): (184, 146),
         ("depths", "room_07", "barrel", 248, 26): (240, 26), ("depths", "room_07", "barrel", 276, 42): (276, 50),
         ("cistern", "room_07", "crate", 216, 138): (216, 134),
         # It stood right in front of the door
         ("threshold", "room_03", "chest", 276, 86): (276, 50)}
CHEST = (20, 14)
# The original's start room has none of its own: there the waves of the rooms beside it come in (spec.md, ROOM-1)
START_ENEMIES = 2
# How many enemies a wave has here for the original's number: fewer, as the game is harder with the GBA's buttons
ENEMIES = {2: 2, 3: 2, 4: 2, 5: 3, 6: 3}


def main():
    source = Path(sys.argv[1])
    shapes = {}
    for scene in sorted((source / "src/rooms/obstacles").glob("*.tscn")):
        text = scene.read_text()
        size = re.search(r"^footprint = Vector2i\((\d+), (\d+)\)", text, re.M)
        shapes[scene.stem] = (int(size[1]), int(size[2]), "shoot_over = true" in text)
    rooms = []
    for level, theme, room in ROOMS:
        text = (source / f"levels/{theme}/{room}.tscn").read_text()
        paths = dict((i, p) for p, i in re.findall(r'^\[ext_resource.*?path="([^"]+)".*?id="([^"]+)"', text, re.M))
        placed = []
        for node in re.split(r"^(?=\[node)", text, flags=re.M)[1:]:
            instance = re.search(r'instance=ExtResource\("([^"]+)"\)', node)
            name = Path(paths[instance[1]]).stem if instance else ""
            if name not in shapes:
                continue
            x, y = map(float, re.search(r"^position = Vector2\(([-\d.]+), ([-\d.]+)\)", node, re.M).groups())
            width, height, over = shapes[name]
            x, y = round(x) // 2, round(y) // 2
            x, y = MOVED.get((theme, room, name, x, y), (x, y))
            placed.append((name, x, y, width // 2, height // 2, over))
        spawn = re.search(r'^\[node name="ChestSpawn".*?\nposition = Vector2\(([-\d.]+), ([-\d.]+)\)', text, re.M)
        item = '"ItemSpawn"' in text
        # An item room has no chest (spec.md, LEVEL-5)
        if spawn and not item:
            x, y = (round(float(v)) // 2 for v in spawn.groups())
            x, y = MOVED.get((theme, room, "chest", x, y), (x, y))
            placed.append(("chest", x - CHEST[0] // 2, max(y - CHEST[1] // 2, 22), *CHEST, True))
        count = re.search(r"^enemy_count = (\d+)", text, re.M)
        rooms.append((f"{theme}_{room}", ENEMIES[int(count[1])] if count else START_ENEMIES, placed, item, level))
    rooms.append(("room_boss", 0, [], False, len(LEVELS)))
    looks = sorted({o[0] for r in rooms for o in r[2]})
    lines = ["#pragma once", "", "// Written by tools/convert_rooms.py from the original's levels", "",
             "namespace game", "{", "", "struct Rect", "{", "    int x;", "    int y;", "    int w;", "    int h;", "};", "",
             "enum class Look : unsigned char", "{"]
    lines += [f"    {look}," for look in looks]
    lines += ["};", "", "struct Obstacle", "{", "    Look look;", "    Rect footprint;", "    bool shoot_over;", "};", ""]
    for room, _, placed, _, _ in rooms:
        if placed:
            lines.append(f"constexpr Obstacle {room}_obstacles[] = {{")
            lines += [f"    {{ Look::{n}, {{ {x}, {y}, {w}, {h} }}, {'true' if o else 'false'} }},"
                      for n, x, y, w, h, o in placed]
            lines += ["};", ""]
    lines += ["struct RoomLayout", "{", "    const Obstacle* obstacles;", "    int obstacle_count;", "    int enemies;",
              "    int chest;                                     // the obstacle that is one, -1 for none", "    bool item;", "    int level;                                     // the floor it belongs to", "};", "",
              f"constexpr int level_count = {len(LEVELS)};", "", "constexpr RoomLayout room_layouts[] = {"]
    lines += [f"    {{ {room + '_obstacles' if placed else 'nullptr'}, {len(placed)}, {count}, "
              f"{next((i for i, o in enumerate(placed) if o[0] == 'chest'), -1)}, {'true' if item else 'false'}, {level} }},"
              for room, count, placed, item, level in rooms]
    lines += ["};", "", f"constexpr int max_obstacles = {max(len(r[2]) for r in rooms)};", "", "}", ""]
    (Path(__file__).resolve().parent.parent / "include/rooms.h").write_text("\n".join(lines))


if __name__ == "__main__":
    main()
