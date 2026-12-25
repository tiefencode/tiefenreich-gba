# Tiefenreich GBA – Specification

A small Game Boy Advance port of Tiefenreich: one floor of the original with
its boss, played in one go. Built in stages, each playable on its own.

- **Stage 1** (approved 2026-12-25): the floor from title to ending, below.
- **Stage 2** (not specified): items, chests, random floor layout, floor map in
  the pause, skeleton warrior, ranged enemies, coloured enemies, pushing
  crates, music. Four items change the shots: a fan of three, shots that
  bounce, shots that pierce enemies, and some shots that hit harder.
- **Stage 3** (not specified): consumables and crystal items, story pictures,
  the well as the start of a run, English texts.
- **Later, in no stage yet:** light and lantern, status effects, coins and
  shop, hell and water temple.
- **Out for good:** further floors, saving, water and puddles, all other shot
  items, powder barrel, endless mode, madness, daily challenge, two players,
  3D view.

## Target

A native GBA demake for a physical small run of 10 to 25 cartridges.

| | |
|---|---|
| Hardware | ARM7TDMI at 16.78 MHz, 288 KB RAM, 96 KB VRAM, 240 x 160 px at 60 Hz, at most 128 hardware sprites |
| Cartridge | insideGadgets ROM-Only: 16 MB rewritable NOR flash, no save memory, no battery, no real-time clock |
| Unlocks | none for now: one mode and one floor need no password system |
| Programming | GBxCart RW |
| Runs on | original GBA hardware and Analogue Pocket |

## Base

- A room is 320 x 180 px, half the original's, on a 240 x 160 px screen; the
  camera follows the player and stops at the room's edge.
- The player walks in eight directions and faces four. B shoots; holding it
  fixes facing and shot direction.
- Three hearts, counted in halves. A hit costs half a heart and makes the
  player invulnerable for one second.
- A zombie finds its way around obstacles and hurts by touch. Shots push it
  back.
- Crates and barrels are fixed obstacles in stage 1.

## Stage 1

### Floor and rooms

The numbers are the original's room files in `levels/depths/`. Neighbouring
rooms are connected by a door.

| | Column 1 | Column 2 | Column 3 | Column 4 |
|---|---|---|---|---|
| Row 1 | Room 05 (key) | Room 04 | Room 07 | |
| Row 2 | Room 02 | Room 01 (start) | Room 03 | Boss |
| Row 3 | | Room 06 | | |

- **ROOM-1** A run shall start in room 01, which has no enemies.
- **ROOM-2** WHEN the player walks through an open door, the screen shall fade
  out and in, and the player shall stand inside the opposite door of the next
  room.
- **ROOM-3** A wall without a neighbouring room shall show no door.
- **ROOM-4** WHILE enemies are alive or still to come, all doors of the room
  shall be closed for the player.
- **ROOM-5** A cleared room shall stay cleared for the run, and an uncollected
  heart or key shall stay where it lies.
- **ROOM-6** Enemies shall walk only through gaps at least 14 px wide and 10 px
  high; the player, as in the original, fits through narrower ones, 12 px wide
  or 6 px high. Enemies do not follow there. Two barrels in room 02 stand 8 px
  nearer to the wall than in the original, so no large part of the room is out
  of the enemies' reach.
- **ROOM-7** WHILE a shot passes over a low obstacle, it shall be drawn in front
  of it. The original's rise over the obstacle is left out on purpose.

### Waves

- **WAVE-1** WHEN the player first enters a room with enemies, its doors shall
  close and its wave shall start.
- **WAVE-2** The enemies shall enter one after another through one door, not
  the one the player came through if the room has another unlocked one.
- **WAVE-3** WHEN the last enemy dies, the doors shall open and the room's
  reward shall appear once.

### Staff

- **STAFF-1** WHEN the player presses A while holding the staff, the staff
  shall stand at the player's feet.
- **STAFF-2** WHILE the staff is not in the player's hands, the player shall
  carry the sword.
- **STAFF-3** WHILE the staff stands and an enemy is in the room, it shall
  shoot at the nearest enemy in any direction, with the player's damage and
  fire rate.
- **STAFF-4** WHEN the player holds A next to the staff for the take-back
  time, the player shall hold it again. Letting go or walking away cancels
  this.
- **STAFF-5** WHEN the player leaves the room, the staff shall return to the
  player.
- **STAFF-6** Enemies shall chase whichever is nearer, the player or the
  staff, and damage the staff by touch.
- **STAFF-7** WHEN the staff has lost its hit points, it shall break. The
  player gets it back after the recharge time.
