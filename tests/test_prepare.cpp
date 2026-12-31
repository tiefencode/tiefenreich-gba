#include "support.h"
#include "licences.h"

// Stage 2c: starting the wave and pushing crates and barrels

static constexpr int pushing_layout = 1;           // room 02
static constexpr int barrel = 14;
static constexpr int mixed_layout = 3;             // room 04
static constexpr int crate = 2;

static int find_movable(const World& world, int from)
{
    while(from < world.layout().obstacle_count && ! world.obstacles[from].movable) ++from;
    return from;
}

static void put_obstacle(World& world, int index, int x, int y)
{
    Standing& obstacle = world.obstacles[index];
    obstacle.position = at(x, y);
    obstacle.footprint.x = x;
    obstacle.footprint.y = y;
}

// Puts the player beside an obstacle, to push it towards a side
static bool stand_beside(World& world, int index, Side side)
{
    const Rect& box = world.obstacles[index].footprint;
    const int x = box.x + box.w / 2;
    const int y = box.y + box.h / 2;
    const Vec places[] = { at(x, box.y + box.h + player_half_height), at(box.x - player_half_width, y),
                           at(x, box.y - player_half_height), at(box.x + box.w + player_half_width, y) };
    world.player.position = places[int(side)];
    return world.is_free(body_at(world.player.position, player_half_width, player_half_height));
}

static const char* key_of(Side side)
{
    constexpr const char* keys[] = { "u", "r", "d", "l" };
    return keys[int(side)];
}

static World in_room(int layout, unsigned seed = 1)
{
    World world = around(layout, seed);
    world.floor.rooms[0].cleared = false;
    world.enter(0, Side::down);
    return world;
}

static void remove_enemies(World& world)
{
    world.wave_left = 0;
    for(Enemy& enemy : world.enemies) enemy = Enemy();
}

// --- starting the wave

static void test_no_enemy_comes_until_the_player_starts_the_wave()
{
    World world = in_room(mixed_layout);
    CHECK(world.events & event_door_closes);
    for(int i = 0; i < 1000; ++i)
    {
        world.step(Input());
        CHECK(living(world) == 0);
        CHECK(world.waiting);
        for(Side side : sides) CHECK(world.door(side) == DoorState::closed);
    }
}

static void test_the_wave_comes_through_the_door_the_player_walks_up_to()
{
    constexpr Vec edges[] = { at(160, 22), at(300, 90), at(160, 158), at(20, 90) };
    for(Side side : sides)
    {
        World world = around(mixed_layout);
        world.enter(0, opposite(side));
        const Vec edge = edges[int(side)];
        const int x = side == Side::right ? -1 : side == Side::left ? 1 : 0;
        const int y = side == Side::down ? -1 : side == Side::up ? 1 : 0;
        const auto stand = [&](int away, int aside)
        {
            world.player.position = { edge.x + (away * x + aside * (x ? 0 : 1)) * unit, edge.y + (away * y + aside * (y ? 0 : 1)) * unit };
            world.step(Input());
        };
        stand(wave_reach + 1, 0);
        CHECK(! world.countdown);
        stand(wave_reach, door_half_width + 1);
        CHECK(! world.countdown);
        stand(wave_reach, door_half_width);
        CHECK(world.countdown == countdown_frames - 1);
        CHECK(world.events & event_menu);
        // Once started it goes on, wherever the player goes, also to another door
        world.player.position = at(160, 90);
        int ticks = 1;
        for(int i = 2; i < countdown_frames; ++i)
        {
            if(i == 90) world.player.position = { 320 * unit - edge.x, 180 * unit - edge.y };
            world.step(Input());
            ticks += bool(world.events & event_menu);
            CHECK(world.waiting && ! living(world) && world.door(side) == DoorState::closed);
        }
        CHECK(ticks == 3);
        world.player.position = at(160, 90);
        world.step(Input());
        CHECK(! world.waiting && ! world.countdown);
        CHECK(world.wave_side == side);
        CHECK(world.events & event_door_opens);
        world.player.half_hearts = 1000;
        CHECK(run_until(world, spawn_interval + 5, "", [&]{ return living(world) == 1; }));
        CHECK(std::abs(world.enemies[0].position.x - edge.x) + std::abs(world.enemies[0].position.y - edge.y) < 40 * unit);
    }
}

static void test_the_door_the_player_came_through_counts_after_leaving_it()
{
    World world = around(mixed_layout);
    for(Side side : { Side::right, Side::up, Side::left }) world.floor.rooms[0].next[int(side)] = -1;
    world.enter(0, Side::down);
    const Vec door = world.player.position;
    run(world, 200);
    CHECK(world.waiting);
    world.player.position = at(160, 90);
    run(world, 2);
    CHECK(world.waiting);
    world.player.position = door;
    run(world, 1);
    CHECK(world.countdown);
    run(world, countdown_frames);
    CHECK(! world.waiting);
    CHECK(world.wave_side == Side::down);
}

static void test_a_reset_room_drops_the_countdown()
{
    static Game game;
    run(game, 1, "s");
    game.world = in_room(mixed_layout);
    World& world = game.world;
    world.player.position = at(160, 90);
    run(game, 2);
    world.player.position = at(290, 90);
    run(game, 30);
    CHECK(world.countdown);
    world.reset_room();
    run(game, 2 * fade_frames + 1);
    CHECK(! world.countdown && world.waiting);
    run(game, countdown_frames + 10);
    CHECK(world.waiting);
}

