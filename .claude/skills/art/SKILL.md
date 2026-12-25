---
name: art
description: This project's rules for art files — halving the original's art, palettes and sprite sizes of the GBA, derived or generated art (PixelLab), the look before the commit. Use before making, deriving, generating or wiring in an art file and before any PixelLab call.
---

# Art

- The look is the developer's. The first source is the original's art in
  `../tiefenreich/assets`, halved by `tools/convert_art.py`: a sprite keeps
  real pixels instead of blended ones, so it stays crisp.
- A sprite cell is 8, 16, 32 or 64 px wide and high in a size the hardware
  knows. A sheet uses 15 colours plus transparency. Sprites shown together
  share palettes, since only 16 exist; the converter names the groups.
- Art the halving makes unreadable is redrawn or generated at its target size,
  never scaled by a fraction: that drops pixel rows.
- Before a PixelLab call Claude asks `search_help` which tool suits the case,
  names the cost as a range and says what is uncertain. The prompt names view,
  motion, the moving parts and what stays unchanged; the original's art is the
  reference. A failed run is regenerated with one named change.
- Claude checks every new picture for cut edges, holes and added parts before
  the developer sees it.
- Halved art is a stand-in and may be committed at once. Redrawn or generated
  art is committed after the developer has seen it in the game.
