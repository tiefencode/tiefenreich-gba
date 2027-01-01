# Bugs

P1 crash or run cannot be finished, P2 wrong behaviour, P3 cosmetic.

- **P3 (2026-12-29):** `demos/effects` no longer builds: it uses the picture
  `room` of the game, which was renamed.
- **P3 (2026-12-29, 2 of 41760 frames in forced scenes, none in three whole
  runs):** the picture can still stand still for one frame in the slime's fight
  as several globs land at once among more than 30 enemy shots: 108 to 114 %
  load.
- **P3 (2026-12-29, 0 to 5 times in a scripted run with every item forced):**
  the picture stands still for one frame at different moments of a full fight,
  when the search for the enemies' way, which takes a fifth of a frame, meets
  another peak: 100 to 110 % load. On 2026-12-30 also right after a fight, up to
  121 %.
- **P3 (2026-12-29, twice in one scripted run):** the picture stands still for
  one frame right after the countdown when several crates were moved, as the
  enemies' plan takes half a frame per row.
