# Tiefenreich GBA

A small Game Boy Advance port of Tiefenreich, built with C++, Butano and
devkitARM. What the game does is written in [spec.md](spec.md).

All commands run in this folder. After a fresh clone, fetch Butano first:

```bash
git submodule update --init
```

## Game

```bash
make -j2 && open -a mGBA tiefenreich-gba.gba
```

## Graphics demo

Shows what the GBA's picture hardware can do: 9 techniques with 41 variants. It
is a ROM of its own in [demos/effects](demos/effects) and not part of the game.

```bash
make -j2 -C demos/effects && open -a mGBA demos/effects/effects.gba
```

| Button | Does |
|---|---|
| L, R | previous, next technique |
| A | next variant |
| B, held | the picture without the effect |
| D-pad | walk |

`demos/effects/measure.sh` prints what each variant costs.