static World beside_an_item_room()
{
    World world = around(mixed_layout);
    Room& behind = world.floor.rooms[world.floor.rooms[0].next[int(Side::right)]];
    for(int i = 0; i < layout_count; ++i) if(room_layouts[i].item) behind.layout = i;
    behind.locked = true;
    behind.cleared = false;
    world.enter(0, Side::left);
    world.keys = 1;
    return world;
}

static void test_a_locked_door_starts_no_wave_and_takes_no_key_during_it()
{
    World world = beside_an_item_room();
    const Room& behind = world.floor.rooms[world.floor.rooms[0].next[int(Side::right)]];
    world.keys = 0;
    world.player.position = at(292, 90);
    run(world, 30, "r");
    CHECK(world.waiting && ! world.countdown);
    CHECK(world.door(Side::right) == DoorState::locked);
    world.keys = 1;
    world.player.position = at(160, 30);
    run(world, 2);
    CHECK(world.countdown);
    world.player.position = at(292, 90);
    run(world, countdown_frames + 10, "r");
    CHECK(! world.waiting && world.combat());
    CHECK(world.door(Side::right) == DoorState::locked);
    CHECK(world.keys == 1);
    kill_all(world);
    world.player.position = at(292, 90);
    run(world, 10, "r");
    CHECK(! behind.locked);
    CHECK(! world.keys);
}

static void test_a_key_opens_the_item_room_before_the_wave()
{
    World world = beside_an_item_room();
    const int behind = world.floor.rooms[0].next[int(Side::right)];
    world.player.position = at(292, 90);
    run(world, 3, "r");
    CHECK(! world.floor.rooms[behind].locked && ! world.keys);
    CHECK(world.door(Side::right) == DoorState::open);
    CHECK(world.waiting && ! world.countdown);
    for(Side side : { Side::up, Side::down, Side::left }) CHECK(world.door(side) == DoorState::closed);
    // The countdown closes it like the others, the end of the wave opens it
    World fight = world;
    fight.player.position = at(160, 30);
    run(fight, 2);
    CHECK(fight.countdown);
    CHECK(fight.door(Side::right) == DoorState::closed);
    kill_all(fight);
    CHECK(fight.door(Side::right) == DoorState::open);
    // The item room has its own wave, and the first room still waits for the player
    CHECK(run_until(world, 200, "r", [&]{ return world.room == behind; }));
    run(world, 2 * fade_frames);
    CHECK(world.waiting && world.door(Side::left) == DoorState::closed);
    kill_all(world);
    world.enter(0, Side::right);
    CHECK(world.waiting && ! world.floor.rooms[0].cleared);
    CHECK(world.door(Side::right) == DoorState::open);
    run(world, 200);
    CHECK(world.waiting && ! world.countdown);
}

// --- pushing

static void test_crate_and_barrel_move_at_half_the_players_speed()
{
    for(int layout : { pushing_layout, mixed_layout })
    {
        World world = in_room(layout);
        remove_enemies(world);
        const int index = layout == pushing_layout ? barrel : crate;
        const Rect before = world.obstacles[index].footprint;
        CHECK(world.obstacles[index].movable);
        CHECK(stand_beside(world, index, Side::right));
        for(int i = 0; i < 40; ++i)
        {
            world.step(pad("r"));
            CHECK(! (world.events & ~unsigned(event_player_hurt)));
        }
        const int moved = world.obstacles[index].footprint.x - before.x;
        CHECK(std::abs(moved - 40 * player_speed / 2 / unit) <= 1);
        CHECK(world.obstacles[index].footprint.y == before.y);
        const int gap = world.obstacles[index].footprint.x - (world.player.position.x / unit + player_half_width);
        CHECK(gap >= 0 && gap <= 1);
        run(world, 20);
        CHECK(world.obstacles[index].footprint.x == before.x + moved);
        // Only walking straight against it counts
        run(world, 20, "ru");
        CHECK(world.obstacles[index].footprint.x == before.x + moved);
    }
}

static void test_a_slowed_player_pushes_slower()
{
    World world = in_room(pushing_layout);
    remove_enemies(world);
    world.player.slowed = slow_frames;
    const int before = world.obstacles[barrel].footprint.x;
    CHECK(stand_beside(world, barrel, Side::right));
    run(world, 60, "r");
    CHECK(std::abs(world.obstacles[barrel].footprint.x - before - 60 * player_speed * slow_percent / 100 / 2 / unit) <= 1);
}

