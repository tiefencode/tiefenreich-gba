#!/bin/sh
# Converts the original's sounds to 16 kHz mono WAV in audio/ (macOS afconvert).
# Usage: tools/convert_audio.sh <path to the tiefenreich checkout>
set -e
sfx="$1/assets/audio/sfx"
cd "$(dirname "$0")/.."
while read -r name file; do
    afconvert -f WAVE -d LEI16@16000 -c 1 "$sfx/$file" "audio/$name.wav"
    # Rewritten as a plain PCM WAV: the GBA's sound tool takes afconvert's own header for an empty sound
    python3 - "audio/$name.wav" <<'PLAIN'
import sys, wave
with wave.open(sys.argv[1]) as sound:
    samples = sound.readframes(sound.getnframes())
with wave.open(sys.argv[1], "wb") as sound:
    sound.setparams((1, 2, 16000, 0, "NONE", ""))
    sound.writeframes(samples)
PLAIN
done <<LIST
shot shoot_1.wav
impact_1 tear_pop_1.wav
impact_2 tear_pop_2.wav
impact_3 tear_pop_3.wav
player_hurt_1 player_hurt_1.ogg
player_hurt_2 player_hurt_2.ogg
enemy_idle_1 enemy_idle_1.ogg
enemy_idle_2 enemy_idle_2.ogg
enemy_hurt enemy_hurt.ogg
enemy_dies enemy_dies.ogg
skeleton_idle_1 skeleton_warrior_idle_1.ogg
skeleton_idle_2 skeleton_warrior_idle_2.ogg
skeleton_hurt skeleton_warrior_hurt.ogg
skeleton_dies skeleton_warrior_dies.ogg
slimelet_dies slimelet_dies.ogg
door door_1.ogg
door_open door_open_1.ogg
door_unlock door_unlock_1.ogg
chest_open chest_open_1.ogg
pickup pickup_1.ogg
heal heal_1.ogg
item_drop item_drop_1.ogg
exit_appears exit_appear_1.ogg
staff_set staff_1.ogg
swing swing_1.ogg
staff_hit staff_hit_1.ogg
staff_break staff_break_1.ogg
staff_gone staffs_broken_1.ogg
staff_charged staff_charged_1.ogg
boss_idle_1 boss_1_idle_1.ogg
boss_idle_2 boss_1_idle_2.ogg
boss_appears boss_1_text.ogg
boss_shot boss_1_shoot.ogg
boss_dies boss_1_dead.ogg
glob_splat slime_splat_1.ogg
rat_idle_1 boss_rat_idle_1.ogg
rat_idle_2 boss_rat_idle_2.ogg
rat_shot boss_rat_attack.ogg
rat_dies boss_rat_die.ogg
ratling_dies ratling_dies.ogg
bag_split bag_split_1.ogg
spider_idle_1 boss_spider_idle_1.ogg
spider_idle_2 boss_spider_idle_2.ogg
spider_shot_1 boss_spider_shoot_1.ogg
spider_shot_2 boss_spider_shoot_2.ogg
spider_dies spider_dies.ogg
small_spider_idle_1 spider_idle_1.ogg
small_spider_idle_2 spider_idle_2.ogg
small_spider_hurt spider_hurt.ogg
spiderling_dies spiderling_dies.ogg
web_rip web_rip_1.ogg
troll_idle_1 boss_troll_idle_1.ogg
troll_idle_2 boss_troll_idle_2.ogg
troll_shot boss_troll_attack.ogg
troll_dies boss_troll_die.ogg
bone_crack bone_crack_1.ogg
obstacle_break obstacle_break_1.ogg
alchemist_idle_1 alchimyst_idle_1.ogg
alchemist_idle_2 alchimyst_idle_2.ogg
alchemist_hurt alchimyst_hurt.ogg
alchemist_dies alchimyst_dies.ogg
cauldron_clank cauldron_clank.ogg
menu menu_bonk_1.ogg
story_fall story_fall.ogg
story_splash story_splash.ogg
LIST
# The blips of the game on the game box: a few square waves, as the first Game Boy plays them
python3 - <<'BLIPS'
import math
import wave
blips = {"box_on": ((880, 90), (1320, 420)), "box_strike": ((520, 25), (390, 25)), "box_shot": ((1050, 30), (780, 30), (580, 40)),
         "box_hit": ((230, 35), (170, 45)), "box_hurt": ((330, 60), (220, 60), (165, 90)), "box_door": ((660, 60), (880, 110)),
         "box_menu": ((990, 40),),
         "box_heal": ((784, 50), (1047, 90)), "box_up": ((523, 55), (659, 55), (784, 55), (1047, 150)),
         # A warble that falls with each quarter turn of the dead player, then two low notes as it lies
         "box_over": (*(note for i in range(12) for note in ((988 * 0.9 ** i, 67), (740 * 0.9 ** i, 66))), (196, 130), (131, 420))}
for name, notes in blips.items():
    samples = b""
    for pitch, length in notes:
        count = 16 * length
        for i in range(count):
            level = 9000 * (count - i) // count
            samples += (level if int(i * pitch * 2 / 16000) % 2 else -level).to_bytes(2, "little", signed=True)
    with wave.open(f"audio/{name}.wav", "wb") as sound:
        sound.setparams((1, 2, 16000, 0, "NONE", ""))
        sound.writeframes(samples)

# A dying skeleton: a short cry upwards, then a wail that falls and trembles more and more, from a full to a thin pulse
samples, phase, count = b"", 0.0, 16 * 620
for i in range(count):
    t = i / count
    pitch = 380 + 2600 * t if t < 0.12 else 692 * (115 / 692) ** ((t - 0.12) / 0.88)
    phase += pitch * (1 + (0.02 + 0.13 * t) * math.sin(2 * math.pi * 13 * i / 16000)) / 16000
    level = round(9000 * (1 - t) ** 0.6)
    samples += (level if phase % 1 < (0.5 if t < 0.45 else 0.25) else -level).to_bytes(2, "little", signed=True)
with wave.open("audio/box_dies.wav", "wb") as sound:
    sound.setparams((1, 2, 16000, 0, "NONE", ""))
    sound.writeframes(samples)
BLIPS
