# Tiefenreich GBA – Specification

A small Game Boy Advance port of Tiefenreich: the original's four floors with
their bosses, played in one go. Built in stages, each playable on its own.

- **Stage 1** (approved 2026-12-25): the floor from title to ending, below.
- **Stage 2** (approved 2026-12-26): a new run every time and more variety in
  the rooms, built in three parts, below.
- **Stage 3** (approved 2026-12-26): the story, one-use items and English
  texts, built in three parts, below.
- **Stage 4** (approved 2026-12-26): the other three floors, each with its mood
  and boss, built in four steps, below.
- **Stage 5** (approved 2026-12-29): burning and poison with their items, built
  in five steps, below.
- **Stage 6** (approved 2026-12-31, after playing its prototype): the
  Verzauberte Spielbox and the small game on it, below.
- **Later, in no stage yet:** coins and shop, hell and water
  temple. The well gets the light of the original's
  lantern, its cone of light without setting anything on fire.
- **Dropped for now (2026-12-26):** items charged by staffs or crystals, as they
  add too much complexity. The one-use items stay.
- **Out for good:** saving, puddles, the shot items not listed below, powder
  barrel, endless mode, madness, daily challenge, two players, 3D view.

## Target

A native GBA demake for a physical small run of 10 to 25 cartridges.

| | |
|---|---|
| Hardware | ARM7TDMI at 16.78 MHz, 288 KB RAM, 96 KB VRAM, 240 x 160 px at 60 Hz, at most 128 hardware sprites |
| Cartridge | ChisFlash 1.0V: 32 MB rewritable NOR flash; its 4 Mbit SRAM stays unused |
| ROM header | maker code 00, none, and not 01, which is Nintendo's |
| Unlocks | none: one mode, played in one go, needs no password system |
| Programming | GBFlash with FlashGBX on the Mac |
| Runs on | original GBA hardware; Analogue Pocket is untested with this cartridge |

## Base

- A room is 320 x 180 px, half the original's, on a 240 x 160 px screen; the
  camera follows the player and stops at the room's edge.
- The player walks in eight directions and faces four. B shoots; holding it
  fixes facing and shot direction.
- The facing stays while its direction is held, also diagonally, as in The
  Minish Cap; the original turns to the newest one, which flickers on a cross pad.
- Diagonally the figure moves on both axes in the same frames, never in stairs.
- WHEN at most half the player's body is stopped by a wall or an obstacle
  while walking straight, the player shall glide around its corner, as the
  original's round footprint does. Crates and barrels are pushed instead.
- A shot starts in the player's figure and its range counts from there. The
  original's starts 28 px ahead.
- Three hearts, counted in halves. A hit costs half a heart and makes the
  player invulnerable for one second. It throws the player 15 px back within
  0.1 s, away from what touched or along the shot; walking waits for that long.
  The original throws nobody back; without it the player stays in the enemy.
- The walk starts with its first step, and the legs move faster with the speed,
  by its square root as in the original.
- The player's hood, eyes and staff stay the same while standing and in every
  step; the original draws them anew, which flickers at half size.
- The bosses' eyes are drawn anew, the same in every picture that shows them
  open and brighter than the original's; halving loses them.
- A zombie finds its way around obstacles and hurts by touch. Close behind
  another enemy it falls back instead of pushing. Shots push it back.
- The player can push crates and barrels (stage 2c); all other obstacles are fixed.

## Debug menu

- **DEBUG-1** The pause of every build but the cartridge's shall lead to a debug
  menu with four commands: boss room, kill all enemies, choose a floor, choose an
  item, and a switch (DEBUG-7). Each command closes the pause and does nothing
  while the screen fades or the player dies. The menu's last entry and B lead back to the pause.
- **DEBUG-2** The boss room shall be entered as through its door, also from the
  well.
- **DEBUG-3** Killing all enemies shall end the room's fight as if won: those
  still to come, the boss, and no other after a blue one.
- **DEBUG-4** Each floor of the game shall be offered by its number, chosen with left
  and right, and laid out anew. The player keeps hearts, items, keys and staffs.
- **DEBUG-5** Every item and one-use item shall be offered by its name in alphabetical order,
  chosen with left and right, and laid down in the middle of the room or on the
  free place nearest to it, not in the well. An item replaces one
  that lies in the room.
- **DEBUG-7** The switch shall show whether the player is invincible, who then
  loses no hearts. It stays as set until the console is switched off.
- **DEBUG-6** `make cartridge` shall build `tiefenreich-gba-cartridge.gba`
  without the debug menu, and `tiefenreich-gba-app.gba`, the ROM Tiefenreich
  plays inside its own game: the same but for the Nintendo logo in the header,
  0x04 to 0x9F, which is all zero there. The cartridge's ROM keeps the logo, as
  the console does not start without it. The debug menu shall show in
  Tiefenreich if it has set the byte at 0xBC of the ROM, the header's version,
  to 1 before the start.

## Stage 1

### Rooms

The rooms are the original's room files in `levels/depths/`; how they lie on
the floor is said in stage 2, Random floor.

- **ROOM-1** A run shall start in the middle of room 01, which has a wave like
  any other room. In the original, too, the first wave comes in there; it
  belongs to the room behind the door.
- **ROOM-2** WHEN the player walks through an open door, the screen shall fade
  out and in, and the player shall stand inside the opposite door of the next
  room.
- **ROOM-3** A wall without a neighbouring room shall show no door.
- **ROOM-4** WHILE enemies are alive or still to come, all doors of the room
  shall be closed for the player, except as in PREP-4.
- **ROOM-5** A cleared room shall stay cleared for the run, and what was not
  taken up shall stay where it lies.
- **ROOM-6** Enemies shall walk only through gaps at least 14 px wide and 10 px
  high; the player, as in the original, fits through narrower ones, 12 px wide
  or 6 px high, until the Zauberbohne makes the player grow. Enemies do not
  follow there, unless a moved crate or barrel makes the gap (PUSH-5). The
  chest in room 03 of the Schwelle stands above the right door instead of in
  front of it.
- **ROOM-7** WHILE a shot passes over a low obstacle, it shall be drawn in front
  of it. The original's rise over the obstacle is left out on purpose.
- **ROOM-8** A shot shall fly down until its picture, which hovers above the
  ground, meets the lower wall.

### Waves

- **WAVE-3** WHEN the last enemy dies, the doors shall open and the room's
  reward shall appear once.

### Staff

- **STAFF-1** WHEN the player presses A while holding the staff, the staff
  shall stand at the player's feet.
- **STAFF-3** WHILE the staff stands and an enemy is in the room, it shall
  shoot at the nearest enemy in any direction, with the player's damage and
  fire rate.
- **STAFF-4** WHEN the player holds A next to the staff for the take-back
  time, the player shall hold it again. Letting go or walking away cancels
  this.
- **STAFF-5** WHEN the player leaves the room, all standing staffs shall return
  to the player.
- **STAFF-6** Enemies shall damage a staff by touch.
- **STAFF-8** The staff shall block neither the player nor enemies. Enemy
  shots hit it.
- **STAFF-9** Below the hearts, one crystal for each owned staff shall show side
  by side: bright while held, dim while standing. While the last staff
  recharges, one crystal shall blink.
- **STAFF-17** WHILE the staff that stands in room 01 at the start of a run
  (WELL-3) has not been taken up, a dark grey button with a white A shall show
  above it, also during the take-back, whose bar then stands over the button.
  Leaving the room ends this, too.
- **STAFF-18** Under every standing staff, violet light shall show on the
  floor, half transparent and below all figures: a ring with four segments
  turning around it. A sprite as the hardware's window gives the shape, the
  layer of the pillar of light the colour, so the circles are gone while the
  pillar stands (USE-4).

### Sword

- **SWORD-1** WHILE the player holds B with the sword in hand, the player
  shall strike in the facing direction, at once and then at the sword's pace.
- **SWORD-2** A strike shall hurt every enemy in a quarter circle in front of
  the player and throw it away from the player, the boss without the throw. The
  arc is seen for 6 frames, 4 in the original.
