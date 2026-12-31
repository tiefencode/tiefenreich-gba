#pragma once

#include "world.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

using namespace game;

static int failures = 0;

[[maybe_unused]] static const Stats base = stats_of(0);
[[maybe_unused]] static const int player_speed = base.speed;
[[maybe_unused]] static const int player_half_hearts = base.half_hearts;
[[maybe_unused]] static const int fire_interval = base.fire_interval;
[[maybe_unused]] static const int shot_damage = base.damage;

#define CHECK(condition) \
    do { if(!(condition)) { ++failures; std::printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); } } while(false)

[[maybe_unused]] static Input pad(const char* keys)
{
    Input input;
    input.left = std::strchr(keys, 'l');
    input.right = std::strchr(keys, 'r');
    input.up = std::strchr(keys, 'u');
    input.down = std::strchr(keys, 'd');
    input.shoot = std::strchr(keys, 'b');
    input.staff = std::strchr(keys, 'a');
    input.use = std::strchr(keys, 'x');
    input.start = std::strchr(keys, 's');
    input.any = *keys;
    return input;
}

template<class Stepped>
[[maybe_unused]] static void run(Stepped& stepped, int frames, const char* keys = "")
{
    for(int i = 0; i < frames; ++i) stepped.step(pad(keys));
}

template<class Condition>
[[maybe_unused]] static bool run_until(World& world, int frames, const char* keys, Condition condition)
{
    for(int i = 0; i < frames; ++i)
    {
        if(condition()) return true;
        world.step(pad(keys));
    }
    return condition();
}

template<class Items>
[[maybe_unused]] static int alive(const Items& items)
{
    int count = 0;
    for(const auto& item : items) count += item.alive;
    return count;
}

[[maybe_unused]] static int living(const World& world)
{
    int count = 0;
    for(const Enemy& enemy : world.enemies) count += enemy.state == EnemyState::entering || enemy.state == EnemyState::chasing;
    return count;
}

[[maybe_unused]] static constexpr Vec at(int x, int y)
{
    return { x * unit, y * unit };
}

[[maybe_unused]] static constexpr Side sides[] = { Side::up, Side::right, Side::down, Side::left };

constexpr int zombie_hit_points = enemy_hit_points(0);
constexpr int item_layout = 4;
constexpr int chest_layout = 2;
constexpr int left_room = 4;

// A floor made of one room, room 0, with a start room behind each of its doors, for a player without keys.
// The start room itself has no wave here, so the tests have one with open doors.
[[maybe_unused]] static World around(int layout, unsigned seed = 1)
{
    World world(seed);
    for(Room& room : world.floor.rooms) { room = Room(); for(int& next : room.next) next = -1; }
    Room& middle = world.floor.rooms[0];
    middle.layout = layout;
    middle.cleared = layout == start_layout;
    world.keys = 0;
    middle.chest = room_layouts[layout].chest >= 0 ? Chest::closed : Chest::none;
    world.floor.exit = Side::up;
    for(Side side : sides)
    {
        if(layout == boss_layout && side == world.floor.exit) continue;
        const int next = int(side) + 1;
        middle.next[int(side)] = next;
        world.floor.rooms[next].next[int(opposite(side))] = 0;
        world.floor.rooms[next].cleared = true;
    }
    return world;
}

// The empty boss room without its boss: a plain floor to test on
[[maybe_unused]] static World arena(unsigned seed = 1)
{
    World world = around(boss_layout, seed);
    world.enter(0, Side::left);
    world.boss = Boss();
    world.floor.rooms[0].cleared = true;
    world.player.position = at(100, 90);
    return world;
}

[[maybe_unused]] static Enemy& put_enemy(World& world, EnemyKind kind, const Vec& position, EnemyColour colour = EnemyColour::none)
{
    Enemy& enemy = world.enemies[0];
    enemy = Enemy();
    enemy.kind = kind;
    enemy.colour = colour;
    enemy.state = EnemyState::chasing;
    enemy.position = position;
    enemy.hit_points = kind == EnemyKind::slimelet ? slimelet_hit_points : zombie_hit_points;
    return enemy;
}

[[maybe_unused]] static Enemy& put_zombie(World& world, const Vec& position)
{
    return put_enemy(world, EnemyKind::zombie, position);
}

[[maybe_unused]] static Staff& staff_of(World& world)
{
    for(Staff& staff : world.staffs) { if(staff.standing) return staff; }
    return world.staffs[0];
}

[[maybe_unused]] static void put_deadly_shot(World& world, const Vec& position)
{
    world.shots[0] = Shot();
    world.shots[0].alive = true;
    world.shots[0].position = position;
    world.shots[0].damage = hit_points_of(BossKind::rat);
}

// Walks up to a door and back and waits for the countdown, which starts a waiting wave there
[[maybe_unused]] static void start_wave(World& world, Side side = Side::up)
{
    constexpr Vec doors[] = { at(160, 30), at(290, 90), at(160, 150), at(30, 90) };
    const Vec place = world.player.position;
    world.player.position = at(160, 90);
    world.step(Input());
    world.player.position = doors[int(side)];
    world.step(Input());
    world.player.position = place;
    for(int i = 1; i < countdown_frames && world.waiting; ++i) world.step(Input());
}

[[maybe_unused]] static void kill_all(World& world)
{
    for(Side side : sides)
    {
        if(world.waiting && world.door(side) == DoorState::closed) start_wave(world, side);
    }
    int guard = 0;
    while(world.combat() && ++guard < 5000)
    {
        world.player.half_hearts = player_half_hearts;
        for(Enemy& enemy : world.enemies)
        {
            if(enemy.state != EnemyState::chasing) continue;
            put_deadly_shot(world, enemy.position);
        }
        world.step(Input());
    }
    CHECK(! world.combat());
}

// Every place in the room a body gets to from the door, on a grid of 2 px
[[maybe_unused]] static constexpr int grid_wide = 320 / 2;
[[maybe_unused]] static constexpr int grid_high = 180 / 2;
[[maybe_unused]] static int walkable[grid_high * grid_wide];

[[maybe_unused]] static int find_walkable(const World& world, const Vec& start, int half_width, int half_height)
{
    static bool seen[grid_high * grid_wide];
    std::memset(seen, 0, sizeof(seen));
    int head = 0;
    int tail = 0;
    walkable[tail++] = start.y / unit / 2 * grid_wide + start.x / unit / 2;
    seen[walkable[0]] = true;
    while(head < tail)
    {
        const int from = walkable[head++];
        for(int next : { from - 1, from + 1, from - grid_wide, from + grid_wide })
        {
            const Rect body = body_at(at(next % grid_wide * 2, next / grid_wide * 2), half_width, half_height);
            const bool in_room = body.x >= playfield.x && body.x + body.w <= playfield.x + playfield.w &&
                                 body.y >= playfield.y && body.y + body.h <= playfield.y + playfield.h;
            if(! in_room || seen[next] || ! world.is_free(body)) continue;
            seen[next] = true;
            walkable[tail++] = next;
        }
    }
    return tail;
}

static int report()
{
    std::printf(failures ? "%d checks failed\n" : "all tests passed\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
