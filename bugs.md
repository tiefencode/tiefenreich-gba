# Bugs

P1 crash or run cannot be finished, P2 wrong behaviour, P3 cosmetic.

- **P3 (2026-12-28, one of two scripted runs):** the picture stands still for
  one frame when the last enemy of a wave dies and leaves an item just after
  the player has used or taken another one: 123 % load in room 01.
- **P3 (2026-12-28, once each in three of four scripted runs):** the picture
  stands still for one frame as the long name of a spell book appears in the
  middle of a fight full of shots: 112 to 117 % load.
- **P3 (2026-12-29):** `demos/effects` no longer builds: it uses the picture
  `room` of the game, which was renamed.
- **P3 (2026-12-29, once each in two of seven scripted runs):** the picture
  stands still for one frame as a boss's glob lands while 25 to 28 enemy shots
  fly: 116 to 117 % load.
