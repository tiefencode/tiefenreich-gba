---
name: feature-session
description: This project's additions to the global feature-workflow skill — reading the original, interview, in-game round, review. Use at the start of every session that builds a feature or a stage, together with feature-workflow.
---

# Feature session

Every feature follows the global `feature-workflow` skill; these additions
hold for its steps.

- **Before the spec:** read what the original says about the feature
  (`../tiefenreich/docs/`, `features/<name>/feature.md`) and its values in the
  `.tres` files. Check `bugs.md` for P1 bugs and P2 bugs in the touched code,
  and `ideas.md` for ideas that name the feature.
- **Interview:** ask what to simplify, not only what to copy. Name what the
  feature costs in sprites, palettes and time per frame where it is tight.
- **Implementation:** rules and their tests first, then the Butano side.
- **In-game round:** when tests and build are green, the developer gets the
  command for mGBA and a line on what to look at: feel, speed, readability on
  the small picture. Findings are folded in with tests until they accept.
- **Review:** the `agent-review` skill, after the round and before the merge.
