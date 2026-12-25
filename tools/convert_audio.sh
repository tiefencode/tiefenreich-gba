#!/bin/sh
# Converts the original's sounds to 16 kHz mono WAV in audio/ (macOS afconvert).
# Usage: tools/convert_audio.sh <path to the tiefenreich checkout>
set -e
sfx="$1/assets/audio/sfx"
cd "$(dirname "$0")/.."
while read -r name file; do
    afconvert -f WAVE -d LEI16@16000 -c 1 "$sfx/$file" "audio/$name.wav"
done <<LIST
shot shoot_1.wav
impact tear_pop_1.wav
player_hurt player_hurt_1.ogg
enemy_hurt enemy_hurt.ogg
enemy_dies enemy_dies.ogg
slimelet_dies slimelet_dies.ogg
door door_1.ogg
door_open door_open_1.ogg
door_unlock door_unlock_1.ogg
pickup pickup_1.ogg
heal heal_1.ogg
staff_set staff_1.ogg
staff_hit staff_hit_1.ogg
staff_break staff_break_1.ogg
boss_idle boss_1_idle_1.ogg
boss_shot boss_1_shoot.ogg
boss_dies boss_1_dead.ogg
glob_splat slime_splat_1.ogg
menu menu_bonk_1.ogg
LIST
