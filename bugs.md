# Bugs

P1 crash or run cannot be finished, P2 wrong behaviour, P3 cosmetic.

- **P3 (2026-12-29):** `demos/effects` no longer builds: it uses the picture
  `room` of the game, which was renamed.
- **P3 (2026-12-29, 2 of 41760 frames in forced scenes, none in three whole
  runs):** the picture can still stand still for one frame in the slime's fight
  as several globs land at once among more than 30 enemy shots: 108 to 114 %
  load.
- **P3 (2026-12-29, up to once in a scripted run with every shot item):**
  the picture stands still for one frame just as the name of a find appears,
  with no enemy shot in the room: 110 to 125 % load.
- **P3 (2026-12-29, one of five scripted runs):** the picture stands still for
  one frame as a staff is set in room 03 of the run: 108 % load.
- **P3 (2026-12-29, most scripted runs with every item forced):** the picture
  stands still for one frame as a burning boss dies while the plague sack is
  carried: 110 to 129 % load, rules and picture share it evenly.