static void test_everything_movable_has_room_around_it()
{
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        const RoomLayout& room = room_layouts[layout];
        for(int i = 0; i < room.obstacle_count; ++i)
        {
            const Obstacle& one = room.obstacles[i];
            if(one.look != Look::crate && one.look != Look::barrel) continue;
            const Rect& box = one.footprint;
            const Rect wide = { box.x - 16, box.y - 12, box.w + 32, box.h + 24 };
            bool free = wide.x >= playfield.x && wide.x + wide.w <= playfield.x + playfield.w &&
                        wide.y >= playfield.y && wide.y + wide.h <= playfield.y + playfield.h;
            for(int j = 0; j < room.obstacle_count; ++j)
            {
                const Rect& other = room.obstacles[j].footprint;
                free = free && (j == i || wide.x >= other.x + other.w || other.x >= wide.x + wide.w ||
                                wide.y >= other.y + other.h || other.y >= wide.y + wide.h);
            }
            for(const Rect& door : { Rect{ 151, 22, 18, 14 }, Rect{ 151, 144, 18, 14 }, Rect{ 20, 81, 14, 18 }, Rect{ 286, 81, 14, 18 } })
            {
                free = free && ! overlaps(wide, door);
            }
            // The item lies in the middle
            free = free && ! (room.item && overlaps(wide, { 154, 87, 12, 14 }));
            if(! free) std::printf("layout %d: no room around %d %d\n", layout, box.x, box.y);
            CHECK(free);
        }
    }
}

static void test_walls_and_obstacles_stop_a_crate_but_nothing_else_does()
{
    World world = in_room(pushing_layout);
    remove_enemies(world);
    put_obstacle(world, barrel, 116, 22);
    CHECK(stand_beside(world, barrel, Side::left));
    run(world, 400, "l");
    CHECK(world.obstacles[barrel].footprint.x == playfield.x);
    // Two in a row: the crates of room 03
    world = in_room(2);
    remove_enemies(world);
    CHECK(stand_beside(world, 4, Side::right));
    run(world, 200, "r");
    CHECK(world.obstacles[4].footprint.x == 248 - 18);
    CHECK(world.obstacles[3].footprint.x == 248);
    // Over a staff
    world = in_room(pushing_layout);
    remove_enemies(world);
    world.staffs[0] = { true, at(140, 28), staff_half_hearts, 0, 0, 0 };
    CHECK(stand_beside(world, barrel, Side::right));
    run(world, 100, "r");
    CHECK(world.obstacles[barrel].footprint.x > 130);
}

static void test_fixed_obstacles_do_not_move()
{
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        for(int i = 0; i < room_layouts[layout].obstacle_count; ++i)
        {
            const Obstacle& plan = room_layouts[layout].obstacles[i];
            const bool movable = plan.look == Look::crate || plan.look == Look::barrel;
            for(Side side : sides)
            {
                World world = in_room(layout);
                CHECK(world.obstacles[i].movable == movable);
                if(movable || ! stand_beside(world, i, side)) continue;
                run(world, 10, key_of(side));
                CHECK(world.obstacles[i].footprint.x == plan.footprint.x && world.obstacles[i].footprint.y == plan.footprint.y);
            }
        }
    }
}

static void test_the_player_breaks_nothing()
{
    World world = in_room(pushing_layout);
    remove_enemies(world);
    CHECK(stand_beside(world, barrel, Side::left));
    run(world, 1000, "l");
    CHECK(! world.obstacles[barrel].broken);
}

static void test_a_crate_moved_during_the_wave_breaks_at_an_enemys_touch()
{
    for(bool during : { false, true })
    {
        World world = in_room(pushing_layout);
        start_wave(world);
        run(world, 40);
        remove_enemies(world);
        world.player.half_hearts = 1000;
        if(during)
        {
            CHECK(stand_beside(world, barrel, Side::right));
            run(world, 20, "r");
            CHECK(world.obstacles[barrel].loose);
        }
        // Hemmed in between the wall and the barrel's right side, it touches the barrel at once
        const Rect box = world.obstacles[barrel].footprint;
        put_zombie(world, at(box.x + box.w + enemy_walk_half_width, box.y + box.h / 2));
        world.player.position = at(box.x - player_half_width - 1, box.y + box.h / 2);
        world.step(Input());
        CHECK(world.obstacles[barrel].broken == during);
        CHECK(bool(world.events & event_obstacle_breaks) == during);
        if(! during)
        {
            run(world, 600);
            CHECK(! world.obstacles[barrel].broken);
            CHECK(world.player.half_hearts < 1000);
            continue;
        }
        CHECK(world.obstacles[barrel].breaking > 0);
        CHECK(world.is_free(body_at(at(box.x + 8, box.y + 6), 2, 2)));
        int sounds = 0;
        for(int i = 0; i < 2 * breaking_frames; ++i)
        {
            world.step(Input());
            sounds += (world.events & event_obstacle_breaks) != 0;
        }
        CHECK(! sounds);
        CHECK(! world.obstacles[barrel].breaking);
    }
}

static void test_an_enemy_breaks_the_crate_in_front_of_its_door()
{
    World world = in_room(pushing_layout);
    put_obstacle(world, barrel, 152, 22);
    start_wave(world);
    world.player.position = at(160, 90);
    world.player.half_hearts = 1000;
    CHECK(! world.obstacles[barrel].broken);
    CHECK(run_until(world, 100, "", [&]{ return world.obstacles[barrel].broken; }));
    CHECK(run_until(world, 600, "", [&]{ return world.player.half_hearts < 1000; }));
}

