---
paths:
  - "tests/**"
---

# Tests

These rules add to the Tests section of `CLAUDE.md`.

- Host tests in plain C++, one file per part of the rules, run by
  `./tools/test.sh` with address and undefined behaviour checks.
- One test per behaviour that can break, not one per requirement ID; its name
  says the behaviour.
- An expected value comes from the requirement or from what the test set
  itself. A test names a tuning value by its constant, never by its number, so
  tuning a value breaks no test.
- Tests check behaviour, not structure.
- Input goes through `Input`, one `step` per frame. The test places the actor
  next to what it checks instead of playing the way there.
- Room tests check only what breaks the game: every door, reward spot and
  entering enemy can reach the others.
- Randomness comes from a seed the test sets.