- **SWORD-3** Obstacles that stop shots shall also stop a strike, looked at only
  on the way to the enemy's middle, as in the original.

### Hearts

- **PICK-1** A cleared room shall leave a reward or nothing, drawn at random.
- **PICK-2** A heart shall only be collected while health is missing.

### Slime boss

- **BOSS-1** WHEN the player enters the boss room, the door shall close and
  the boss and its health bar shall appear.
- **BOSS-2** The slime shall walk slowly towards its target and attack at a
  fixed interval, choosing at random among burst, ring, globs and summoning
  slimelets.
- **BOSS-3** The boss shall not summon while the most slimelets allowed are
  alive.
- **BOSS-4** Shots shall not push the boss back.
- **BOSS-5** WHEN the boss dies, all slimelets and enemy shots shall vanish,
  and the exit shall open.
- **BOSS-6** WHEN the boss dies, an item (ITEM-2) shall lie in the middle of its
  room or near it. The original's story opens a shop there, its endless dungeon
  leaves an item, too.

### Screens

- **SCREEN-1** The game shall start with the title picture. Start begins a run.
  The pictures of title and story have 255 colours each, free for every pixel;
  the rooms keep 15 per tile, as they share the video memory with water and
  light.
- **SCREEN-2** Start shall pause and resume the game. The pause screen shows
  at once in place of the room (Pause screen).
- **SCREEN-3** WHEN the player dies without the Münze für den Fährmann, a new
  run shall start in room 01 after the death animation.
- **SCREEN-4** WHEN the player leaves through the exit of the last floor, the
  ending shall follow (Ending).
- **SCREEN-5** All texts shall show in German or English (LANG-1). The debug
  menu's stay German.

### Ending

The original's, without its facts about the run.

- **END-1** The last exit shall lead into a courtyard under the open sky, its
  door shut behind the player, who can walk there but neither attack, set a
  staff, use an item nor pause.
- **END-2** WHEN 5 s have passed there, the picture shall fade to white within
  1.5 s, then the ending shall show on black.
- **END-3** The ending shall show the items of the run and beside them the
  player's figure, twice as large, which shoots downwards for 1 s and then
  stands. The figure always has its staff and leaves out what the
  bean enlarges; its shots all look like plain ones, barrels or chestnuts. The rows of items start at the left instead of being centred.
- **END-4** WHEN the ending has shown for 3 s, it shall offer the title; A or
  Start leads there. The original's bonus round is left out.

### Pause screen

Map, items and menu at once, laid out as in The Minish Cap, whose graphics are
not used.

- **MENU-1** The pause screen shall show three rounded panels on black, dark with
  a light rim: the map at the upper left, the menu at the upper right, the items across
  the lower part.
- **MENU-2** The menu shall offer "Raum neu", which resets the room (PUSH-12),
  "Neustart", the other language (LANG-1), "Lizenzen" (MENU-9), and "Debug" in
  every build but the cartridge's. Up and down choose, A confirms, Start and B
  go on with the game. It shows four lines and scrolls with the choice; an arrow
  at its upper or lower right tells that more follow there.
- **MENU-8** Once the player has found the Verzauberte Spielbox, the menu shall begin with
  "Spielbox", which opens it (BOX-3), also during a fight. The line stays through death and new
  runs until the device is switched off.
- **MENU-9** "Lizenzen" shall show the copyright lines and licence texts of the
  parts of others in the ROM, in English and on black, where their licences ask
  for them in every copy; the Mozilla Public License is content with links. The cross pad leafs through the pages; A, B and Start
  lead back to the menu. A new part, or another version of Butano, updates
  `include/licences.h`.
- **MENU-7** "Neustart" shall ask "Nein" or "Ja" first, with "Nein" chosen. "Ja"
  begins a new run in the well; "Nein" and B lead back to the menu.
- **MENU-3** The map shall have room for a floor of 6 x 4 rooms.
- **MENU-4** The items shall show as icons in the order of the item list, in a
  grid of 20 places in two rows. A run has twelve at most (LEVEL-9); of more, which only the
  debug menu gives, the first 20 show. One-use items and spell books read are no part of them.
  They are only looked at: no cursor, no descriptions.
- **MENU-5** The debug menu shall show in one large panel of the same style.
- **MENU-6** The room shall come back as it was left.

### Sound