static void test_nobody_is_safe_behind_crates()
{
    // Boxed in at the upper left corner of an empty room, but for the crates
    World world = in_room(pushing_layout);
    int next = 0;
    for(int i = 0; i < world.layout().obstacle_count; ++i)
    {
        if(! world.obstacles[i].movable) continue;
        constexpr Vec box[] = { { 142, 78 }, { 160, 78 }, { 142, 102 }, { 160, 102 }, { 134, 90 }, { 176, 90 } };
        put_obstacle(world, i, box[next].x, box[next].y);
        ++next;
    }
    CHECK(next == 6);
    start_wave(world);
    world.player.position = at(163, 95);
    world.player.half_hearts = 1000;
    CHECK(world.is_free(body_at(world.player.position, player_half_width, player_half_height)));
    CHECK(run_until(world, 1200, "", [&]{ return world.player.half_hearts < 1000; }));
    int broken = 0;
    for(const Standing& obstacle : world.obstacles) broken += obstacle.broken;
    CHECK(broken >= 1);
}

static void test_a_gap_beside_a_moved_crate_is_not_safe()
{
    // Between the crate and the wall fits the player, but no enemy
    World world = in_room(mixed_layout);
    put_obstacle(world, crate, 52, 30);
    start_wave(world, Side::right);
    run(world, 40);
    remove_enemies(world);
    world.player.position = at(61, 25);
    world.player.half_hearts = 1000;
    CHECK(world.is_free(body_at(world.player.position, player_half_width, player_half_height)));
    put_zombie(world, at(160, 90));
    CHECK(run_until(world, 1500, "", [&]{ return world.player.half_hearts < 1000; }));
    CHECK(world.obstacles[crate].broken);
}

static void test_a_staff_under_a_crate_is_not_safe()
{
    World world = in_room(mixed_layout);
    put_obstacle(world, crate, 90, 80);
    world.staffs[0] = { true, at(99, 86), staff_half_hearts, 0, 0, 0 };
    start_wave(world, Side::right);
    run(world, 40);
    remove_enemies(world);
    world.player.position = at(290, 150);
    put_zombie(world, at(130, 86)).hit_points = 100000;
    CHECK(run_until(world, 1500, "", [&]{ return world.staffs[0].half_hearts < staff_half_hearts; }));
    CHECK(world.obstacles[crate].broken);
}

static void test_enemies_reach_whoever_stands_where_a_crate_stood()
{
    int tried = 0;
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        for(int i = 0; i < room_layouts[layout].obstacle_count; ++i)
        {
            World world = in_room(layout);
            if(! world.obstacles[i].movable) continue;
            const Rect box = world.obstacles[i].footprint;
            start_wave(world);
            run(world, 40);
            remove_enemies(world);
            // Taken away during the wave, so it still stands in the plan
            put_obstacle(world, i, -1000, -1000);
            world.obstacles[i].broken = true;
            world.player.position = at(box.x + box.w / 2, box.y + box.h / 2);
            world.player.half_hearts = 1000;
            put_zombie(world, at(160, 30));
            const bool caught = run_until(world, 2000, "", [&]{ return world.player.half_hearts < 1000; });
            if(! caught) std::printf("layout %d, crate %d\n", layout, i);
            CHECK(caught);
            ++tried;
        }
    }
    CHECK(tried > 25);
}

static void test_a_burst_ends_when_the_player_dies()
{
    World world = in_room(pushing_layout);
    world.obstacles[barrel].broken = true;
    world.obstacles[barrel].breaking = breaking_frames;
    world.player.half_hearts = 0;
    world.player.dead = 1;
    run(world, breaking_frames);
    CHECK(world.player.dead);
    CHECK(! world.obstacles[barrel].breaking);
}

static void test_the_first_enemy_waits_for_the_plan()
{
    World world = in_room(pushing_layout);
    CHECK(stand_beside(world, barrel, Side::right));
    run(world, 10, "r");
    start_wave(world);
    world.player.half_hearts = 1000;
    int frames = 0;
    while(! living(world) && frames < 200) { world.step(Input()); ++frames; }
    CHECK(frames >= spawn_interval - 2 && frames <= spawn_interval + 5);
}

static void test_entering_a_room_puts_everything_back()
{
    World world = in_room(pushing_layout);
    CHECK(stand_beside(world, barrel, Side::right));
    run(world, 40, "r");
    world.obstacles[find_movable(world, 0)].broken = true;
    world.enter(1, Side::down);
    world.enter(0, Side::up);
    for(int i = 0; i < world.layout().obstacle_count; ++i)
    {
        const Rect& first = world.layout().obstacles[i].footprint;
        const Rect& now = world.obstacles[i].footprint;
        CHECK(first.x == now.x && first.y == now.y && first.w == now.w && first.h == now.h);
        CHECK(! world.obstacles[i].broken);
    }
}

