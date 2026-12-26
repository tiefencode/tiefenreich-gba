# Bugs

P1 crash or run cannot be finished, P2 wrong behaviour, P3 cosmetic.

- **P3 (2026-12-26, read from the code, not yet seen):** when two crates break
  almost together, the puff of dust can show at the wrong crate for up to three
  frames. `_draw_bursts` hands out its sprites anew each frame by the
  obstacles' order, but moves the puff only in some frames.
