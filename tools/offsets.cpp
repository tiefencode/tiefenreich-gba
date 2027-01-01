// Prints where tools/play.lua finds the game's state. The layout is the same on the host and the GBA.
#define private public
#include "world.h"

#include <cstddef>
#include <cstdio>

using namespace game;

#define FIELD(name, member) std::printf("%s = %zu,\n", name, offsetof(Game, member))

int main()
{
    FIELD("screen", screen);
    FIELD("in_well", world.in_well);
    FIELD("in_courtyard", world.in_courtyard);
    FIELD("outside", world.outside);
    FIELD("player", world.player);
    FIELD("hearts", world.player.half_hearts);
    FIELD("staffs", world.staffs);
    FIELD("staffs_owned", world.staffs_owned);
    FIELD("stats", world.stats);
    FIELD("items", world.items);
    FIELD("keys", world.keys);
    FIELD("found_left", world.found_left);
    FIELD("choice", choice);
    FIELD("box_shown", box_shown);
    FIELD("box_player", box.player);
    FIELD("box_state", box.state);
    FIELD("box_hearts", box.hearts);
    FIELD("box_boss_x", box.boss.x);
    FIELD("box_rooms", box.rooms);
    FIELD("box_ups", box.ups);
    FIELD("box_up", box.up_lies);
    FIELD("box_ready", box.ready);
    FIELD("box_heart", box.heart_lies);
    FIELD("box_skeletons", box.skeletons);
    FIELD("carried", world.carried);
    FIELD("found_kind", world.found_kind);
    FIELD("events", events);
    FIELD("level", world.level);
    FIELD("climbs", world.climbs);
    FIELD("rooms", world.floor.rooms);
    FIELD("boss_room", world.floor.boss);
    FIELD("exit", world.floor.exit);
    FIELD("skunk", world.skunk);
    FIELD("eye", world.eye);
    FIELD("eye_flies", world.eye_flies);
    FIELD("boss", world.boss.state);
    FIELD("boss_position", world.boss.position);
    FIELD("boss_hit_points", world.boss.hit_points);
    FIELD("boss_attacking", world.boss.attacking);
    FIELD("boss_attack", world.boss.attack);
    FIELD("shots", world.shots);
    FIELD("enemies", world.enemies);
    FIELD("room", world.room);
    FIELD("wave_left", world.wave_left);
    FIELD("waiting", world.waiting);
    FIELD("countdown", world.countdown);
    FIELD("wave_side", world.wave_side);
    FIELD("obstacles", world.obstacles);
    FIELD("plan_step", world._plan_step);
    FIELD("transition", world._transition);
    FIELD("costly", world._costly);
    FIELD("costly_kind", world._costly_kind);
    FIELD("colour", world._colour);
    FIELD("bag_left", world.bag.left);
    FIELD("bag_wait", world.bag.wait);
    FIELD("poisoned", world.player.poisoned);
    FIELD("slowed", world.player.slowed);
    FIELD("boss_burning", world.boss.burning);
    FIELD("boss_poisoned", world.boss.poisoned);
    FIELD("carriers", world._carriers);
    std::printf("skeleton_size = %zu, skeleton_hits = %zu,\n", sizeof(Skeleton), offsetof(Skeleton, hits));
    std::printf("max_enemies = %d,\n", max_enemies);
    std::printf("max_shots = %d, shot_size = %zu, shot_harder = %zu, shot_barrel = %zu,\n", max_shots, sizeof(Shot),
                offsetof(Shot, harder), offsetof(Shot, barrel));
    std::printf("enemy_size = %zu, enemy_state = %zu, enemy_position = %zu, enemy_hit_points = %zu, enemy_burning = %zu, enemy_poisoned = %zu, enemy_attack = %zu,\n", sizeof(Enemy), offsetof(Enemy, state),
                offsetof(Enemy, position), offsetof(Enemy, hit_points), offsetof(Enemy, burning), offsetof(Enemy, poisoned), offsetof(Enemy, attack));
    std::printf("max_obstacles = %d, obstacle_size = %zu, footprint = %zu, movable = %zu, broken = %zu,\n", max_obstacles,
                sizeof(Standing), offsetof(Standing, footprint), offsetof(Standing, movable), offsetof(Standing, broken));
    std::printf("staff_size = %zu, staff_position = %zu,\n", sizeof(Staff), offsetof(Staff, position));
    std::printf("fire_interval = %zu, range = %zu, fans = %zu, bounces = %zu, pierces = %zu, hits_harder = %zu, swells = %zu, grown = %zu, waves = %zu, wards = %zu, ignites = %zu, barrels = %zu, circles = %zu, seeks = %zu,\n",
                offsetof(Stats, fire_interval), offsetof(Stats, range), offsetof(Stats, fans), offsetof(Stats, bounces),
                offsetof(Stats, pierces), offsetof(Stats, hits_harder), offsetof(Stats, swells),
                offsetof(Stats, grown), offsetof(Stats, waves), offsetof(Stats, wards), offsetof(Stats, ignites),
                offsetof(Stats, barrels), offsetof(Stats, circles), offsetof(Stats, seeks));
    std::printf("room_size = %zu, next = %zu, locked = %zu, cleared = %zu, visited = %zu, chest = %zu, loot = %zu,\n", sizeof(Room),
                offsetof(Room, next), offsetof(Room, locked), offsetof(Room, cleared), offsetof(Room, visited), offsetof(Room, chest),
                offsetof(Room, loot));
    std::printf("room_count = %d, item_count = %d, box_dissolve = %d,\n", room_count, item_count, box_dissolve_frames);
    std::printf("game_box = %d,\n", int(Item::game_box));
    std::printf("map = %d,\n", int(Item::map));
    std::printf("pickup_size = %zu, pickup_position = %zu,\n", sizeof(Pickup), offsetof(Pickup, position));
    std::printf("levels = %d,\nchests = { ", level_count);

    for(int i = 0; i < layout_count; ++i)
    {
        const RoomLayout& layout = room_layouts[i];
        const Rect box = layout.chest >= 0 ? layout.obstacles[layout.chest].footprint : Rect();
        std::printf("[%d] = { %d, %d }, ", i, box.x + box.w / 2, box.y + box.h);
    }

    std::printf("},\n");
}