static void test_enemies_reach_the_player_whatever_was_pushed()
{
    Random random(7);
    int detours = 0;
    int walled = 0;
    int narrow = 0;
    for(int round = 0; round < 1400; ++round)
    {
        World world = in_room(round % boss_layout, unsigned(round + 1));
        // In some rounds of room 01 the player ends up in a box of four crates
        const bool boxed = round % (4 * boss_layout) == 0;
        for(int i = 0, next = 0; boxed && next < 4; ++i)
        {
            constexpr Vec box[] = { { 151, 72 }, { 151, 96 }, { 132, 84 }, { 170, 84 } };
            if(! world.obstacles[i].movable) continue;
            put_obstacle(world, i, box[next].x, box[next].y);
            ++next;
        }
        // Some rounds push during the wave, too
        for(int phase = 0; phase < 2; ++phase)
        {
            for(int push = 0; push < (boxed ? 0 : phase ? round % 3 : 12); ++push)
            {
                const int index = find_movable(world, random.draw(world.layout().obstacle_count));
                if(index >= world.layout().obstacle_count) continue;
                const Side side = Side(random.draw(4));
                if(! stand_beside(world, index, side)) continue;
                const bool waited = world.waiting;
                world.waiting = false;
                const int left = world.wave_left;
                world.wave_left = 0;
                run(world, 10 + random.draw(120), key_of(side));
                world.waiting = waited;
                world.wave_left = left;
            }
            if(! phase)
            {
                start_wave(world);
                world.player.position = at(160, 90);
                run(world, 36);
                remove_enemies(world);
            }
        }
        // Whoever a real enemy could reach without breaking anything
        const Vec door = at(160, 28);
        if(! world.is_free(body_at(door, enemy_walk_half_width, enemy_walk_half_height))) continue;
        Vec goal = boxed ? at(160, 90) : at(26 + random.draw(268), 25 + random.draw(130));
        while(! world.is_free(body_at(goal, player_half_width, player_half_height)))
        {
            goal = at(26 + random.draw(268), 25 + random.draw(130));
        }
        // In a gap between things that never moved the player is safe, as in ROOM-6
        World bare = world;
        for(int i = 0; i < bare.layout().obstacle_count; ++i)
        {
            const Rect& first = bare.layout().obstacles[i].footprint;
            const Rect& now = bare.obstacles[i].footprint;
            if(first.x != now.x || first.y != now.y) put_obstacle(bare, i, -1000, -1000);
        }
        bool safe = true;
        const int bare_count = find_walkable(bare, door, enemy_walk_half_width, enemy_walk_half_height);
        for(int i = 0; i < bare_count; ++i)
        {
            safe = safe && (std::abs(walkable[i] % grid_wide * 2 - goal.x / unit) > 11 || std::abs(walkable[i] / grid_wide * 2 - goal.y / unit) > 6);
        }
        if(safe) continue;
        narrow += ! world.is_free(body_at(goal, enemy_walk_half_width, enemy_walk_half_height));
        const int count = find_walkable(world, door, enemy_walk_half_width, enemy_walk_half_height);
        bool reachable = false;
        for(int i = 0; i < count; ++i)
        {
            reachable |= std::abs(walkable[i] % grid_wide * 2 - goal.x / unit) <= 2 && std::abs(walkable[i] / grid_wide * 2 - goal.y / unit) <= 2;
        }
        int planned = 0;
        for(const Standing& obstacle : world.obstacles) planned += obstacle.broken;
        world.player = Player();
        world.player.half_hearts = 1000;
        world.player.position = goal;
        put_zombie(world, door);
        const bool caught = run_until(world, 2500, "", [&]{ return world.player.half_hearts < 1000; });
        if(! caught) std::printf("round %d, layout %d: %d %d not reached, enemy at %d %d\n", round, round % boss_layout, goal.x / unit, goal.y / unit,
                                 world.enemies[0].position.x / unit, world.enemies[0].position.y / unit);
        CHECK(caught);
        int broken = -planned;
        bool loose = false;
        for(const Standing& obstacle : world.obstacles) { broken += obstacle.broken; loose |= obstacle.loose; }
        walled += ! reachable;
        detours += reachable && ! loose && ! broken;
        // With a way left, what stood there when the wave started stays whole
        if(reachable && ! loose && broken) std::printf("round %d, layout %d: broke %d with a way left\n", round, round % boss_layout, broken);
        CHECK(! (reachable && ! loose && broken));
    }
    CHECK(detours > 100);
    CHECK(walled > 0);
    CHECK(narrow > 50);
}

static void test_nothing_breaks_in_a_room_left_as_it_is()
{
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        World world = in_room(layout);
        start_wave(world, Side(layout % 4));
        world.player.position = at(160, 90);
        for(int i = 0; i < 1500; ++i)
        {
            world.player.half_hearts = 1000;
            world.step(Input());
            CHECK(! (world.events & event_obstacle_breaks));
        }
    }
}

// --- resetting the room

static void confirm(Game& game, int downs)
{
    for(int i = 0; i < downs; ++i) { run(game, 1); run(game, 1, "d"); }
    run(game, 1);
    run(game, 1, "a");
}

static void choose(Game& game, int choice, int debug = 0)
{
    run(game, 1);
    run(game, 1, "s");
    confirm(game, choice - game.choice);
    if(choice == choice_debug) confirm(game, debug);
    CHECK(game.screen == Screen::playing);
    run(game, 2 * fade_frames + 1);
}

static void reset(Game& game)
{
    choose(game, choice_reset);
}

