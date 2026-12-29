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

# It stood right in front of the door (spec.md, ROOM-6)
MOVED = {("threshold", "room_03", "chest", 276, 86): (276, 50)}
MOVABLE = ("crate", "barrel")
PLAYFIELD = (20, 22, 280, 136)
# The room left around everything movable: what enemies and a grown player need and 2 px more (spec.md, PUSH-13)
GAP_X, GAP_Y = 16, 12
DOORS = [(151, 22, 18, 14), (151, 144, 18, 14), (20, 81, 14, 18), (286, 81, 14, 18)]
# Where a floor starts in its first room, and where the item lies in an item room
MIDDLE = (154, 87, 12, 14)
STEPS = sorted(((x, y) for x in range(-280, 281, 2) for y in range(-136, 137, 2)),
               key=lambda s: (abs(s[0]) + abs(s[1]), abs(s[1]), s))
CHEST = (20, 14)
# The original's start room has none of its own: there the waves of the rooms beside it come in (spec.md, ROOM-1)
START_ENEMIES = 2
# How many enemies a wave has here for the original's number: fewer, as the game is harder with the GBA's buttons
ENEMIES = {2: 2, 3: 2, 4: 2, 5: 3, 6: 3}


def nearest(box, others):
    """The step to the nearest place with room around it, None without one."""
    x, y, w, h = box
    left, top, wide, high = PLAYFIELD
    for dx, dy in STEPS:
        a, b = x + dx - GAP_X, y + dy - GAP_Y
        c, d = a + w + 2 * GAP_X, b + h + 2 * GAP_Y
        if a >= left and b >= top and c <= left + wide and d <= top + high and \
                all(a >= ox + ow or ox >= c or b >= oy + oh or oy >= d for ox, oy, ow, oh in others):
            return dx, dy
    return None


def spread(placed, kept):
    """Moves the crates and barrels apart, always the one with the shortest way first, and leaves out what finds no place."""
    others = kept + [o[1:5] for o in placed if o[0] not in MOVABLE]
    left = [i for i, o in enumerate(placed) if o[0] in MOVABLE]
    while left:
        steps = {i: step for i in left if (step := nearest(placed[i][1:5], others))}
        if not steps:
            break
        i = min(steps, key=lambda i: abs(steps[i][0]) + abs(steps[i][1]))
        name, x, y, w, h, over = placed[i]
        placed[i] = (name, x + steps[i][0], y + steps[i][1], w, h, over)
        others.append(placed[i][1:5])
        left.remove(i)
    return [o for i, o in enumerate(placed) if i not in left]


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
            placed.append((name, x, y, width // 2, height // 2, over))
        spawn = re.search(r'^\[node name="ChestSpawn".*?\nposition = Vector2\(([-\d.]+), ([-\d.]+)\)', text, re.M)
        item = '"ItemSpawn"' in text
        # An item room has no chest (spec.md, LEVEL-5)
        if spawn and not item:
            x, y = (round(float(v)) // 2 for v in spawn.groups())
            x, y = MOVED.get((theme, room, "chest", x, y), (x, y))
            placed.append(("chest", x - CHEST[0] // 2, max(y - CHEST[1] // 2, 22), *CHEST, True))
        placed = spread(placed, DOORS + [MIDDLE] * (item or room == "room_01"))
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