- **SOUND-1** These events shall play the original's sound, converted for the
  GBA: shot, shot impact, player hurt, enemy hurt and death, slimelet death,
  doors closing and opening, unlocking, opening a chest, a sword strike, a drop, pickup,
  healing, staff set, hit, broken (with the original's alarm) and charged again, a landing glob,
  the boss appearing, shooting and dying, the exit appearing, a crate, barrel or cauldron breaking. Zombies groan
  every 4 to 8 s, the boss and slimelets every 2 to 4 s.
- **SOUND-3** Every hit on the player shall be heard: when all channels are
  taken, less important sounds give way first.
- **SOUND-2** Title, pause and ending shall be silent apart from a menu sound
  and the shots of the ending's figure.

### Values

Lengths and speeds are GBA pixels. "New" has no counterpart in the original.

| Value | Stage 1 | Source |
|---|---|---|
| Enemies in the Depths' rooms 01, 02, 03, 04, 05, 06, 07 | 2, 2, 2, 3, 2, 2, 3 | fewer than the original's 5 in rooms 04 and 07 and 3 in rooms 05 and 06, as playing is harder with the GBA's buttons; room 01 new |
| Time between two entering enemies | 0.6 s | original |
| Player and staff damage, fire rate | 3.5, 2 shots per s | original |
| Sword damage, pace, reach | 3.5, one strike in 1.5 s, 22 px | original |
| Sword throw | 3 times that of a shot | original |
| Take-back time, distance | 2 s, 10 px | original |
| Staff hit points | 3 half hearts | original |
| Staff recharge after breaking | 10 s | original |
| Boss walking speed | 15 px per s | original; hit points in stage 4, Balance |
| Boss attack interval | 4 s, the first after a full interval | slower than the original's 3.2 s |
| Boss burst | 6 to 8 shots in a 50° cone | original |
| Boss ring | 16 shots | original |
| Boss globs | 5, each bursting into 5 shots | original; 8 to 12 shots there |
| Slimelets per summoning, most alive | 1 to 3, 4 | original |
| Slimelet hit points | 7 | original |
| Boss shot speed | about 80 px per s | original |
| Damage of every enemy touch or shot | half a heart | original for zombies; simplified for the boss |

### Acceptance

- The rules run without Butano, and every rule requirement has a host test that
  was red first.
- No frame is dropped in room 04 with its full wave and the standing staff, nor
  in the boss fight with four slimelets and a ring of shots.
- The ROM stays below 16 MB and uses neither save memory nor a clock.
- The developer plays one run in mGBA and accepts it. A check on the cartridge
  in original hardware follows when it arrives.

## Stage 2

Every run is different: a floor shuffled anew, items that change the player,
chests, new enemies and music. Stage 1 stays valid unless a line here changes
it. Built in three parts, each playable and accepted on its own:

- **2a, a new run every time:** random floor, floor map in the pause, items
  with the four shot items, chests, keys, up to three staffs.
- **2b, more variety in the rooms:** skeleton warrior, skeleton mage, coloured
  enemies and music.
- **2c, time to prepare:** the player starts each wave and can push crates and
  barrels to build detours for the enemies. The two come together or not at
  all, since pushing is worth it only with time to prepare. Last, so the new
  enemies' ways are known.

Left out on purpose: Luck, Madness, coins, consumables and rusty or white
chests of the original; purple enemies, which need status
effects (green and black ones came with stage 5); enemy sizes.

### 2a: Random floor

- **FLOOR-1** WHEN a run starts, the Depths shall be laid out anew with ten
  rooms, as the original's first floor: the start room, eight regular rooms and
  the boss room.
- **FLOOR-2** Every room shall be reachable from the start room, and
  neighbouring rooms shall be connected. No room lies below the start room, as
  the well is there (WELL-7).
- **FLOOR-3** The boss room shall have one neighbour and be the dead end
  farthest from the start. Its exit shall lie on a side without a neighbour.
- **FLOOR-4** Rooms 05 and 06 are the item rooms of the Depths. Each shall have one
  neighbour, which is not the boss room, and a locked door.
- **FLOOR-5** The eight regular rooms of the Depths shall be 02 to 07 once each, one of 03
  and 07 a second time, and one of 02 and 04 a second time, both by chance.
  That gives two items and three chests, as in the original.
- **FLOOR-6** A repeated room shall have its own wave, chest and reward.
- **FLOOR-7** The floor shall fit in a box of 6 x 4 rooms.

### 2a: Floor map

- **MAP-1** The pause screen shall show the map in a panel of its own (MENU-3).
- **MAP-2** The map shall show visited rooms, as unknown the rooms next to them,
  or with the Dungeon Karte all others, and where the player is.
- **MAP-3** A visited room with something left in it shall be gold with the original's
  symbol: a heart, else a closed chest, else a diamond for all other pickups and items. It
  does not pulse. The player's room has a dot instead.
- **MAP-4** The boss room shall be red as soon as it shows on the map, darker before the
  visit; the player's dot and MAP-3 go before.

### 2a: Items

- **ITEM-1** Each item room shall hold one item, or none once ITEM-2 has none left.
- **ITEM-2** An item shall be drawn evenly from the items not yet drawn in this
  run, so none comes twice. Once all were drawn, there is none. The original's
  tiers are left out on purpose: without Luck to shift them, the weak items
  would come all the time.
- **ITEM-3** WHEN the player touches an item, it shall take effect until the
  end of the run, and its name and effect shall show at the lower edge for 3 s.
  They may come a few frames late, in a very full fight up to 2 s.
- **ITEM-4** Damage, fire rate, range and shot items shall also apply to the
  standing staff.
- **ITEM-5** Shot items shall work together: a fan of bouncing, piercing shots
  is possible. At most nine shots of the player and the staffs fly at once, what
  is more is left out, or full fights would drop frames; the original has no limit.
- **ITEM-6** The sword shall strike with the player's damage. Shots keep their
  speed whatever the fire rate; the original's fly faster with it.
- **ITEM-7** A death shall take all items, unless the Münze für den Fährmann
  prevents the new run.
- **NEST-1** WHILE the player shoots with a staff in hand and has the Wespennest,
  the shots shall circle the player, at most five at once, and hurt whom they
  touch: gone then as any shot, or passing through with the Geisterpfeil, hitting
  each once. Letting go sends them outwards.
- **NEST-2** The circle shall have a radius of 12 px with one shot and 2 px more for
  each further one. It passes over obstacles, and its shots lose no range.
- **NEST-3** Circling shots shall neither wave nor seek; let go, they fly as any other.
- **NEST-4** The shots of standing staffs shall not circle. Setting a staff lets the
  circle go, as the player then holds the sword.
- **DART-1** With the Dartscheibe a shot shall turn by up to 60° per second towards
  the nearest enemy or boss that is less than 90° off its way and that it has not
  hit yet.
- **BARREL-1** With the Weinfass every shot but a chestnut shall be a barrel that
  tumbles and breaks into three splinters where it ends, with the sound of a breaking
  crate. It hits in an area 1.5 times as wide, on top of the Frosch's.
- **BARREL-2** With the Kastanie, too, a chestnut shall fly in a barrel's place, look,
  hit and end as any chestnut, and do double a barrel's damage. The Glutkäfer changes
  no barrel's look.
- **RING-1** WHILE the player has the Schutzring mit Mondstein, a pale blue, half
  transparent line shall run around the figure, and a gleam shall cross it every
  3 s, as in the original. It does not show in the well, on a hurt or a dying
  figure. The gleam also crosses it when a shot is warded off.
- **RING-2** A shot warded off shall stay where it met the player, turn pale blue,
  open to a circle and break up within 0.6 s. It hurts nobody meanwhile.

### 2a: Friends

- **FRIEND-1** WHEN the player finds Glotzi, an eye shall circle the figure once in
  4 s, 14 px away. An enemy shot that meets it goes out as in RING-2. Globs and
  what falls pass it.
- **FRIEND-2** WHEN the player enters another floor with Glotzi, the eye shall fly
  as a friend from then on and circle no longer. A new run takes it back.
- **FRIEND-3** A friend shall pick an enemy or the boss by chance, go for it at
  45 px/s up to its edge and strike what it touches twice a second: the eye with
  1.5 damage, Stinki with 3. Nobody attacks a friend.
- **FRIEND-4** WHILE there is nobody to fight, it shall come after the player until it
  is 48 px near.
- **FRIEND-5** The eye flies over everything. Stinki walks around obstacles.
- **FRIEND-6** Stinki shall come along to a quarter of the rooms entered for the first
  time and be gone in the next. "Raum neu" keeps it.
- **FRIEND-7** Both use the colours of the hearts, as sprite palettes are scarce, so
  the eye's iris is red instead of yellow. The eye is set by hand after the
  original, 9 px wide on its round and 10 px flying, as halving it leaves no round
  shape. They do not show in the well and outdoors.

### 2a: Chests and keys

- **CHEST-1** Every room 03 and 07 of the Depths shall hold a chest, half of them
  locked by chance. Chests do not move.
- **CHEST-2** An open chest shall open on touch, a locked one on touch with a
  key, which is spent.
- **CHEST-3** The contents shall land in front of the chest, and an opened
  chest shall stay open.
- **CHEST-4** Shots shall fly over a chest.
- **KEY-1** Keys shall be counted, and the count shall show next to the hearts.
  One key opens one item room or one locked chest.
- **KEY-2** A run shall start with one key, as in the original. Rooms and
  chests can leave more by chance.
- **KEY-3** The door to the boss shall be open from the start, as in the
  original.

### 2a: Several staffs

The rules are the original's. They extend the rules for the staff in stage 1.

- **STAFF-10** A run shall start with one staff. WHEN the player touches a
  crystal, the player shall own one more, up to three. With three, the crystal
  stays where it lies.
- **STAFF-11** WHEN a staff breaks, it shall be lost for the run. Only the last
  one comes back after the recharge time. A crystal ends the recharge and adds
  its own staff on top.
- **STAFF-12** WHEN the player presses A while holding a staff, the next one
  shall stand at the player's feet, but not within 16 px of a standing one.
- **STAFF-13** Holding A shall take back the nearest standing staff within
  reach.
- **STAFF-14** WHILE any staff stands or none is held, the player shall carry
  the sword.
- **STAFF-15** Each standing staff shall shoot on its own clock. Two staffs
  together shall shoot 1.25 times as often as one, three 1.5 times.
- **STAFF-16** Enemies shall chase whichever is nearest, the player or any
  standing staff.

### 2b: Enemies

- **ENEMY-1** Each enemy of a wave shall be a zombie or a skeleton warrior with
  equal chance, as in the original's Depths.
- **ENEMY-2** Zombies, skeleton warriors, skeleton mages, spiders, alchemists and bone throwers shall have the same
  speed and, on one floor, the same hit points. The original's skeletons and spider
  hold out less than its zombie, and its warrior and spider are faster.
- **ENEMY-3** At most one enemy of a wave shall be a costly one, as these take the
  most time per frame: a skeleton mage from the second floor on, a spider and a bone
  thrower from the third on, an alchemist from the fourth on, each of those a floor has equally likely.
- **ENEMY-4** Obstacles that stop the player's shots shall stop the enemies'
  shots, too.
- **ENEMY-5** A share of the waves (BALANCE-2) shall have one colour, worn by at least one
  enemy:
  - Yellow: as fast as ENEMY-8 allows; the original's more than doubles the speed.
  - Red: a hit costs a full heart.
  - Blue: WHEN it has died, one more of its kind shall stand up on its spot
    with full hit points, by chance blue again, otherwise plain. The original
    splits it into two or three weaker ones. Blue enemies are hard on purpose,
    as in the original, and hold out no less than the others of their floor.
- **ENEMY-6** Skeletons, spiders and alchemists shall have the original's voices of their own: now and
  then, when hurt and when dying.
- **ENEMY-7** WHEN the last enemy of a wave dies, all enemy shots shall vanish.
- **ENEMY-8** No enemy, helper or boss on any floor shall walk faster than one
  and a half times an ordinary enemy (45 px per s), so the player at 60 px per s
  gets away. Whatever is faster in the original walks at this pace or slower.
  Only the boss spider dashes faster, as it rests long after it (SPIDER-1).
- **ENEMY-9** The mage shall walk like a zombie and fire single shots at the player
  or the nearer staff.
- **ENEMY-10** The spider shall come within reach of the player or the nearer staff,
  stand there facing it and spit three poisonous shots at once from before its head. WHILE
  its target is closer than the distance it keeps, it shall back off. The original
  spits 8 to 10 shots of different sizes, which slow down.
- **ENEMY-11** The alchemist shall walk like a zombie and throw cauldrons at the player
  or the nearer staff. The original also throws them straight.
- **ENEMY-12** A cauldron shall tumble in an arc over everything to where its target
  stood at the throw, harmless on its way, and burst there with a clank into
  orange shots that fly apart unevenly in all directions and set the player on fire (STATUS-8).
  The original's flying splinters are left out.
- **ENEMY-13** The alchemist, the cauldron and all shadows shall live in the places of the
  font's sprite palette that no text uses, so the fullest wave leaves one of the 16 free.
- **ENEMY-14** The bone thrower shall walk like a zombie and throw one bone at a time at the
  player or the nearer staff, the next one only after its last one is gone.
- **ENEMY-15** The bone shall leave to the left or right of its target by chance, spin and
  turn towards the player or the nearer staff as it flies. It is slower than the player, who
  can walk away from it, and ends when its time is over. It hits like any other
  shot of an enemy, a little smaller than the original's, which also breaks into splinters.
- **ENEMY-16** The bone shall keep the colour of bone, also a black one's (it slows), as a dark
  one would hardly show. Only a green one's is green, as it poisons (STATUS-7).

### 2b: Music

- **MUSIC-1** The original's four pieces shall play one after another in all
  rooms, the boss's too, each looped ten times and then faded out. Any piece
  can come first; the order after it is fixed, not shuffled as in the
  original.
- **MUSIC-2** Title, pause and ending shall stay without music, as SOUND-2
  says. After them it goes on where it stopped; a death does not stop it.
- **MUSIC-3** Music shall never take the channel of a sound effect.
- **MUSIC-4** Each piece shall be a loop of 42 to 60 s cut from the original's
  recording, 8 bit at 16 kHz, about 3 MB for all.

### 2c: Starting the wave

- **PREP-1** WHEN the player enters a room with enemies that is not cleared
  yet, its doors shall close, and no enemy shall come until the player starts
  the countdown. No door glows red as in the original: closed says enough.
- **PREP-2** WHEN the player stands right in front of a closed door, a countdown
  of 3 s shall start, and at its end the wave shall enter through that door,
  which is heard opening. Once started it goes on wherever the player walks;
  only resetting the room drops it.
- **PREP-6** The countdown shall show 3, 2, 1 large in the middle of the screen,
  clear of the texts at its lower edge, each with the menu's sound. The pause
  hides it. The original has no countdown.
- **PREP-3** The door the player came through shall count only after the player
  has once been out of its reach. In a dead end it is the only one.
- **PREP-4** A locked door shall show its lock and start no wave. A key shall
  open it before the countdown and after the wave, but not in between. Until
  the countdown the way into an unlocked item room is open, though the room is
  not cleared; then that door closes like the others until the wave is over.
  The original takes the key only in a cleared room and hides the lock until then.
- **PREP-5** The boss fight shall start on entering, as before.

### 2c: Pushing

- **PUSH-1** WHILE the player walks straight against a crate or barrel, it
  shall move along, and stop at once when the player does. Both behave alike;
  the original's barrel rolls.
- **PUSH-2** Only walls and other obstacles shall stop a pushed crate or
  barrel. Two in a row do not move.
- **PUSH-3** WHEN the wave starts, the enemies' plan of the room shall be built
  once, with all crates and barrels where they stand. Enemies walk around them.
  The first enemy comes when the plan is ready; the game goes on meanwhile.
- **PUSH-4** WHEN an enemy touches a crate or barrel moved after that, it shall
  break at once.
- **PUSH-5** WHILE the plan holds no way for an enemy to a place from which it
  touches its target, enemies shall walk as if every crate and barrel stood in its first
  place, and each moved one shall break at their touch. So nobody is safe
  behind crates.
- **PUSH-6** WHEN an enemy comes in through a door with a crate or barrel in
  front of it, that one shall break at once.
- **PUSH-7** Enemies shall also reach a player who stands where a crate or
  barrel stood in the plan.
- **PUSH-8** Players who wall themselves in shall have to push their way out;
  the player breaks nothing. Whoever jams the crates for good resets the room.
- **PUSH-9** A breaking crate or barrel shall burst into a puff of dust and
  three splinters that fly, bounce once and vanish within 0.6 s, with the
  original's sound.
- **PUSH-10** WHEN the player enters a room, all its crates and barrels shall
  stand in their first places, broken ones too. The original keeps them moved
  and broken.
- **PUSH-11** Pushing shall make no sound.
- **PUSH-12** WHEN the player resets the room in the pause, also during a wave
  or the boss fight, the room shall start anew as on entering it, with the
  player where they last came in; at the start of a run that is the middle. A cleared room
  stays cleared; hearts, keys, items, opened chests and what lies on the floor
  stay as they are.
- **PUSH-13** WHEN the player enters a room, every crate and barrel shall have
  at least 16 px beside it and 12 px above and below it to walls, doors and
  everything else that stands or lies there at first, so it can be pushed from
  each side. Where the original leaves less, it stands at the nearest place that
  has the room; four crates in room 01 of the Depths and a barrel in room 07 of
  the Schwelle find none and are left out.

### Stage 2 values

Base values: damage 3.5, 2 shots per s, range 100 px, three hearts. A new heart
comes filled.

| Item | Effect | Source |
|---|---|---|
| Feder | speed +10 % | original |
| Siebenmeilen-Sneaker | speed +30 % | original |
| Dörrfleisch | one more heart | original |
| Eintopf mit Allem | damage +0.5, one more heart | original |
| Power Brot | damage +0.5, one more heart | original |
| Zauberbohne | damage +1, one more heart | original; the player grows within 0.7 s, wobbling, and looks 1.25 times as large, less than the original's 1.5, needs as much room between obstacles as an enemy (ROOM-6) and is hit as before; whoever grows in a narrower place can still walk out of it |
| Blutnadel | damage x 1.5 | original, without Madness |
| Zauberkasten | speed +10 %, damage +1, range +20 px, 0.5 shots per s more, one more heart | original, without Luck |
| Musikschachtel | the same as the Zauberkasten | original, without Luck |
| Dreizüngige Schlange | a fan of three shots 45° apart, half the fire rate | original |
| Hüpfball | shots bounce off walls and high obstacles at an angle up to 45° off by chance until their range ends; the orb is pressed flat for a moment at each bounce | original, without its limit of 80°; the flattening is new |
| Geisterpfeil | shots pass through enemies, hit each once and are half transparent | original |
| Kastanie | every sixth shot by chance is a chestnut and does double damage | original, without Luck; it hits enemies in an area 1.5 times as wide |
| Aufgeblasener Frosch | all shots look 1.5 times as large and hit enemies in an area 1.5 times as wide, on top of the Kastanie's | original; at walls and obstacles they stay as small as before, so they do not catch on corners |
| Box | one to three pickups fall around the player: 35 % key, 35 % half heart, 21 % heart, 9 % crystal each | original, without coins |
| Koboldsaft (Mate) | speed +100 %, the most there is, until ten rooms not seen before are entered | original |
| Münze für den Fährmann | WHEN the player dies, the coin is spent and the player wakes with full hearts in the floor's first room, with all else kept | original |
| Schlüsselbund | ten more keys | original, without Luck |
| Böser Spruch | speed -10 % | original, without its relief from Madness, so it does nothing but harm on purpose |
| Welliger Aal | shots fly in waves, 8 px to either side and 32 px long, at the pace of any other shot along the curve; so they reach as far and take longer | original; with the Hüpfball a wave turns over at each bounce |
| Immergrünes Herz | half a heart back for every minute of play | original; it sounds as a heart does instead of flashing |
| Dungeon Karte | the map shows every room of each floor, speed +15 % | original |
| Glotzi | on the floor it was found on an eye circles the player and keeps shots off, from the next floor on it flies and fights; see FRIEND | original, without its shooting stage; there it grows with every further one found, here none comes twice |
| Stinki | comes along to one new room in four and fights; see FRIEND | original |
| Weinfass | shots are barrels with six times the damage at a quarter of the fire rate; see BARREL | original, there thrown in an arc over 30 % of the range, with 0.75 of the damage and bursting into drops |
| Wespennest | shots circle the player while shooting; see NEST | original, there about ten shots, with Madness |
| Dartscheibe | shots seek enemies; see DART | original |
| Schutzring mit Mondstein | one enemy shot in three goes out at the player instead of hurting; see RING | original |

| Value | Stage 2 | Source |
|---|---|---|
| Open chest | empty 20 %, else 60 % a one-use item, else one pickup | original; no items, LEVEL-9 |
| Locked chest | 60 % a one-use item, else one or two pickups | original; no items, LEVEL-9 |
| Pickup in a chest: key, half heart, heart | 46 %, 26 %, 28 % | original, without coins |
| Room reward: crystal | 20 % | new; about 1.8 crystals a run, about as many as in a run over the original's four floors. On the later floors stage 4 sets it |
| Room reward: nothing, key, half heart, heart, one-use item | 18 %, 21 %, 21 %, 13 %, 7 % | the original's shares of what the crystals leave, without coins |
| Zombie, skeleton warrior, skeleton mage, spider, alchemist, bone thrower: speed | 30 px per s | the original's zombie; hit points in stage 4, Balance |
| Mage shot: pace, speed, range, damage | every 2 s give or take 0.3 s, 90 px per s, 120 px, half a heart | original |
| Spider's spit: pace, speed, range, damage | every 2.5 s give or take 0.3 s, 64 to 96 px per s, 80 px, half a heart | original, but at one speed all the way and spread as the boss's burst |
| Spider: reach, distance it keeps | 56 px, 32 px | original |
| Alchemist: pace | every 2.2 s give or take 0.3 s | original |
| Cauldron: speed, width | 75 px per s, 16 px, the troll's 21 px | faster than the original's 51 px per s, or the player just walks away from it; width original, there 15 px for the small one |
| Shots of a cauldron: number, range, speed, damage | 5, 24 to 52 px, 56 to 104 px per s, half a heart | range and speed of a glob's, spread as in the original, which has 12 to 16 that fly about 28 px |
| Bone thrower: pause before a throw | 1 s give or take 0.3 s | original |
| Bone: speed, turning, angle to the side at the throw | 52 px per s, 72° per s, 60° | original |
| Bone: time in flight, length, damage | 4 s, 10 px, half a heart | original |
| Waves with a costly enemy | 50 % | new |
| Enemies of a coloured wave that wear the colour | 60 % each, at least one | original |
| Yellow | speed x 1.5 | slower than the original's 2.2 |
| Red | damage x 2 | original |
| The one after a blue enemy | blue again 30 % | new |
| Reach of a door that starts the countdown | 10 px from the wall, as wide as the door | the original's is wider |
| Countdown | 3 s | new |
| Pushing speed | half the player's | about the original's crate |
| End of the countdown to the first enemy | about 0.6 s, longer if the plan needs it | the original's interval; the delay is new |

### Stage 2 acceptance

- Every rule has a host test that was red first. Layouts from 1000 seeds all
  meet FLOOR-1 to FLOOR-7.
- A scripted run in mGBA goes from the title through a shuffled floor to the
  ending.
- No frame is dropped in the fullest room with the snake, range and fire rate
  items, three standing staffs and a costly enemy, nor while the plan is built or the
  player pushes a crate in the fullest wave. The delay before the first enemy
  is measured.
- A host test pushes crates at random in every room; the enemies always reach
  the player. A scripted run in mGBA pushes crates, starts every wave at a door
  and reaches the ending.
- The code stays small: a rule that needs a special case is simplified first.
- The developer plays a run after each part.

## Stage 3

The story, one-use items and English texts. Stages 1 and 2 stay valid
unless a line here changes them. Built in three parts, each playable and
accepted on its own:

- **3a, story:** three still pictures, the fall, and the well as the room a run
  starts in.
- **3b, one-use items:** seven items on R, after the changes to the waves.
- **3c, English texts:** last, so the texts of 3b are included.

Left out on purpose: the camera moves over the original's pictures, crystal
items charged by staffs.

### 3a: Story

- **STORY-1** WHEN the title has shown for 8 s without a button, the story
  shall start.
- **STORY-2** The story shall show three still pictures for 5 s each, the
  forest, the ruins and the breaking ground, then the fall. Between them the
  screen fades through black. The breaking ground stands still for 1 s to be
  looked at, then shakes for 0.6 s, up to 4 px and dying away.
- **STORY-3** The fall shall last 7 s: the shaft passes at one speed of whole
  pixels while the figure sinks out of the view, with the original's drone.
  After 2 s both slowly darken to black. The figure does not turn and
  the shaft does not speed up, unlike in the original: on the small picture
  that made the fall restless.
  The breaking ground makes no sound; the original's breaking wood was tried
  and dropped.
- **STORY-4** WHEN the fall is over, a run shall start in the well.
- **STORY-5** WHEN the player presses Start during the story, a run shall start
  in the well at once.
- **STORY-6** The music shall play through the story and on into the run. The
  title stays quiet, as SOUND-2 says. The story has no text. After an untouched
  title the first piece is always the same.

### 3a: Well

- **WELL-1** WHEN a run starts from the title or the story, the player shall
  stand in the well, a round room without enemies, with the sword and a splash.
  After a death the new run starts in room 01, as SCREEN-3 says.
- **WELL-8** WHEN a run starts in the well, a circle around the player shall grow
  from nothing over the whole screen, black outside it. After the story, unless
  it was skipped, the screen shall first stay black for 2 s, the player
  standing still.
- **WELL-2** The player shall walk only on the well's round floor and its
  stairs.
- **WELL-3** WHEN the player goes up the stairs through the door, room 01 shall
  follow with the player at its lower edge and the staff standing in its
  middle.
- **WELL-7** The door at the lower edge of room 01 shall lead back into the
  well, shut only during the countdown and the wave. The floor, hearts, keys and
  items stay as they are; standing staffs come along, but in the well the player
  has only the sword and uses no one-use item. The water is loaded again behind
  the fade.
- **WELL-4** The floor shall be laid out as the player leaves the well, drawn
  from the time spent there too, so a run after an untouched title differs. The
  map shows no room before that.
- **WELL-5** WHEN the player resets the room in the well, the player shall
  stand in its middle again.
- **WELL-6** Water shall stand in the well: half transparent, a little up its
  walls and over the lowest step, and up to the hips of the player, who is
  drawn above it from there on. On the stairs the player is dry. The
  floor wavers below it, each line of the screen shifted by up to 1 px, while
  its light, walls and figures are not distorted. The hardware copies the
  shifts; the light moves by the palette. Leaving the well drops its picture and
  the water from memory.

### 3b: One-use items

The original's consumables. Its items charged by staffs (Räucherwerk,
Schädelglocke) are no consumables and stay out, as do the books for Luck and
Madness, which the port does not have.