static void test_the_pause_resets_the_room_and_the_player()
{
    static Game game;
    run(game, 1, "s");
    game.world = in_room(pushing_layout);
    World& world = game.world;
    const Vec entry = world.player.position;
    world.player.half_hearts = 3;
    world.keys = 2;
    const Rect before = world.obstacles[barrel].footprint;
    CHECK(stand_beside(world, barrel, Side::right));
    run(game, 10, "r");
    world.obstacles[find_movable(world, 0)].broken = true;
    start_wave(world);
    run(game, 60);
    CHECK(living(world));
    world.player.half_hearts = 3;
    world.player.position = at(160, 90);
    reset(game);
    CHECK(world.room == 0);
    CHECK(world.waiting && ! living(world));
    CHECK(world.player.position.x == entry.x && world.player.position.y == entry.y);
    CHECK(world.obstacles[barrel].footprint.x == before.x);
    for(const Standing& obstacle : world.obstacles) CHECK(! obstacle.broken);
    CHECK(world.keys == 2);
    CHECK(world.player.half_hearts <= 3);
    // The door behind counts again only after leaving it
    run(game, 100);
    CHECK(world.waiting);
    start_wave(world, Side::down);
    CHECK(! world.waiting);
    // Cleared, the room stays so, and what lies there stays
    kill_all(world);
    world.floor.rooms[0].loot[0] = { PickupKind::crystal, Item(), at(100, 90) };
    world.player.position = at(160, 90);
    reset(game);
    CHECK(! world.combat() && world.floor.rooms[0].cleared);
    CHECK(world.floor.rooms[0].loot[0].kind == PickupKind::crystal);
    CHECK(world.player.position.y == entry.y);
}

static void test_a_reset_boss_fight_starts_anew()
{
    static Game game;
    run(game, 1, "s");
    game.world = around(boss_layout);
    World& world = game.world;
    world.enter(0, Side::left);
    const Vec entry = world.player.position;
    world.boss.hit_points = 10;
    world.items = bit(Item::feather);
    world.player.position = at(60, 140);
    reset(game);
    CHECK(world.boss.state == BossState::fighting && world.boss.hit_points == hit_points_of(BossKind::slime));
    CHECK(world.player.position.x == entry.x && world.player.position.y == entry.y);
    CHECK(world.items == bit(Item::feather));
}

static void test_a_reset_first_room_puts_the_player_into_its_middle()
{
    static Game game;
    run(game, 1, "s");
    const Vec first = game.world.player.position;
    const Floor floor = game.world.floor;
    run(game, 30, "d");
    CHECK(game.world.player.position.y != first.y);
    for(int i = 0; i < 2; ++i)
    {
        game.world.player.position = at(160, 60);
        reset(game);
        CHECK(game.world.player.position.x == first.x && game.world.player.position.y == first.y);
    }
    CHECK(game.world.room == start_room && ! std::memcmp(&floor.rooms[1], &game.world.floor.rooms[1], sizeof(Room)));
}

// --- debug menu

static void test_the_debug_menu_leads_to_the_boss()
{
    // From the well, too, where a run starts
    for(bool well : { true, false })
    {
        static Game game;
        game = Game();
        run(game, 1, "s");
        if(! well) game.world.start(3);
        run(game, fade_frames);
        CHECK(game.world.in_well == well);
        choose(game, choice_debug, 0);
        const World& world = game.world;
        CHECK(! world.in_well && world.layout().item == false && world.floor.rooms[world.room].layout == boss_layout);
        CHECK(world.boss.state == BossState::fighting);
        int doors = 0;
        for(Side side : sides)
        {
            if(world.floor.rooms[world.room].next[int(side)] < 0) continue;
            ++doors;
            const Vec& place = world.player.position;
            CHECK(side == Side::left ? place.x < at(60, 0).x : side == Side::right ? place.x > at(260, 0).x :
                  side == Side::up ? place.y < at(0, 60).y : place.y > at(0, 120).y);
        }
        CHECK(doors == 1);
    }
}

static void test_the_debug_menu_kills_all_enemies()
{
    static Game game;
    run(game, 1, "s");
    run(game, fade_frames);
    // The well has none and is not cleared by it
    choose(game, choice_debug, 1);
    CHECK(game.world.in_well && ! game.world.floor.rooms[start_room].cleared);
    // Before the wave, during it with a blue enemy, and the boss with a slimelet
    for(int i = 0; i < 3; ++i)
    {
        game.world = i == 2 ? around(boss_layout) : in_room(pushing_layout);
        World& world = game.world;
        if(i == 1)
        {
            start_wave(world);
            run(world, 60);
            put_enemy(world, EnemyKind::zombie, at(160, 40), EnemyColour::blue);
            CHECK(world.wave_left);
        }
        if(i == 2)
        {
            world.enter(0, Side::left);
            put_enemy(world, EnemyKind::slimelet, at(160, 40));
        }
        CHECK(world.combat());
        choose(game, choice_debug, 1);
        CHECK(! world.combat() && world.floor.rooms[0].cleared);
        run(game, 200);
        CHECK(! living(world) && world.boss.state == BossState::none);
    }
}

static void test_the_debug_menu_makes_invincible()
{
    static Game game;
    run(game, 1, "s");
    run(game, fade_frames);
    for(bool on : { true, false })
    {
        run(game, 1);
        run(game, 1, "s");
        confirm(game, choice_debug - game.choice);
        confirm(game, choice_invincible - choice_boss);
        CHECK(game.screen == Screen::paused && game.choice == choice_invincible && game.world.invincible == on);
        run(game, 1);
        run(game, 1, "s");
        game.world.start(1);
        run(game, 1);
        const int before = game.world.player.half_hearts;
        put_zombie(game.world, game.world.player.position);
        run(game, 2);
        CHECK((game.world.player.half_hearts == before) == on);
    }
}

