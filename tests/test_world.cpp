#include "world.h"

#include <cstdio>
#include <cstdlib>
#include <initializer_list>

using namespace game;

static int failures = 0;

#define CHECK(condition) \
    do { if(!(condition)) { ++failures; std::printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); } } while(false)

static void run(World& world, int frames, const Input& input = Input())
{
    for(int i = 0; i < frames; ++i) world.step(input);
}

static Input pad(const char* keys)
{
    Input input;
    for(; *keys; ++keys)
    {
        if(*keys == 'l') input.left = true;
        if(*keys == 'r') input.right = true;
        if(*keys == 'u') input.up = true;
        if(*keys == 'd') input.down = true;
        if(*keys == 'b') input.shoot = true;
    }
    return input;
}

static int alive_shots(const World& world)
{
    int count = 0;
    for(const Shot& shot : world.shots) count += shot.alive;
    return count;
}

static void test_movement()
{
    World world;
    const Vec start = world.player.position;
    run(world, 10, pad("r"));
    CHECK(world.player.position.x - start.x == 10 * player_speed);
    CHECK(world.player.position.y == start.y);
    CHECK(world.player.facing == Facing::right);

    World diagonal;
    run(diagonal, 10, pad("ru"));
    const int dx = diagonal.player.position.x - start.x;
    const int dy = start.y - diagonal.player.position.y;
    CHECK(dx == dy);
    CHECK(dx > 1750 && dx < 1850);

    World opposite;
    run(opposite, 10, pad("lr"));
    CHECK(opposite.player.position.x == start.x);
}

static void test_last_pressed_direction_faces()
{
    World world;
    run(world, 2, pad("r"));
    run(world, 2, pad("ru"));
    CHECK(world.player.facing == Facing::up);
    run(world, 2, pad("r"));
    CHECK(world.player.facing == Facing::right);
    run(world, 2);
    CHECK(world.player.facing == Facing::right);
}

static void test_player_stays_in_the_room()
{
    for(const char* keys : { "l", "r", "u", "d", "lu", "ru", "ld", "rd" })
    {
        World world;
        for(int i = 0; i < 400; ++i)
        {
            world.step(pad(keys));
            CHECK(is_free(body_at(world.player.position, player_half_width, player_half_height)));
        }
    }
}

static void test_shooting()
{
    World world;
    run(world, 1, pad("r"));
    run(world, 1, pad("rb"));
    CHECK(alive_shots(world) == 1);
    const int y = world.player.position.y;
    run(world, 20, pad("ub"));
    CHECK(world.player.facing == Facing::right);
    CHECK(world.player.position.y < y);
    CHECK(alive_shots(world) == 1);
    run(world, 10, pad("b"));
    CHECK(alive_shots(world) == 2);
    run(world, 200);
    CHECK(alive_shots(world) == 0);
}

static void test_tapping_does_not_beat_the_fire_rate()
{
    World world;
    int fired = 0;
    int before = 0;
    for(int i = 0; i < 60; ++i)
    {
        world.step(i % 2 ? Input() : pad("b"));
        if(world.player.since_shot < before || (i == 0 && alive_shots(world))) ++fired;
        before = world.player.since_shot;
    }
    CHECK(fired == 2);
}

static void test_zombie_enters_and_reaches_the_player()
{
    World world;
    run(world, respawn_frames + 10);
    CHECK(world.zombie.state == ZombieState::entering);
    int frames = 0;
    while(world.player.half_hearts == player_half_hearts && frames < 3000)
    {
        world.step(Input());
        ++frames;
        if(world.zombie.state == ZombieState::chasing)
        {
            CHECK(is_free(body_at(world.zombie.position, zombie_half_width, zombie_half_height)));
        }
    }
    CHECK(world.player.half_hearts == player_half_hearts - 1);
    run(world, invulnerable_frames - 2);
    CHECK(world.player.half_hearts == player_half_hearts - 1);
    run(world, 5);
    CHECK(world.player.half_hearts == player_half_hearts - 2);
}

static void test_zombie_finds_the_player_everywhere()
{
    for(int y = playfield.y + 4; y < playfield.y + playfield.h - 4; y += 6)
    {
        for(int x = playfield.x + 7; x < playfield.x + playfield.w - 7; x += 6)
        {
            World world;
            world.player.position = { x * unit, y * unit };
            if(! is_free(body_at(world.player.position, player_half_width, player_half_height))) continue;
            int frames = 0;
            while(world.player.half_hearts == player_half_hearts && frames < 3000)
            {
                world.step(Input());
                ++frames;
            }
            if(world.player.half_hearts == player_half_hearts) std::printf("not reached: %d %d\n", x, y);
            CHECK(world.player.half_hearts < player_half_hearts);
        }
    }
}

static void test_shots_kill_the_zombie_and_the_next_one_comes()
{
    World world;
    world.zombie.state = ZombieState::chasing;
    world.zombie.position = { 200 * unit, 152 * unit };
    world.player.position = { 100 * unit, 152 * unit };
    world.player.half_hearts = 1000;
    run(world, 1, pad("r"));
    int frames = 0;
    while(world.kills == 0 && frames < 600)
    {
        world.step(pad("b"));
        ++frames;
    }
    CHECK(world.kills == 1);
    CHECK(frames >= 5 * fire_interval);
    CHECK(world.zombie.state == ZombieState::dying);
    run(world, dying_frames + respawn_frames + 5);
    CHECK(world.zombie.state == ZombieState::entering);
    CHECK(world.zombie.hit_points == zombie_hit_points);
}

static void test_death_restarts_the_room()
{
    World world;
    world.player.half_hearts = 1;
    int frames = 0;
    while(world.player.dead == 0 && frames < 3000)
    {
        world.step(Input());
        ++frames;
    }
    CHECK(world.player.half_hearts == 0);
    const Vec position = world.player.position;
    run(world, 10, pad("rb"));
    CHECK(world.player.position.x == position.x);
    CHECK(alive_shots(world) == 0);
    run(world, death_frames);
    CHECK(world.player.dead == 0);
    CHECK(world.player.half_hearts == player_half_hearts);
    CHECK(world.zombie.state == ZombieState::away);
}

int main()
{
    test_movement();
    test_last_pressed_direction_faces();
    test_player_stays_in_the_room();
    test_shooting();
    test_tapping_does_not_beat_the_fire_rate();
    test_zombie_enters_and_reaches_the_player();
    test_zombie_finds_the_player_everywhere();
    test_shots_kill_the_zombie_and_the_next_one_comes();
    test_death_restarts_the_room();
    std::printf(failures ? "%d checks failed\n" : "all tests passed\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
