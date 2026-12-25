---
name: agent-review
description: Closing review of a feature branch by the spec-reviewer and code-reviewer subagents, run in parallel. Use at the review step of a feature, before its merge into main.
---

# Agent review

1. Stop unless the branch is a feature or fix branch and `git status --short`
   is empty.
2. In one message, start both with the Agent tool:
   - `spec-reviewer`: requirements are the sections of `spec.md` the branch
     implements; global constraints: all of `CLAUDE.md`; test output: the last
     `./tools/test.sh` and `make` runs.
   - `code-reviewer`: its default range is the branch. Name the limits a
     desktop reviewer misses: no floating point or heap, sprite, palette and
     tile budgets, work per frame.
3. Check every finding against the code and the requirement before fixing it;
   a confirmed one gets a test where the rules can show it.
4. Report what was fixed and what was not, and why.