- **USE-1** The player shall carry at most one one-use item. It shows
  in the upper right corner in a rounded frame, as the active item in Whining
  of Meli-Sack, over a back that darkens the room by a quarter. The frame
  shows all the time in the game, also when it is empty and in the well. WHILE one is carried, another
  stays where it lies; the original swaps them.
- **USE-2** WHEN the player presses R, the carried item shall take effect once
  and be gone, also when it changes nothing, so it never keeps the player from
  taking another. The original keeps herbs at full health.
- **USE-3** Chests and room rewards can hold one, all with equal
  chance. They are not among the items drawn (ITEM-2) and can come again.
- **USE-4** Heilkräuter shall fill all hearts, and a green pillar of light shall
  stand around the player for 1 s: bright in the middle, soft at its edges, with
  a pool on the floor and rising sparks. The player stands before it, untinted.
- **USE-5** Each of the four spell books shall raise its value for the rest of
  the run, every time one is read, up to the limits below. The two books
  that stage 2 had among the items are one-use items now, as in the original.
- **USE-6** Glaskugel shall turn everything lying in the room into another of
  its kind: items, one-use items, and pickups. Chests stay. An item vanishes
  when all were drawn (ITEM-2).
- **USE-7** WHEN the player picks one up, its name and effect shall show as in
  ITEM-3. A death shall take it and what the books gave.