- **STAFF-8** The staff shall block neither the player nor enemies. Enemy
  shots hit it.
- **STAFF-9** The staff icon below the hearts shall show whether the staff is
  held, standing or recharging.

### Sword

- **SWORD-1** WHILE the player holds B with the sword in hand, the player
  shall strike in the facing direction, at once and then at the sword's pace.
- **SWORD-2** A strike shall hurt every enemy in a quarter circle in front of
  the player and throw it away from the player, the boss without the throw. The
  arc is seen for 6 frames, 4 in the original.
- **SWORD-3** Obstacles that stop shots shall also stop a strike.

### Hearts and key

- **PICK-1** A cleared room shall leave a half heart, a full heart or nothing,
  drawn at random.
- **PICK-2** A heart shall only be collected while health is missing.
- **PICK-3** Room 05 shall always leave the key when it is cleared.
- **PICK-4** The door to the boss shall be locked. Touching it with the key
  opens it for the rest of the run.
- **PICK-5** The key shall show next to the hearts while the player holds it.

### Slime boss

- **BOSS-1** WHEN the player enters the boss room, the door shall close and
  the boss and its health bar shall appear.
- **BOSS-2** The boss shall walk slowly towards its target and attack at a
  fixed interval, choosing at random among burst, ring, globs and summoning
  slimelets.
- **BOSS-3** The boss shall not summon while the most slimelets allowed are
  alive.
- **BOSS-4** Shots shall not push the boss back.
- **BOSS-5** WHEN the boss dies, all slimelets and enemy shots shall vanish,
  and the exit shall open.

### Screens

- **SCREEN-1** The game shall start with the title picture. Start begins a run.
- **SCREEN-2** Start shall pause and resume the game. The pause offers continue
  and back to the title.
- **SCREEN-3** WHEN the player dies, a new run shall start in room 01 after the
  death animation.
- **SCREEN-4** WHEN the player leaves through the exit, one closing picture
  with a short text shall appear. Start leads back to the title.
- **SCREEN-5** All texts shall be German.

### Sound

- **SOUND-1** These events shall play the original's sound, converted for the
  GBA: shot, shot impact, player hurt, enemy hurt and death, slimelet death,
  doors closing and opening, unlocking, a sword strike, a drop, pickup,
  healing, staff set, hit, broken (with the original's alarm) and charged again, a landing glob,
  the boss appearing, shooting and dying, the exit appearing. Zombies groan
  every 4 to 8 s, the boss and slimelets every 2 to 4 s.
- **SOUND-3** Every hit on the player shall be heard: when all channels are
  taken, less important sounds give way first.
- **SOUND-2** Title, pause and ending shall be silent apart from a menu sound.

### Values

Lengths and speeds are GBA pixels. "New" has no counterpart in the original.

| Value | Stage 1 | Source |
|---|---|---|
| Zombies in rooms 02, 03, 04, 05, 06, 07 | 2, 2, 5, 3, 3, 5 | original |
| Time between two entering enemies | 0.6 s | original |
| Player and staff damage, fire rate | 3.5, 2 shots per s | original |
| Sword damage, pace, reach | 3.5, one strike in 1.5 s, 22 px | original |
| Sword throw | 3 times that of a shot | original |
| Take-back time, distance | 2 s, 10 px | original |
| Staff hit points | 3 half hearts | original |
| Staff recharge after breaking | 10 s | original |
| Room reward: nothing, half heart, heart | 40 %, 35 %, 25 % | new |
| Boss hit points, walking speed | 250, 15 px per s | original |
| Boss attack interval | 4 s, the first after a full interval | slower than the original's 3.2 s |
| Boss burst | 6 to 8 shots in a 50° cone | original |
| Boss ring | 16 shots | original |
| Boss globs | 5, each bursting into 6 shots | original; 8 to 12 shots there |
| Slimelets per summoning, most alive | 1 to 3, 4 | original |
| Slimelet hit points | 7 | original |
| Boss shot speed | about 80 px per s | original |
| Damage of every enemy touch or shot | half a heart | original for zombies; simplified for the boss |

### Acceptance

- The rules run without Butano, and every rule requirement has a host test that
  was red first.
- A scripted run in mGBA goes from the title through the key and the boss to
  the ending.
- No frame is dropped in room 04 with five zombies and the standing staff, nor
  in the boss fight with four slimelets and a ring of shots.
- The ROM stays below 16 MB and uses neither save memory nor a clock.
- The developer plays one run in mGBA and accepts it. A check on the cartridge
  in original hardware follows when it arrives.