static void test_the_debug_menu_leads_to_every_floor()
{
    static Game game;
    run(game, 1, "s");
    run(game, fade_frames);
    World& world = game.world;
    // Often enough to run out of items if those left behind counted as found
    for(int i = 0; i < 20 * level_count; ++i)
    {
        world.items = i % 2 ? every_item : bit(Item::feather);
        world.keys = 2;
        world.player.half_hearts = 3;
        world.staffs_owned = 2;
        world.floor.rooms[start_room].cleared = true;
        const Items items = world.items;
        const int level = i % level_count;
        const int before = world.level;
        run(game, 1);
        run(game, 1, "s");
        confirm(game, choice_debug - game.choice);
        CHECK(game.chosen_level == before);
        for(int j = 0; j < 3; ++j) { run(game, 1); run(game, 1, "d"); }
        // Both ways lead around the ends
        const bool right = i % 3;
        const int steps = (right ? level - before + level_count : before - level + level_count) % level_count;
        for(int j = 0; j < steps; ++j) { run(game, 1); run(game, 3, right ? "r" : "l"); }
        CHECK(game.choice == choice_floor && game.chosen_level == level);
        confirm(game, 0);
        CHECK(game.screen == Screen::playing);
        run(game, 2 * fade_frames + 1);
        CHECK(! world.in_well && world.level == level && world.room == start_room);
        CHECK(world.waiting && ! world.floor.rooms[start_room].cleared);
        CHECK(world.player.position.x == at(160, 98).x && world.player.position.y == at(160, 98).y);
        CHECK(world.items == items && world.keys == 2 && world.player.half_hearts == 3 && world.staffs_owned == 2);
    }
}

static void open_items(Game& game)
{
    run(game, 1);
    run(game, 1, "s");
    confirm(game, choice_debug - game.choice);
    for(int i = 0; i < 4; ++i) { run(game, 1); run(game, 1, "d"); }
    CHECK(game.choice == choice_item);
}

static int items_lying(const World& world, const Find& find)
{
    int count = 0;
    for(const Pickup& pickup : world.floor.rooms[world.room].loot) count += pickup.kind == find.kind && pickup.item == find.item;
    return count;
}

static void test_the_debug_menu_lays_down_every_item()
{
    static Game game;
    run(game, 1, "s");
    run(game, fade_frames);
    World& world = game.world;
    // Not in the well
    open_items(game);
    confirm(game, 0);
    CHECK(world.in_well && ! items_lying(world, finds_by_name[0]));
    world = in_room(pushing_layout);
    world.floor.rooms[0].loot[0] = { PickupKind::crystal, Item(), at(60, 60) };
    unsigned long long seen = 0;
    for(int i = 0; i < find_count; ++i)
    {
        // The choice stays from one time to the next
        open_items(game);
        CHECK(game.chosen_item == i);
        const Find& item = finds_by_name[i];
        confirm(game, 0);
        CHECK(game.screen == Screen::playing && items_lying(world, item) == 1);
        const int place = item.kind == PickupKind::item ? int(item.item) : item_count + int(item.kind) - int(PickupKind::speed_book);
        seen |= 1ull << place;
        world.carried = PickupKind::none;
        for(const Pickup& pickup : world.floor.rooms[0].loot)
        {
            if(pickup.kind != item.kind || pickup.item != item.item) continue;
            const int x = pickup.position.x / unit - 160;
            const int y = pickup.position.y / unit - 90;
            CHECK(x * x + y * y < 40 * 40 && world.is_free(body_at(pickup.position, 2, 2)));
            // It is taken up like any other, here every fourth one, so the room gets full
            if(i % 4 == 0) world.player.position = pickup.position;
        }
        run(game, 2);
        const bool taken = is_use(item.kind) ? world.carried == item.kind : (world.items & bit(item.item)) != 0;
        CHECK(taken == (i % 4 == 0));
        world.player.position = at(30, 90);
        open_items(game);
        run(game, 1);
        run(game, 2, "r");
        run(game, 1);
        run(game, 1, "s");
    }
    CHECK(seen == (1ull << find_count) - 1);
    CHECK(game.chosen_item == 0);
    open_items(game);
    run(game, 1);
    run(game, 1, "l");
    CHECK(game.chosen_item == find_count - 1);
}

static void test_a_room_full_of_loot_still_leaves_its_reward()
{
    for(unsigned seed = 1; seed <= 20; ++seed)
    {
        World world = in_room(pushing_layout, seed);
        // What a locked chest holds, and a new item in place of the one before
        for(int i = 0; i < max_loot - 1; ++i) world.floor.rooms[0].loot[i] = { PickupKind::crystal, Item(), at(60 + 20 * i, 60) };
        for(int i = 0; i < 4; ++i) world.lay_down(finds_by_name[i]);
        for(int i = 0; i < 4; ++i) CHECK(items_lying(world, finds_by_name[i]) == (i == 3));
        for(int i = 0; i < max_loot - 1; ++i) CHECK(world.floor.rooms[0].loot[i].kind == PickupKind::crystal);
        world.kill_all();
        CHECK(world.floor.rooms[0].cleared);
    }
}

static void test_a_one_use_item_laid_down_leaves_the_item()
{
    World world = in_room(pushing_layout);
    world.lay_down({ PickupKind::item, Item::feather });
    world.lay_down({ PickupKind::glass_ball });
    CHECK(items_lying(world, { PickupKind::item, Item::feather }) == 1 && items_lying(world, { PickupKind::glass_ball }) == 1);
}