### 3c: English texts

- **LANG-1** The game shall start in German. The menu names the other language,
  "English" or "Deutsch"; WHEN the player confirms it, all texts shall change
  to it at once and stay so until power-off, since the game saves nothing.

### Stage 3 values

| Value | Stage 3 | Source |
|---|---|---|
| Title before the story, one picture, the fall | 8 s, 5 s, 7 s | original |
| Well: middle and radius of its floor | (160, 90), 62 px | original |
| Well: black after the story, growing circle | 2 s, 1.5 s | new |
| Well: height of its water on the walls, on the player | 9 px, 6 px | original, about |
| Spell books: speed, range, damage, fire rate | 10 %, 20 px, 0.75, half a shot per s | original |
| Limits for speed, fire rate | twice, 6 shots per s | original |
| Limit for range | 240 px, the width of the screen | new; nothing beyond it shows |

### Stage 3 acceptance

- Every rule has a host test that was red first.
- The scripted run in mGBA also lets the story play to its end, walks out of the
  well and skips the story once.
- 3b: the fullest room with three staffs and an item in use drops no frame,
  and the sprite palettes suffice with the item in the display. If not, 3b is
  simplified before it is merged.
- The developer plays a run after each part.

## Stage 4

The original's three other floors, each with its room picture, mood and boss.
Earlier stages stay valid unless a line here changes them. Built in four steps,
each playable and accepted on its own:

