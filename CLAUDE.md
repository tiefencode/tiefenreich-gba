# CLAUDE.md

Binding rules for Claude Code in this repository: the Game Boy Advance port of
Tiefenreich. `spec.md` is the product truth; `ideas.md` and `bugs.md` are
created with their first entry. The original game lies next to this folder in
`../tiefenreich` (Godot). It is read as the source of rules, values, rooms and
art and is never changed from here.

## Process

- Spec-driven: no implementation without a section of `spec.md` the developer
  has approved in chat. A prototype the developer asks for runs first; its
  spec follows from what the developer accepts.
- A feature session follows the `feature-workflow` and `feature-session`
  skills. Work runs in stages (`spec.md`), each playable on its own.
- A behaviour change updates `spec.md` in the same commit. A spec states only
  the current decision, each fact in one place, as short as it can be.
- Where the spec is silent, the original decides; a deliberate difference from
  it is written into the spec, so nobody "repairs" it later.
- The port stays small: a mechanic is simplified before it is copied, and an
  idea nobody decided goes to `ideas.md`, never into the spec.
- Every in-game check gives the developer a runnable command in its own
  `bash` block that opens the built ROM in mGBA.
- Search first, then read the functions or sections the task needs.
- Bugs outside the current task go to `bugs.md` with a priority: P1 crash or
  run cannot be finished, fixed before feature work; P2 wrong behaviour, fixed
  before the next feature that touches it; P3 cosmetic. A graphics bug is
  described by what is seen on screen. A fix comes with a regression test.
- Process rules change through the `rule-candidates` skill or when the
  developer decides.

## Code

- C++ with Butano 21.11.0 (submodule `third_party/butano`, never edited) and
  devkitARM. Prefer what Butano offers over own hardware access.
- Game rules live in plain C++ without any `bn_` header, so they run in host
  tests. The Butano side reads input, draws, plays sound and holds no rule.
- No floating point, no heap allocation and no exceptions in game code: the
  GBA has no floating point unit and 256 KB of work RAM. Positions are integers
  in 1/256 px, times are frames at 60 fps.
- Values from the original are halved with the picture size and named as
  `constexpr`, with the original's number where the conversion is not obvious.
- The target is real hardware, a physical small run on the cartridge named in
  `spec.md`, Target. The ROM stays below 16 MB, nothing may need save memory, a
  battery or a clock, even where the cartridge has them, and an emulator run
  never replaces the check on the device.
- Hardware limits shape every feature: 128 sprites, 16 sprite palettes of 15
  colours, 32 KB of sprite tiles, sprites up to 64 x 64 px. A feature that
  draws or computes per frame is measured on its worst case: no dropped frame.
- `snake_case` for files, functions and variables, `PascalCase` for types.
- No comments by default; at most one accurate line where the *why* is not
  obvious. The build stays free of warnings.

## Generated files

`graphics/`, `audio/` and `include/rooms.h` come from the scripts in `tools/`,
which read the original. A change goes into the script, not into its output,
unless the developer has reworked a file by hand; the script then skips it.

## Tests

- Tests come first and are shown red before the code; a test that was never
  red is deleted.
- Before claiming something done: `./tools/test.sh`, a warning-free `make -j8`
  and, for anything visible, a scripted run in mGBA.
- A test run or emulator that Claude starts never opens a window or takes the
  focus, as that moves the developer's screen away while they work. `open -g`
  is not enough, since mGBA comes to the front by itself: start it only as
  `tools/play.sh` does, with `tools/no_window.m` loaded. It runs without sound,
  and only the process it started is closed, also when it is broken off.

## Git

- Features on `feat/<name>`, fixes on `fix/<name>`, refactors on
  `refactor/<name>`. `main` always builds a playable ROM.
- Never commit `build/`, ROMs or save files. The developer pushes.

## Language

- Code, docs and commits in English, chat in German, the game's texts in German
  and English.
