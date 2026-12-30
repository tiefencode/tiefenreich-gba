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