- **4.0, drops:** falling water drops in the Depths.
- **4a, Zisterne:** several floors in one run, the water and the rat.
- **4b, Krypta:** the cages and the spider.
- **4c, Schwelle:** the light and the troll.

Left out on purpose: trickles and puddles, swinging cages, the rat's cheese and
scratch, the spider's thread, eggs that can be shot, coloured bosses,
the blocked door on arrival.

### Floors

- **LEVEL-1** A run shall go through the floors in the original's order: Die
  Tiefen, Zisterne, Krypta, Schwelle.
- **LEVEL-2** WHEN the player leaves through the exit of a floor that is not
  the last one built, the screen shall break into coarse pixels while it fades
  out and in, half a second each, and the player shall stand in the middle of
  the next floor's start room.
- **LEVEL-3** Hearts, keys, items and owned staffs shall carry over, as in the
  original. Standing staffs return as in STAFF-5. Nothing is healed.
- **LEVEL-4** WHEN a floor starts, its name shall show at the lower edge for
  3 s, but not in the well or under the pause.
- **LEVEL-5** Each new floor shall have eight rooms: the start room, two item
  rooms with one item each, two rooms with a chest, two other rooms and the boss
  room. FLOOR-1 and FLOOR-5 hold for the Depths, the other floor rules for all.
- **LEVEL-6** The rooms shall be the original's of that floor. Chest rooms and
  other rooms are drawn by chance, none twice.
- **LEVEL-7** The pause map shall show the current floor only.
- **LEVEL-8** WHEN the player dies, a new run shall start in the Depths without
  items, as SCREEN-3 and ITEM-7 say.
- **LEVEL-9** Lasting items shall lie only in item rooms and where a boss died
  (BOSS-6), so a run has twelve.
- **LEVEL-10** The exit of the last floor built shall lead to the ending (Ending).

### Balance

The items make the player stronger from floor to floor, so the enemies grow, too.
The start is easier than the original's on purpose, as playing is harder with the
GBA's buttons.

- **BALANCE-1** Every floor shall make the ordinary enemies hold out one more shot
  of a player without items, and its boss 25 more. Slimelets, ratlings and
  spiderlings stay as they are.
- **BALANCE-2** Every floor shall have more coloured waves. All colours come on
  every floor, equally likely.

| | Tiefen | Zisterne | Krypta | Schwelle | Source |
|---|---|---|---|---|---|
| Shots an enemy takes, hit points | 3, 10.5 | 4, 14 | 5, 17.5 | 6, 21 | new; the original's zombie has 21 everywhere |
| Shots a boss takes, hit points | 25, 87.5 | 50, 175 | 75, 262.5 | 100, 350 | new; the original's have 250, 350, 450 and 700, which took too long |
| Coloured waves | 25 % | 50 % | 75 % | 100 % | new; half in the original |

### Mood

- **MOOD-1** In the Depths, a drop shall fall to a random spot of the floor
  1 to 3 s after the last one and end in a small splash, without a sound.
- **MOOD-2** In the Zisterne, shallow water shall cover the floor, half
  transparent, 6 px up every wall and door, still with a few wandering streaks
  of light. It is clearly bluer than the stone and runs into the doorways.
  Figures and obstacles stand in it with their lowest 8 px, a third of small
  ones, and cast no shadow; a bright line marks the water on obstacles, but not
  on figures, walls and doors. Shots and pickups are dry. It moves as the well's (WELL-6).
  Sheets already mixed with its colour show them, so no figure takes a second
  sprite as in the well.
- **MOOD-3** In the Krypta, two cages shall hang still from the upper edge, part
  of the room picture, so figures pass in front of them.
- **MOOD-4** In the Schwelle, slanted strips of light shall lie in the room,
  part of the room picture.
- **MOOD-5** No mood effect shall change a rule or hide an enemy or a shot.

### Bosses

BOSS-1, 3, 4, 5 and 6 hold for every boss; its helpers count as slimelets do. Each
new boss has one trait of its own and otherwise uses the slime's attacks, or lets
things fall, with its own pictures and sounds. The slime's shots are yellow, the rat's red as those
of every enemy, the spider's white, the troll's and every cauldron's orange (STATUS-8); whatever poisons is
green (STATUS-7).

- **RAT-1** The rat shall run at its target for 2 to 3 s, then stand and attack
  once, choosing at random among burst, bags and ratlings.
- **RAT-2** Bags shall fall from above at a distance from the player, one after
  another, and burst where they land as globs do. The drops poison (STATUS-7).
- **RAT-3** The rat, the spider and the troll shall appear without a sound, as in
  the original.
- **SPIDER-1** The spider shall dash at its target for 0.8 to 1.2 s, faster than
  the player, then attack once and rest, choosing at random among leap, web
  balls, spit and spiderlings. Its rest is the time to hit it.
- **SPIDER-2** WHEN it leaps, it shall leave the room upwards. Its shadow
  follows the target, holds still as a warning, and the spider lands there with
  a ring of shots. In the air it can neither hurt nor be hurt.
- **SPIDER-3** Web balls shall burst as globs do, and spit is the slime's burst,
  but poisons (STATUS-7). The spider dies with the voice of the original's small
  one, as it has none.
- **TROLL-1** The troll shall walk and attack at a fixed interval, choosing at
  random among ring, burst, bone balls, bone piles, a cauldron (ENEMY-12) and
  summoning a skeleton warrior.
- **TROLL-2** Bone piles shall fall at a distance from the player and lie. WHEN
  the player comes near, a shot hits one or 15 s are over, it shall burst into
  shots as the balls do. They vanish with the troll.
- **TROLL-3** Bone balls shall burst as globs do.

### Stage 4 values