static void test_the_debug_menu_leads_back_to_the_pause()
{
    static Game game;
    run(game, 1, "s");
    run(game, fade_frames);
    // The pause goes round past its entry
    choose(game, choice_debug + 1);
    CHECK(game.world.in_well);
    run(game, 1);
    run(game, 1, "s");
    run(game, 1);
    run(game, 1, "u");
    CHECK(game.choice == choice_debug);
    // Its last entry leads back, reached downwards, upwards past the first, and by B from anywhere
    confirm(game, 0);
    CHECK(game.choice == choice_boss);
    // Left and right count only at the floor
    run(game, 1);
    run(game, 1, "r");
    CHECK(game.choice == choice_boss && game.chosen_level == game.world.level);
    confirm(game, choice_back - choice_boss);
    CHECK(game.screen == Screen::paused && game.choice == choice_debug);
    confirm(game, 0);
    run(game, 1);
    run(game, 1, "u");
    CHECK(game.choice == choice_back);
    run(game, 1);
    run(game, 1, "d");
    CHECK(game.choice == choice_boss);
    run(game, 1);
    run(game, 1, "b");
    CHECK(game.screen == Screen::paused && game.choice == choice_debug);
    // There B goes on with the game
    run(game, 1);
    run(game, 1, "b");
    CHECK(game.screen == Screen::playing);
    run(game, 1);
    run(game, 1, "s");
    run(game, 1);
    run(game, 1, "u");
    // Start goes on with the game from here, too
    confirm(game, 0);
    run(game, 1);
    run(game, 1, "s");
    CHECK(game.screen == Screen::playing && game.world.in_well);
}

static void test_without_the_debug_menu_the_pause_ends_with_the_licences()
{
    static Game game;
    game.debug_menu = false;
    run(game, 1, "s");
    run(game, fade_frames);
    run(game, 1);
    run(game, 1, "s");
    run(game, 1);
    run(game, 1, "u");
    CHECK(game.choice == choice_licences);
    run(game, 1);
    run(game, 1, "d");
    CHECK(game.choice == choice_reset);
}

static void test_the_licences_are_leafed_through()
{
    static Game game;
    run(game, 1, "s");
    run(game, fade_frames);
    run(game, 1, "s");
    game.choice = choice_licences;
    for(const char* back : { "a", "b", "s" })
    {
        confirm(game, 0);
        CHECK(game.licence_page == 0);
        run(game, 1);
        run(game, 1, "l");
        CHECK(game.licence_page == 0);
        for(int page = 1; page < licence_page_count + 2; ++page)
        {
            run(game, 1);
            run(game, 1, page % 2 ? "r" : "d");
            CHECK(game.licence_page == std::min(page, licence_page_count - 1));
        }
        run(game, 1);
        run(game, 1, "u");
        CHECK(game.licence_page == licence_page_count - 2);
        run(game, 1);
        run(game, 1, back);
        CHECK(game.licence_page < 0 && game.screen == Screen::paused && game.choice == choice_licences);
    }
}

int main()
{
    test_without_the_debug_menu_the_pause_ends_with_the_licences();
    test_the_licences_are_leafed_through();
    test_the_debug_menu_leads_to_the_boss();
    test_the_debug_menu_kills_all_enemies();
    test_the_debug_menu_makes_invincible();
    test_the_debug_menu_leads_to_every_floor();
    test_a_one_use_item_laid_down_leaves_the_item();
    test_the_debug_menu_leads_back_to_the_pause();
    test_the_debug_menu_lays_down_every_item();
    test_a_room_full_of_loot_still_leaves_its_reward();
    test_the_pause_resets_the_room_and_the_player();
    test_a_reset_first_room_puts_the_player_into_its_middle();
    test_no_enemy_comes_until_the_player_starts_the_wave();
    test_the_wave_comes_through_the_door_the_player_walks_up_to();
    test_the_door_the_player_came_through_counts_after_leaving_it();
    test_a_reset_room_drops_the_countdown();
    test_a_locked_door_starts_no_wave_and_takes_no_key_during_it();
    test_a_key_opens_the_item_room_before_the_wave();
    test_crate_and_barrel_move_at_half_the_players_speed();
    test_a_slowed_player_pushes_slower();
    test_everything_movable_has_room_around_it();
    test_walls_and_obstacles_stop_a_crate_but_nothing_else_does();
    test_fixed_obstacles_do_not_move();
    test_the_player_breaks_nothing();
    test_a_crate_moved_during_the_wave_breaks_at_an_enemys_touch();
    test_an_enemy_breaks_the_crate_in_front_of_its_door();
    test_nobody_is_safe_behind_crates();
    test_a_gap_beside_a_moved_crate_is_not_safe();
    test_a_staff_under_a_crate_is_not_safe();
    test_enemies_reach_whoever_stands_where_a_crate_stood();
    test_a_burst_ends_when_the_player_dies();
    test_a_reset_boss_fight_starts_anew();
    test_the_first_enemy_waits_for_the_plan();
    test_entering_a_room_puts_everything_back();
    test_enemies_reach_the_player_whatever_was_pushed();
    test_nothing_breaks_in_a_room_left_as_it_is();
    return report();
}
