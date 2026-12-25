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
    FIELD("player", world.player);
    FIELD("hearts", world.player.half_hearts);
    FIELD("staff", world.staff);
    FIELD("boss", world.boss);
    FIELD("boss_position", world.boss.position);
    FIELD("boss_hit_points", world.boss.hit_points);
    FIELD("boss_attacking", world.boss.attacking);
    FIELD("boss_attack", world.boss.attack);
    FIELD("enemies", world.enemies);
    FIELD("pickups", world.pickups);
    FIELD("room", world.room);
    FIELD("has_key", world.has_key);
    FIELD("wave_left", world.wave_left);
    FIELD("transition", world._transition);
    FIELD("blocked", world._blocked);
    std::printf("enemy_size = %zu, enemy_state = %zu, enemy_position = %zu,\n", sizeof(Enemy), offsetof(Enemy, state),
                offsetof(Enemy, position));
    std::printf("pickup_size = %zu, pickup_position = %zu,\n", sizeof(Pickup), offsetof(Pickup, position));
}