| Value | Rat | Spider | Troll | Source |
|---|---|---|---|---|
| Speed | 37.5 px per s | 90 px per s | 45 px per s | ENEMY-8; the original's rat has 55, its spider 120 |
| Attack interval | one per stop | one per stop, then 1 s of rest | 2 s | the troll a quarter slower than the original, as the slime |
| Thrown at once | 3 bags | 2 web balls | 2 bone balls, 3 piles or a cauldron | simplified |
| Shots of each burst object | 5 | 5 | 5 | as the slime's globs |
| Helpers per summoning, most alive | 2 to 3, 4 | 2 to 3, 4 | 1, 2 | fewer than the original |
| Helper hit points, speed | 7, 45 px per s | 3.5, 45 px per s | those of the skeleton warrior | hit points original, speed ENEMY-8 |

| Value | Stage 4 | Source |
|---|---|---|
| Spider's shadow: follows, holds still | 1.2 s at 50 px per s, 0.6 s | original |
| Distance that sets off a bone pile | 28 px | original |
| Bags and piles: distance from the player, time between two | at least 40 px, 0.4 s | distance new, as they fall without a shadow; time original |
| Enemies in a wave for the original's 2 to 4, 5 and 6 | 2, 3, 3 | as in the Depths |
| Crystal as a room reward on the new floors | 10 %, the other 10 % nothing | new; about 4 a run |
| Damage of every boss, helper and shot | half a heart | as the slime |

### Stage 4 acceptance

- Every rule has a host test that was red first. Layouts from 1000 seeds per
  floor meet the floor rules, and enemies reach the player in every new room.
- The scripted run goes through all floors built so far to the ending.
- No frame is dropped in the fullest new room and in each boss fight with the
  eight most demanding items and three standing staffs.
- Sprite tiles and palettes stay within the hardware's limits on every floor.
- The developer plays a run after each step.

## Stage 5

Burning, poison and slowing, with the items and enemies that cause them. Earlier stages stay valid
unless a line here changes them. Built in five steps, each playable and
accepted on its own:

- **5a, burning:** burning on enemies and bosses, Glutkäfer, Kruzefix.
- **5b, poison:** green enemies, poison on the player, Faules Ei, Magischer
  Schinken.
- **5c, lantern and bag:** Höllenlaterne, Pestsack.
- **5d, slowing:** black enemies, the boss spider's web.
- **5e, Tollkirsche** (approved 2026-12-30).

Left out on purpose: stunning, status icons, sparks, bubbles and any
other effect beside the colour.

### Burning and poison

- **STATUS-1** Burning and poison shall hurt whoever has them at a fixed beat
  until their time is over. Getting the same one again sets its time back to
  full, never shortens it and never adds up.
- **STATUS-2** WHILE a figure burns it shall be red, WHILE poisoned it
  shall be green, in its light and dark shades. The strength of the
  colour swells and fades softly, quicker in red than in green, and never goes
  back to the figure's own colours. Whoever has both is red. Each colour is one
  sprite palette for all figures.
- **STATUS-3** The damage of a beat shall push nobody. An enemy or boss can die
  of it as of a shot. WHILE a boss is in the air it keeps its colour, but burning and
  poison wait, as no shot hurts it there. The original's boss goes on losing hit points and dies
  as it lands.
- **STATUS-4** WHILE the player is poisoned or burns, each beat shall cost half a heart,
  make the player invulnerable as a hit does, and can kill. A beat that falls
  into invulnerability waits until that ends. In the well both rest.
- **STATUS-5** Both shall stay with the player through doors. Whatever heals
  or adds a heart ends the poison, as in the original, but not the burning.
- **STATUS-6** Staffs shall be neither poisoned nor burnt.
- **STATUS-7** Every shot that poisons shall be green, and no other: the drops of
  the player's and the rat's bags, the spit of both spiders, the shots of a green
  mage, the bone of a green bone thrower and the shots of BELLA-3, where barrels and
  chestnuts keep their look. Nothing else of a boss poisons.
- **STATUS-8** The shots of the troll's ring and burst shall set the player on
  fire and be orange, and so shall those of every cauldron. The shots of its bones shall
  be white and not burn.

### 5b: Green enemies

- **GREEN-1** A coloured wave (ENEMY-5) can also be green: a touch, a mage's
  shot or a bone that hurts the player shall also poison.

### 5c: Lantern and bag

- **LANTERN-1** A circle around the player shall stay as bright as ever, its
  edge flickering by a pixel, while all else in the room but the status is
  three tenths as bright, not in the well and the courtyard. As the hardware
  has one strength for all that is half transparent, water, shadows and piercing
  shots are denser meanwhile, and in the dark the floor under water is hidden. Sprites as the hardware's window
  give the circle, the layer of the pillar of light the dark. So
  half transparent sprites draw the circles under the staffs (STAFF-18)
  meanwhile, as bright in the dark as in the light, and the dark is gone while
  the pillar stands (USE-4).
- **LANTERN-2** Every enemy and boss whose feet are within the circle's radius of the
  player's shall burn, and for
  0.5 s after leaving it. The original's cone, which turns with the player, and
  its secrets are left out.
- **BAG-1** WHEN the player or a standing staff shoots and 10 s have passed
  since the last bag, the player shall throw one, ahead or towards the staff's
  target. It tumbles straight on as far as a shot, whatever the shot items do.
  The original's bag lies behind the player until then.
- **BAG-2** WHEN it hits an enemy, the boss, a wall or an obstacle that stops
  shots, or at the end of its way, it shall burst into five drops with the sound
  of the rat's bag. Bag and drops do the damage of a plain shot (3.5) and poison
  for 3 s. The drops fly as the player's shots, are green (STATUS-7) and spare whom the bag hit.
  Fewer fly while there are many other shots, as those share the nine sprites (ITEM-5).
  Shot items act on the drops, which stay green with the Glutkäfer. In the
  original the bag itself does no damage, and 8 to 12 drops fly 28 px.

### 5d: Slowing and black enemies

- **SLOW-1** WHILE slowed, the player shall walk and push slower, and the walk
  animation shall follow. Shooting stays as fast. Getting slowed again sets the
  time back to full and never adds up.
- **SLOW-2** Slowing shall stay with the player through doors, and healing shall not
  end it. Staffs are never slowed.
- **SLOW-3** WHILE slowed, the player shall be black, in greys that swell and fade as green
  does (STATUS-2); only the eyes stay bright. Red and green come first.
  It darkens the player's own palette and takes no other.
- **SLOW-4** The shots of the boss spider's web balls and of the ring at its landing
  shall slow and stay white.
- **BLACK-1** A coloured wave can also be black, as GREEN-1 says. A touch, a
  mage's shot or a bone of a black enemy that hurts the player shall also slow.
- **BLACK-2** WHEN a black enemy has fallen, a ring of shots that slow shall fly from its
  spot, turned at random. The original fires at the moment of death; here the fall
  is the warning, and the death alone already costs much time. Whoever falls in the
  doorway leaves none, as walls stop shots. WHILE the reward of a cleared room is being laid
  down, the ring waits up to two frames, as both are too much for one.
- **BLACK-3** The ring of a wave's last enemy shall fly as well, though the
  doors are open by then, as in the original.
- **BLACK-4** The shots of black enemies that slow, but for the bone (ENEMY-16), shall be dark with a light rim. The
  original's have no rim and hardly show on the small dark picture.

### 5e: Tollkirsche

- **BELLA-1** WHILE the player has the Tollkirsche, the shots of the player and the
  standing staffs shall have one more effect, another one every 3 s, in an order
  shuffled anew once each has had its turn, none twice in a row. The ending shows none.
- **BELLA-2** Six effects are those of the Dreizüngige Schlange, without its slower
  fire, the Hüpfball, the Geisterpfeil, the Welliger Aal, the Dartscheibe and the
  Wespennest. One whose item the player has adds nothing.
- **BELLA-3** With the other two the shots shall set enemies and bosses on fire and be
  orange, or poison them for 3 s and be green, also with the Glutkäfer. They burn as
  long as with the Glutkäfer, in the original half as long. The sword
  does neither.
- **BELLA-4** A shot shall keep the effect it was fired with; only a circle is let go
  as its turn ends. The drops of the Pestsack have none.
- **BELLA-5** WHILE the player has the Tollkirsche, the figure's colours shall wander
  through all hues, once around in 1.5 s, also in the ending, as the rainbow of the
  effects demo does. Red, green and black (STATUS-2, SLOW-3) come first. As SLOW-3 it
  takes no other palette. The figure is not bent, unlike the original's.
- Left out of the original's: fireworks, bubbles, stunning, slowing and fear, the
  wavering figure and the longer burning and poison of the player.

### Stage 5 values

| Item | Effect | Source |
|---|---|---|
| Glutkäfer | shots, also those of the staffs, and the sword set enemies and bosses on fire; friends do not. The shots glow orange instead of violet, chestnuts stay as they are | original |
| Kruzefix | one-use item: every enemy in the room and the boss burn | original, there charged by crystals |
| Höllenlaterne | a circle of light around the player burns whoever stands in it; see LANTERN | original, there a cone |
| Pestsack | the player throws bags that poison; see BAG | original, simplified |
| Tollkirsche | damage x 0.65 and fire rate x 0.75, with all other items and books; the effect of the shots changes, see BELLA | original, simplified |
| Faules Ei | one more heart; poisons the player once; whoever touches the player is poisoned | original |
| Magischer Schinken | one more heart; poison on the player lasts half as long | original |

| Value | Stage 5 | Source |
|---|---|---|
| Burning: time, beat, damage | 4.5 s, 1.5 s, 3.5 | original, there 3.375 |
| Time between two bags | 10 s | original |
| Lantern's circle: radius | 44 px | new; the original's cone reaches 96 px |
| Poison on enemies and bosses: beat, damage | 3 s, 7 | original |
| Poison on the player: beat | 3 s | original |
| Burning of the player by a troll's shot: time, beat | 1.5 s, 1.5 s, so half a heart | original |
| Poison by touching the player with the Faules Ei | 12 s | original |
| Poison of the Faules Ei on the player, of a green enemy, of the rat's bags, of both spiders' spit | 6 s, a whole heart | original |
| Slowed player: speed, time | 80 %, 2 s | weaker than the original's 60 %, so that yellow enemies stay slower; time original |
| Ring of a black enemy: shots, speed, range, damage | 6, 90 px per s, 160 px, half a heart | original, there 8 shots |
| Black enemy: tint | 40 % as bright | original |

### Stage 5 acceptance

- Every rule has a host test that was red first.
- The number of sprite palettes is measured in the fullest fights with burning
  and poisoned figures and never exceeds 16.
- No frame is dropped in the fullest wave with every enemy burning and poisoned,
  nor when a whole black wave falls at once.
- The developer plays a round after each step and judges the colours on the
  small picture.

## Stage 6

The item Verzauberte Spielbox opens a first Game Boy with a small game of its own:
the player fights through rooms of skeletons to a boss and a last scene. In the
original it opens this port. Stages 1 to 5 stay valid.

### The box

- **BOX-1** The Verzauberte Spielbox shall improve the player as the Zauberkasten does and
  lie among the other items, in English "Enchanted Game Box".
- **BOX-2** WHEN the player has picked it up and its text is gone, the box shall open by
  itself, once. It waits while a fight runs, the screen fades or the player is dead, but
  not for a wave that has not begun.
- **BOX-3** As the box opens, the picture before, the dungeon or the pause, shall break into
  ever coarser pixels within 0.8 s, take on the green and black shades of the first Game Boy and
  go out shade by shade. Then the device shall come down from above within 3 s, so its buttons
  pass by and only its upper part stays. After a chime the game's title shows.
- **BOX-4** WHILE the box is open, the run shall stand still and its music and sounds be
  silent. Left, it goes on where it stopped. The box opens at its title each time; the
  original's goes on where it was closed.
- **BOX-5** The game's picture shall be 120 x 112 px of two shades, dark on light, each pixel
  on or off. Above a room show the hearts and the room's number. Its sounds are single square
  waves.

### The small game

- **BOX-6** The title shall show the game's name over a gate with a figure and six pairs of
  eyes that shut slowly, each in its own time. Start or A begins a new game.
- **BOX-7** The cross shall walk in four directions along the cells of a room. The player stops
  as soon as it is let go, and between two cells turns to the nearer gap in the direction held.
  Of two directions held the one pressed last counts; along a wall there the player follows the
  other one until the next gap.
- **BOX-8** A shall strike with the sword ahead, once per press, without a pause between
  strikes. B shall shoot ahead, also while held.
- **BOX-9** Each room shall be a new maze without dead ends, in which every place can be reached.
  It begins with 2 s in which nothing moves and the enemies blink.
- **BOX-10** The door on the right shall open once no enemy lives and lead to the next room.
  There is no way back.
- **BOX-11** A skeleton shall come to the player on the shortest way. A hit pushes it back by
  half a cell.
- **BOX-12** WHEN an enemy or a bone touches the player, the player shall lose a heart, be safe for
  2 s and may walk through enemies; skeletons stop for a third of a
  second, as does the big one unless it charges.
- **BOX-13** Every three rooms one more skeleton shall wait, and in the first of these rooms an up
  shall lie, drawn from those not at their most: damage, fire rate (only of the shots), speed, or
  one more heart, which comes full.
- **BOX-14** A room won shall leave a heart near its middle half the time. It can always be taken
  and fills one heart, if one is empty.
- **BOX-15** Start shall open a menu with "Weiter", "Ende", which leads back to the run, and the
  four stats below them. WHERE the debug menu is on (DEBUG-1, DEBUG-6), it also offers "Debug", with
  the ways to go to the boss and to kill all enemies of the room.
- **BOX-16** WHEN the last heart is lost, the enemies shall vanish and the player turn around itself
  in quarters and lie down, with a falling sound. Then "GAME OVER" shows with the number of rooms
  done, and after a second Start or A leads to the title.

### Its end

- **BOX-17** Room 22 shall have no walls inside and hold a big skeleton. It walks to the player,
  stops and blinks, charges to the wall, up, down, left or right, whichever way led most to the
  player as the blinking began, and is dazed there. No hit pushes it.
- **BOX-18** WHILE it walks, it shall throw one bone at a time to where the player stands. A bone
  flies straight until it meets the player or the wall; the sword does not stop it.
- **BOX-19** At half its hits it shall call two skeletons, once. The door opens when all are dead.
- **BOX-20** In room 23 the player shall walk by itself to a slime, with a short fanfare. Then
  "Tut mir leid, aber Michler ist in einem anderen Dungeon" shows above them, in English "Sorry,
  but Michler is in another dungeon". After a second Start or A leads to the title.
- **BOX-21** A tune of the original's piece "eerie", played by the Game Boy's own voices, shall run
  through title and rooms. It pauses in the menu and stops at the player's death.

### Stage 6 values

All new. Lengths are pixels of the small game's picture; a cell has 8.

| Value | Stage 6 |
|---|---|
| Hearts at the start, most | 3, 8 |
| Room | 15 x 13 cells with its walls |
| Player's speed | 38 px per s |
| Shots: pace, speed | 1 per s, 120 px per s |
| An up: damage, fire rate, speed | +1, 0.13 s less between two shots, +4 px per s |
| Most ups of each stat | 5 |
| Skeletons | 2 in rooms 1 to 3, up to 8 in rooms 19 to 21 |
| Skeleton: hits, speed | 3, 4 from room 16; 30 px per s |
| Big skeleton: hits, size | 20, 16 x 16 px |
| Big skeleton: speed walking, charging | 12 px per s in each direction, 60 px per s |
| Big skeleton: time walking, blinking, dazed | 3 s, 1 s, 1.5 s |
| Bones: speed, time between two | 30 px per s, at least 2 s |

### Stage 6 acceptance

- Every rule of the small game has a host test that was red first.
- No frame is dropped while the box is open.
- The developer plays it to its end and accepts it; done on 2026-12-31.
