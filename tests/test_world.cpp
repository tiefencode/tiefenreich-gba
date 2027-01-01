#include "support.h"

// --- walking and shooting

static void test_player_walks_and_keeps_the_facing_while_its_direction_is_held()
{
    World world = arena();
    const Vec start = world.player.position;
    run(world, 10, "r");
    CHECK(world.player.position.x - start.x == 10 * player_speed);
    CHECK(world.player.facing == Side::right);
    run(world, 2, "ru");
    CHECK(world.player.facing == Side::right);
    run(world, 2, "u");
    CHECK(world.player.facing == Side::up);
    run(world, 2, "ru");
    CHECK(world.player.facing == Side::up);
    run(world, 2, "r");
    CHECK(world.player.facing == Side::right);
    const Vec before = world.player.position;
    run(world, 10, "lr");
    CHECK(world.player.position.x == before.x);
}

static void test_a_diagonal_walk_moves_both_axes_in_the_same_frames()
{
    for(const char* keys : { "ru", "rd", "lu", "ld" })
    {
        World world = arena();
        world.player.position = { 160 * unit + 77, 90 * unit + 130 };
        world.step(pad(keys));
        for(int i = 0; i < 20; ++i)
        {
            const Vec before = world.player.position;
            world.step(pad(keys));
            const Vec after = world.player.position;
            CHECK((before.x / unit != after.x / unit) == (before.y / unit != after.y / unit));
        }
    }
}

static void test_a_diagonal_walk_along_a_wall_is_as_fast_beside_as_below_it()
{
    const auto way = [](const Vec& from, bool upright)
    {
        World world = arena();
        world.player.position = from;
        run(world, 10, "rd");
        const Vec start = world.player.position;
        run(world, 20, "rd");
        return upright ? world.player.position.y - start.y : world.player.position.x - start.x;
    };
    const int beside = way({ (playfield.x + playfield.w - player_half_width) * unit + 77, 40 * unit + 130 }, true);
    const int below = way({ 60 * unit + 77, (playfield.y + playfield.h - player_half_height) * unit + 130 }, false);
    CHECK(below > 0);
    CHECK(std::abs(beside - below) < unit);
}

static void test_the_player_glides_around_a_corner_it_hardly_touches()
{
    for(int aside : { -door_half_width, -door_half_width / 2, door_half_width / 2, door_half_width, -door_half_width - 1, door_half_width + 1 })
    {
        World world = around(start_layout);
        world.enter(0, Side::down);
        world.floor.rooms[0].cleared = true;
        world.player.position = at(160 + aside, 40);
        const bool through = run_until(world, 60, "u", [&]{ return world.room != 0 || world.fade(); });
        CHECK(through == (std::abs(aside) <= door_half_width));
    }
}

static void test_a_hit_throws_the_player_back()
{
    constexpr int thrown = player_knockback_frames * player_knockback_speed;
    World world = arena();
    put_zombie(world, { world.player.position.x + 10 * unit, world.player.position.y });
    CHECK(run_until(world, 60, "", [&]{ return world.player.hurt > 0; }));
    const Vec touched = world.player.position;
    // Holding against it changes nothing
    run(world, player_knockback_frames, "r");
    CHECK(std::abs(touched.x - thrown - world.player.position.x) < unit);
    CHECK(std::abs(touched.y - world.player.position.y) < unit);
    const int back = world.player.position.x;
    run(world, 1, "r");
    CHECK(world.player.position.x == back + player_speed);

    // A shot throws the way it flies, a wall holds
    World other = arena();
    other.player.position = at(playfield.x + playfield.w - player_half_width - 3, 90);
    EnemyShot& shot = other.enemy_shots[0];
    shot = EnemyShot();
    shot.alive = true;
    shot.position = { other.player.position.x - 14 * unit, other.player.position.y };
    shot.velocity = { mage_shot_speed, 0 };
    shot.left = shot.duration = 60;
    const int before = other.player.position.x;
    CHECK(run_until(other, 60, "", [&]{ return other.player.hurt > 0; }));
    run(other, player_knockback_frames);
    CHECK(other.player.position.x > before);
    CHECK(other.is_free(body_at(other.player.position, player_half_width, player_half_height)));
}

static void test_a_room_entered_anew_ends_the_throw()
{
    World world = arena();
    world.enter(0, Side::left);
    const Vec arrival = world.player.position;
    world.boss = Boss();
    world.player.position = at(100, 90);
    put_zombie(world, { world.player.position.x + 10 * unit, world.player.position.y });
    CHECK(run_until(world, 60, "", [&]{ return world.player.hurt > 0; }));
    world.reset_room();
    run(world, 3 * fade_frames);
    CHECK(world.player.position.x == arrival.x && world.player.position.y == arrival.y);
}

static void test_the_walk_starts_with_its_first_step_and_follows_the_speed()
{
    World world = arena();
    run(world, 7);
    CHECK(world.player.walked == 0);
    run(world, 10, "r");
    CHECK(world.player.walked == 10 * unit);
    run(world, 1);
    CHECK(world.player.walked == 0);
    // Twice as fast, the legs move by the root of it, as in the original
    world.stats.speed = 2 * player_speed;
    run(world, 10, "r");
    CHECK(world.player.walked > 14 * unit && world.player.walked < 15 * unit);
}

static void test_player_stays_inside_every_room()
{
    for(int layout = 0; layout < layout_count; ++layout)
    {
        for(const char* keys : { "l", "r", "u", "d", "lu", "ru", "ld", "rd" })
        {
            World world = around(layout);
            world.enter(0, Side::left);
            world.player.half_hearts = 1000;
            for(int i = 0; i < 300 && world.room == 0; ++i)
            {
                world.step(pad(keys));
                CHECK(world.fade() || world.is_free(body_at(world.player.position, player_half_width, player_half_height)));
            }
        }
    }
}

static void test_holding_shoot_fixes_the_direction_and_keeps_the_rate()
{
    World world = arena();
    run(world, 1, "r");
    run(world, 1, "rb");
    CHECK(alive(world.shots) == 1);
    CHECK(world.events & event_shot);
    run(world, fire_interval - 2, "ub");
    CHECK(world.player.facing == Side::right);
    CHECK(alive(world.shots) == 1);
    run(world, 2, "b");
    CHECK(alive(world.shots) == 2);
    run(world, 200);
    CHECK(alive(world.shots) == 0);
}

static void test_shots_fly_along_a_wall_the_player_stands_at()
{
    World world = arena();
    run(world, 200, "u");
    run(world, 1, "r");
    run(world, 1, "rb");
    run(world, 10);
    CHECK(alive(world.shots) == 1);
}

// --- rooms and doors

static void test_walking_through_a_door_leads_to_the_next_room()
{
    World world = around(start_layout);
    world.enter(0, Side::down);
    world.floor.rooms[0].cleared = true;
    world.player.position = at(160, 30);
    bool black = false;
    for(int i = 0; i < 80 && world.room == 0; ++i) { world.step(pad("u")); }
    CHECK(world.room == world.floor.rooms[0].next[int(Side::up)]);
    for(int i = 0; i < 40; ++i) { black |= world.fade() > 0; world.step(Input()); }
    CHECK(black);
    CHECK(world.fade() == 0);
    CHECK(world.player.position.y > (playfield.y + playfield.h / 2) * unit);
}

static void test_every_door_and_middle_can_be_reached()
{
    // A zombie put at each door must reach a player standing at each other door
    for(int layout = 0; layout < layout_count; ++layout)
    {
        for(Side from : sides)
        {
            for(Side to : sides)
            {
                World world = around(layout);
                world.enter(0, from);
                if(from == to || world.door(from) == DoorState::none || world.door(to) == DoorState::none) continue;
                const Vec start = world.player.position;
                world.enter(0, to);
                world.boss = Boss();
                world.wave_left = 0;
                put_zombie(world, start);
                const bool reached = run_until(world, 3000, "", [&]
                {
                    CHECK(world.is_free(body_at(world.enemies[0].position, enemy_walk_half_width, enemy_walk_half_height)));
                    return world.player.half_hearts < player_half_hearts;
                });
                if(! reached) std::printf("layout %d from %d to %d\n", layout, int(from), int(to));
                CHECK(reached);
            }
        }
    }
}

static void check_catches(int layout, const Vec& from, const Vec& goal, EnemyColour colour = EnemyColour::none)
{
    World world = around(layout);
    world.enter(0, Side::down);
    world.wave_left = 0;
    world.player.half_hearts = player_half_hearts;
    world.player.position = goal;
    put_enemy(world, colour == EnemyColour::none ? EnemyKind::zombie : EnemyKind::warrior, from, colour);
    const bool caught = run_until(world, 2200, "", [&]{ return world.player.half_hearts < player_half_hearts; });
    if(! caught) std::printf("room %d from %d %d to %d %d: at %d %d\n", layout, from.x / unit, from.y / unit, goal.x / unit, goal.y / unit,
                             world.enemies[0].position.x / unit, world.enemies[0].position.y / unit);
    CHECK(caught);
}

static void test_enemies_get_from_anywhere_to_anywhere()
{
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        World world = around(layout);
        world.enter(0, Side::up);
        const Vec door = world.player.position;
        const int count = find_walkable(world, door, enemy_walk_half_width, enemy_walk_half_height);
        CHECK(count > 3000);
        const auto place = [](int cell) { return at(cell % grid_wide * 2, cell / grid_wide * 2); };
        // No place is safe
        for(int i = 0; i < count; i += 37) { check_catches(layout, door, place(walkable[i])); }
        // Pushed and thrown back, an enemy can stand anywhere, also between two pixels
        for(int i = 0; i < count; i += 11)
        {
            const Vec from = { place(walkable[i]).x + 251, place(walkable[i]).y + 34 };
            check_catches(layout, from, place(walkable[(i * 7919) % count]));
            // The fastest one does not overrun its way
            if(i % 3 == 0) check_catches(layout, from, place(walkable[(i * 7919) % count]), EnemyColour::yellow);
        }
    }
}

// How often an enemy turns and turns again at once while it walks to a player who stands still
static int quick_turns(World& world)
{
    const Enemy& enemy = world.enemies[0];
    Side facing = enemy.facing;
    int since = 1000;
    int count = 0;
    run_until(world, 1500, "", [&]
    {
        ++since;
        if(enemy.facing != facing) { count += since < 12; since = 0; facing = enemy.facing; }
        return world.player.half_hearts < player_half_hearts;
    });
    return count;
}

static void test_enemies_do_not_flicker_between_two_facings()
{
    for(int dy = 30; dy <= 60; ++dy)
    {
        World world = arena();
        world.player.position = at(100 + 45, 60 + dy);
        put_zombie(world, at(100, 60));
        CHECK(quick_turns(world) <= 1);
    }
    int ways = 0;
    int turns = 0;
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        World base = around(layout);
        base.enter(0, Side::up);
        base.wave_left = 0;
        const int count = find_walkable(base, base.player.position, enemy_walk_half_width, enemy_walk_half_height);
        for(int i = 0; i < count; i += 97)
        {
            World world = base;
            const int goal = walkable[(i * 7919) % count];
            world.player.position = at(goal % grid_wide * 2, goal / grid_wide * 2);
            put_zombie(world, at(walkable[i] % grid_wide * 2, walkable[i] / grid_wide * 2));
            turns += quick_turns(world);
            ++ways;
        }
    }
    CHECK(turns < ways / 3);
}

static void test_enemies_on_one_way_do_not_hold_each_other_up()
{
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        World base = around(layout);
        base.enter(0, Side::up);
        base.wave_left = 0;
        const Vec door = base.player.position;
        const int count = find_walkable(base, door, enemy_walk_half_width, enemy_walk_half_height);
        for(int i = 0; i < count; i += 211)
        {
            const Vec goal = at(walkable[i] % grid_wide * 2, walkable[i] / grid_wide * 2);
            // The frames until the first enemies up to the last one are close to the goal
            const auto frames_of = [&](int first, int last)
            {
                World world = base;
                world.player.position = goal;
                world.player.half_hearts = 100000;
                for(int i = first; i <= last; ++i)
                {
                    const Enemy enemy = put_zombie(world, at(door.x / unit - 12 + 6 * i, door.y / unit));
                    world.enemies[0] = Enemy();
                    world.enemies[i + 1] = enemy;
                }
                for(int frame = 0; frame < 1500; ++frame)
                {
                    bool arrived = true;
                    for(int i = first; i <= last; ++i)
                    {
                        const Vec& place = world.enemies[i + 1].position;
                        arrived &= std::abs(place.x - goal.x) <= 40 * unit && std::abs(place.y - goal.y) <= 40 * unit;
                    }
                    if(arrived) return frame;
                    world.step(Input());
                }
                return 1500;
            };
            int alone = 0;
            for(int i = 0; i < 5; ++i)
            {
                const int frames = frames_of(i, i);
                alone = frames > alone ? frames : alone;
            }
            const int together = frames_of(0, 4);
            // Each of the others may cost a moment, but none stands in the way
            CHECK(together < alone + 4 * 80);
        }
    }
}

static void test_only_the_player_fits_through_narrow_gaps()
{
    int gaps = 0;
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        World world = around(layout);
        world.enter(0, Side::up);
        const Vec door = world.player.position;
        static int enemy_walkable[grid_high * grid_wide];
        const int enemy_count = find_walkable(world, door, enemy_walk_half_width, enemy_walk_half_height);
        std::memcpy(enemy_walkable, walkable, sizeof(walkable));
        const int count = find_walkable(world, door, player_half_width, player_half_height);
        for(int i = 0; i < count; i += 23)
        {
            const Vec goal = at(walkable[i] % grid_wide * 2, walkable[i] / grid_wide * 2);
            if(world.is_free(body_at(goal, enemy_walk_half_width, enemy_walk_half_height))) continue;
            ++gaps;
            bool walks = false;
            for(const char* keys : { "l", "r", "u", "d" })
            {
                World walk = around(layout);
                walk.enter(0, Side::up);
                for(int step = 0; step < 100 && walk.fade(); ++step) { walk.step(Input()); }
                walk.player.position = goal;
                for(int step = 0; step < 4; ++step) { walk.step(pad(keys)); }
                walks |= walk.player.position.x != goal.x || walk.player.position.y != goal.y;
            }
            CHECK(walks);
            // Beside an obstacle, but in reach of a place where an enemy fits, the player is not safe
            bool in_reach = false;
            for(int j = 0; j < enemy_count; ++j)
            {
                const int x = enemy_walkable[j] % grid_wide * 2 - goal.x / unit;
                const int y = enemy_walkable[j] / grid_wide * 2 - goal.y / unit;
                in_reach |= std::abs(x) <= 12 && std::abs(y) <= 7;
            }
            if(in_reach) check_catches(layout, door, goal);
            World chase = around(layout);
            chase.enter(0, Side::up);
            chase.wave_left = 0;
            Enemy& zombie = put_zombie(chase, door);
            chase.player.position = goal;
            for(int step = 0; step < 900; ++step)
            {
                chase.player.half_hearts = player_half_hearts;
                chase.step(Input());
                CHECK(chase.is_free(body_at(zombie.position, enemy_walk_half_width, enemy_walk_half_height)));
            }
            // Once the player is out again, it comes
            chase.player = Player();
            chase.player.half_hearts = player_half_hearts;
            chase.player.position = door;
            CHECK(run_until(chase, 1500, "", [&]{ return chase.player.half_hearts < player_half_hearts; }));
        }
    }
    CHECK(gaps > 100);
}

static void test_a_shot_pushes_and_a_strike_throws_an_enemy_away()
{
    World world = arena();
    Enemy& shot_at = put_zombie(world, at(150, 90));
    world.player.position = at(110, 90);
    world.player.facing = Side::right;
    int farthest = 0;
    for(int i = 0; i < 60; ++i)
    {
        const int before = shot_at.position.x;
        world.step(pad("b"));
        farthest = shot_at.position.x - before > farthest ? shot_at.position.x - before : farthest;
    }
    CHECK(farthest > 0);
    // The strike throws away from the player, not along the facing
    World other = arena();
    other.player.position = at(110, 90);
    other.player.facing = Side::right;
    other.staffs_owned = 0;
    other.recharge = 600;
    Enemy& struck = put_zombie(other, at(124, 98));
    const Vec before = struck.position;
    other.step(pad("b"));
    other.step(Input());
    CHECK(struck.position.x > before.x);
    CHECK(struck.position.y > before.y);
}

static void test_a_zombie_groans_after_four_seconds_at_the_earliest()
{
    for(unsigned seed = 1; seed < 20; ++seed)
    {
        World world = around(3, seed);
        world.enter(0, Side::down);
        bool early = false;
        for(int i = 0; i < 240; ++i)
        {
            world.player.half_hearts = player_half_hearts;
            world.step(Input());
            early |= (world.events & event_enemy_idle) != 0;
        }
        CHECK(! early);
    }
}

// The boss room of the last floor with its exit open, on the way out
static World leaving()
{
    World world = arena();
    world.level = level_count - 1;
    world.player.position = at(160, 30);
    CHECK(run_until(world, 200, "u", [&]{ return world.in_courtyard && ! world.fade(); }));
    return world;
}

static void test_the_last_exit_leads_into_the_courtyard()
{
    World world = leaving();
    CHECK(! world.finished && ! world.white());
    CHECK(world.player.position.y > 90 * unit);

    // The player walks, but neither shoots, sets a staff nor uses an item, and no door leads out
    world.carried = PickupKind::herbs;
    const Vec before = world.player.position;
    run(world, 20, "labx");
    CHECK(world.carried == PickupKind::herbs);
    CHECK(world.player.position.x < before.x);
    CHECK(! alive(world.shots) && ! world.staffs[0].standing);
    world.player.position = at(160, 30);
    run(world, 40, "u");
    CHECK(world.in_courtyard && ! world.fade() && world.player.position.y > playfield.y * unit);
}

static void test_the_courtyard_fades_to_white_and_ends_the_run()
{
    World world = leaving();
    CHECK(run_until(world, courtyard_stay + 1, "", [&]{ return world.white() > 0; }));
    CHECK(world.outside == courtyard_stay + 1);
    run(world, courtyard_fade - 2);
    CHECK(world.white() == courtyard_fade - 1 && ! world.finished);
    run(world, 1);
    CHECK(world.finished);
}

static void test_the_figure_of_the_ending_shoots_for_a_second()
{
    World world = leaving();
    CHECK(run_until(world, 1000, "l", [&]{ return world.finished; }));
    CHECK(world.player.facing == Side::down && ! world.player.walking);
    const Vec place = world.player.position;
    CHECK(place.x == 160 * unit && place.y == ending_y * unit);
    run(world, 2);
    CHECK(alive(world.shots));
    run(world, ending_shoot_frames);
    CHECK(! world.player.shooting);
    run(world, 200);
    CHECK(! alive(world.shots));
    CHECK(world.player.position.x == place.x && world.player.position.y == place.y);
}

static void test_the_figure_of_the_ending_has_a_staff_even_if_the_last_one_broke()
{
    World world = leaving();
    world.staffs_owned = 0;
    CHECK(run_until(world, 1000, "", [&]{ return world.finished; }));
    run(world, 2);
    CHECK(world.armed() && alive(world.shots));
}

static Game ending()
{
    Game game;
    game.screen = Screen::playing;
    game.world = leaving();
    unsigned last = 0;
    for(int i = 0; i < 1000 && game.screen == Screen::playing; ++i)
    {
        game.step(Input());
        last = game.events;
    }
    CHECK(game.screen == Screen::ending);
    CHECK(last == event_shot);
    return game;
}

static void test_the_ending_offers_the_title_after_three_seconds()
{
    static Game game;
    game = ending();
    run(game, ending_choice_frames - 1, "");
    CHECK(! game.ending_asks());
    run(game, 1, "s");
    CHECK(game.screen == Screen::ending);
    run(game, 1);
    CHECK(game.ending_asks());
    run(game, 1, "a");
    CHECK(game.screen == Screen::title);
    run(game, 1);
    run(game, 1, "s");
    CHECK(game.screen == Screen::playing && game.world.in_well && ! game.world.in_courtyard && ! game.world.finished);
}

static void test_the_courtyard_knows_no_pause()
{
    static Game game;
    game.screen = Screen::playing;
    game.world = leaving();
    run(game, 1, "s");
    CHECK(game.screen == Screen::playing);
}

// --- waves

static void test_a_wave_closes_the_doors_until_its_last_enemy_dies()
{
    World world = around(3);
    world.enter(0, Side::down);
    world.player.half_hearts = 1000;
    CHECK(world.combat());
    start_wave(world);
    int most = 0;
    int entered = 0;
    int before = 0;
    for(int i = 0; i < 6 * spawn_interval; ++i)
    {
        world.step(Input());
        if(living(world) > before) ++entered;
        before = living(world);
        most = before > most ? before : most;
        CHECK(world.door(Side::down) == DoorState::closed);
    }
    CHECK(most == world.layout().enemies);
    CHECK(entered == world.layout().enemies);
    kill_all(world);
    CHECK(world.events & event_door_opens);
    CHECK(world.door(Side::down) == DoorState::open);
    CHECK(world.floor.rooms[0].cleared);
    world.enter(1, Side::down);
    world.enter(0, Side::up);
    CHECK(! world.combat());
}

static void test_a_hit_costs_half_a_heart_and_protects_for_a_while()
{
    World world = arena();
    put_zombie(world, world.player.position);
    world.step(Input());
    CHECK(world.player.half_hearts == player_half_hearts - 1);
    run(world, invulnerable_frames - 1);
    CHECK(world.player.half_hearts == player_half_hearts - 1);
    run(world, 2);
    CHECK(world.player.half_hearts == player_half_hearts - 2);
}

static void test_shots_wear_a_zombie_down()
{
    World world = arena();
    put_zombie(world, at(180, 90));
    run(world, 1, "r");
    CHECK(run_until(world, 600, "b", [&]{ return ! living(world); }));
    CHECK(world.enemies[0].state == EnemyState::dying);
    CHECK(world.events & event_enemy_dies);
}

static void test_an_enemy_right_at_the_player_can_be_shot()
{
    for(EnemyKind kind : { EnemyKind::zombie, EnemyKind::slimelet })
    {
        for(const char* keys : { "l", "r", "u", "d" })
        {
            World world = arena();
            run(world, 1, keys);
            Enemy& enemy = put_zombie(world, world.player.position);
            enemy.kind = kind;
            run(world, 5, "b");
            CHECK(enemy.hit_points < zombie_hit_points);
        }
    }
}

// --- kinds and colours of enemies

struct Wave
{
    int kinds[int(EnemyKind::spiderling) + 1] = {};
    int colours[6] = {};
};

static Wave wave_of(unsigned seed, int layout = 3, int level = 1)
{
    World world = around(layout, seed);
    world.level = level;
    world.enter(0, Side::down);
    start_wave(world);
    Wave wave;
    int before = 0;
    for(int i = 0; i < 6 * spawn_interval; ++i)
    {
        world.player.half_hearts = 1000;
        world.step(Input());
        if(living(world) == before) continue;
        ++wave.kinds[int(world.enemies[before].kind)];
        ++wave.colours[int(world.enemies[before].colour)];
        ++before;
    }
    CHECK(before == world.layout().enemies);
    return wave;
}

static void test_half_of_the_waves_have_one_costly_enemy_drawn_from_those_of_the_floor()
{
    constexpr int waves = 400;
    for(int level = 0; level < level_count; ++level)
    {
        int kinds[int(EnemyKind::spiderling) + 1] = {};
        for(unsigned seed = 1; seed <= waves; ++seed)
        {
            const Wave wave = wave_of(seed, 3, level);
            int costly = 0;
            for(EnemyKind kind : costly_kinds) costly += wave.kinds[int(kind)];
            CHECK(costly <= 1);
            for(int i = 0; i <= int(EnemyKind::spiderling); ++i) kinds[i] += wave.kinds[i];
        }
        const int zombies = kinds[int(EnemyKind::zombie)];
        const int warriors = kinds[int(EnemyKind::warrior)];
        CHECK(std::abs(zombies - warriors) < (zombies + warriors) / 8);
        CHECK(kinds[int(EnemyKind::slimelet)] == 0);
        // None in the Depths, only mages in the Zisterne, then as many spiders and throwers, in the Schwelle as many alchemists
        constexpr int kinds_on[] = { 0, 1, 3, 4 };
        const int here = kinds_on[level];
        for(int i = 0; i < int(std::size(costly_kinds)); ++i)
        {
            const int expected = i < here ? waves / 2 / here : 0;
            CHECK(std::abs(kinds[int(costly_kinds[i])] - expected) <= expected * 3 / 10);
        }
    }
}

static void test_more_waves_wear_a_colour_on_every_floor()
{
    for(int level = 0; level < level_count; ++level)
    {
        int coloured = 0;
        int waves[6] = {};
        for(unsigned seed = 1; seed <= 1000; ++seed)
        {
            const Wave wave = wave_of(seed, 3, level);
            int colours = 0;
            for(int i = 1; i < 6; ++i) { colours += wave.colours[i] > 0; waves[i] += wave.colours[i] > 0; }
            CHECK(colours <= 1);
            coloured += colours;
        }
        const int expected = 1000 * coloured_share * (level + 1) / 100;
        CHECK(std::abs(coloured - expected) <= 40);
        for(int i = 1; i < 6; ++i) CHECK(std::abs(waves[i] - expected / 5) <= 40);
    }
    // Also in a wave of two, where a colour without anyone to wear it would show
    CHECK(room_layouts[1].enemies == 2);
    int plain = 0;
    for(unsigned seed = 1; seed <= 1000; ++seed) plain += wave_of(seed, 1).colours[0] == 2;
    CHECK(plain > 460 && plain < 540);
}

// How far an enemy walks in half a second
static int pace_of(EnemyKind kind, EnemyColour colour = EnemyColour::none)
{
    World world = arena();
    world.player.position = at(280, 90);
    const Enemy& enemy = put_enemy(world, kind, at(60, 90), colour);
    run(world, 30);
    return enemy.position.x - 60 * unit;
}

static void test_yellow_enemies_ratlings_and_spiderlings_share_the_fast_pace()
{
    const int pace = pace_of(EnemyKind::zombie);
    CHECK(pace_of(EnemyKind::warrior) == pace);
    CHECK(pace_of(EnemyKind::mage) == pace);
    CHECK(pace_of(EnemyKind::spider) == pace);
    CHECK(pace_of(EnemyKind::alchemist) == pace);
    CHECK(pace_of(EnemyKind::thrower) == pace);
    const int yellow = pace_of(EnemyKind::zombie, EnemyColour::yellow);
    CHECK(yellow > pace * 5 / 4 && yellow < pace * 7 / 4);
    CHECK(pace_of(EnemyKind::ratling) == yellow);
    CHECK(pace_of(EnemyKind::spiderling) == yellow);
}

static void test_a_red_enemy_costs_a_full_heart()
{
    World world = arena();
    put_enemy(world, EnemyKind::zombie, world.player.position, EnemyColour::red);
    world.step(Input());
    CHECK(world.player.half_hearts == player_half_hearts - 2);
    // The last half heart is not overdrawn
    world.player.half_hearts = 1;
    world.player.invulnerable = 0;
    world.step(Input());
    CHECK(world.player.half_hearts == 0 && world.player.dead);
    World shot_at = arena();
    put_enemy(shot_at, EnemyKind::mage, at(160, 90), EnemyColour::red);
    CHECK(run_until(shot_at, 200, "", [&]{ return shot_at.player.half_hearts < player_half_hearts; }));
    CHECK(shot_at.player.half_hearts == player_half_hearts - 2);
    World staff = arena();
    staff.player.position = at(280, 150);
    staff.staffs[0] = { true, at(100, 60), staff_half_hearts, 0, -100000, 0 };
    put_enemy(staff, EnemyKind::zombie, at(100, 60), EnemyColour::red);
    staff.step(Input());
    CHECK(staff.staffs[0].half_hearts == staff_half_hearts - 2);
}

static void test_another_one_stands_up_where_a_blue_enemy_died()
{
    int blue = 0;
    for(unsigned seed = 1; seed <= 200; ++seed)
    {
        World world = around(boss_layout, seed);
        world.enter(0, Side::left);
        world.boss = Boss();
        world.player.position = at(280, 150);
        const Enemy& enemy = put_enemy(world, EnemyKind::warrior, at(100, 60), EnemyColour::blue);
        put_deadly_shot(world, at(100, 60));
        world.step(Input());
        const Vec place = enemy.position;
        CHECK(enemy.state == EnemyState::dying);
        CHECK(world.combat());
        CHECK(run_until(world, dying_frames + 1, "", [&]{ return living(world) == 1; }));
        CHECK(enemy.position.x == place.x && enemy.position.y == place.y);
        CHECK(enemy.kind == EnemyKind::warrior);
        CHECK(enemy.hit_points == zombie_hit_points);
        blue += enemy.colour == EnemyColour::blue;
        CHECK(enemy.colour == EnemyColour::blue || enemy.colour == EnemyColour::none);
        world.enemies[0].colour = EnemyColour::none;
        put_deadly_shot(world, enemy.position);
        world.step(Input());
        CHECK(world.floor.rooms[0].cleared);
    }
    CHECK(blue > 200 * blue_again / 100 / 2 && blue < 200 * blue_again / 100 * 3 / 2);
}

static void test_one_that_stands_up_in_the_door_still_comes_in()
{
    World world = around(3);
    world.enter(0, Side::right);
    world.wave_left = 0;
    world.wave_side = Side::left;
    Enemy& enemy = put_enemy(world, EnemyKind::zombie, at(14, 90), EnemyColour::blue);
    enemy.state = EnemyState::entering;
    put_deadly_shot(world, at(23, 90));
    world.step(Input());
    CHECK(enemy.state == EnemyState::dying);
    CHECK(run_until(world, 200, "", [&]{ return enemy.state == EnemyState::chasing; }));
    CHECK(world.is_free(body_at(enemy.position, enemy_walk_half_width, enemy_walk_half_height)));
}

static void test_a_mage_shoots_at_the_player_or_the_nearer_staff()
{
    World world = arena();
    world.player.position = at(280, 90);
    world.player.half_hearts = 1000;
    put_enemy(world, EnemyKind::mage, at(60, 90)).hit_points = 100000;
    int shots = 0;
    int before = 0;
    int last = 0;
    for(int i = 0; i < 20 * 60; ++i)
    {
        world.enemies[0].position = at(60, 90);
        world.step(Input());
        if(alive(world.enemy_shots) > before)
        {
            ++shots;
            CHECK(world.enemy_shots[0].velocity.x > 0);
            if(last) CHECK(std::abs(i - last - mage_interval) <= mage_jitter);
            last = i;
        }
        before = alive(world.enemy_shots);
    }
    CHECK(shots >= 20 * 60 / (mage_interval + mage_jitter) - 1);
    // A staff behind it draws its fire
    world.staffs[0] = { true, at(30, 90), staff_half_hearts, 0, -100000, 0 };
    CHECK(run_until(world, 300, "", [&]{ return world.staffs[0].half_hearts < staff_half_hearts; }));
}

static int distance_to(const World& world, const Vec& place)
{
    return int(std::hypot(world.enemies[0].position.x - place.x, world.enemies[0].position.y - place.y) / unit);
}

static void test_a_spider_keeps_its_distance_and_faces_its_target()
{
    for(bool staff : { false, true })
    {
        for(int from : { 60, 100, 145, 175, 220, 260 })
        {
            World world = arena();
            world.player.half_hearts = 100000;
            const Vec goal = at(160, 90);
            world.player.position = staff ? at(160, 30) : goal;
            if(staff) world.staffs[0] = { true, goal, 100000, 0, -100000, 0 };
            const Enemy& spider = put_enemy(world, EnemyKind::spider, at(from, 90));
            const int start = distance_to(world, goal);
            // Its spit throws the player back
            world.invincible = true;
            run(world, 4 * 60);
            const int distance = distance_to(world, goal);
            CHECK(distance >= small_spider_retreat - 1 && distance <= small_spider_reach + 1);
            if(start > small_spider_retreat && start < small_spider_reach) CHECK(distance == start);
            CHECK(spider.facing == (from < 160 ? Side::right : Side::left));
            const Vec stood = spider.position;
            run(world, 60);
            CHECK(spider.position.x == stood.x && spider.position.y == stood.y);
        }
    }
}

static void test_a_spider_against_a_wall_keeps_spitting()
{
    World world = arena();
    world.player.half_hearts = 100000;
    world.player.position = at(50, 90);
    const Enemy& spider = put_enemy(world, EnemyKind::spider, at(30, 90));
    int spat = 0;
    for(int i = 0; i < 10 * 60; ++i)
    {
        world.step(Input());
        CHECK(world.is_free(body_at(spider.position, enemy_walk_half_width, enemy_walk_half_height)));
        spat += spider.attack == attack_frames;
    }
    CHECK(spat >= 3);
}

static void test_a_spider_beside_a_wall_hits_whoever_stands_above_it()
{
    World world = arena();
    world.player.position = at(290, 60);
    put_enemy(world, EnemyKind::spider, at(290, 60 + small_spider_reach - 6)).reload = 1;
    CHECK(run_until(world, 120, "", [&]{ return world.player.poisoned.left > 0; }));
}

static void test_a_spider_takes_its_whole_time_before_the_first_spit()
{
    World world = arena();
    world.player.position = at(280, 150);
    Enemy& spider = put_enemy(world, EnemyKind::spider, at(280 - small_spider_reach + 6, 150), EnemyColour::blue);
    spider.reload = small_spider_interval;
    put_deadly_shot(world, spider.position);
    world.step(Input());
    CHECK(spider.state == EnemyState::dying);
    CHECK(run_until(world, dying_frames + 1, "", [&]{ return spider.state == EnemyState::chasing; }));
    CHECK(! run_until(world, small_spider_interval - 10, "", [&]{ return alive(world.enemy_shots) > 0; }));
}

static void test_a_spider_spits_poison_only_from_near()
{
    World world = arena();
    world.player.position = at(200, 90);
    Enemy& spider = put_enemy(world, EnemyKind::spider, at(200 - small_spider_reach + 6, 90));
    spider.reload = 1;
    world.step(Input());
    CHECK(alive(world.enemy_shots) == small_spider_shots);
    for(const EnemyShot& shot : world.enemy_shots)
    {
        if(! shot.alive) continue;
        CHECK(shot.poisons && shot.velocity.x > std::abs(shot.velocity.y));
        // Before its head, so its attack shows
        CHECK(shot.position.x > spider.position.x + 8 * unit);
    }
    CHECK(run_until(world, 120, "", [&]{ return world.player.poisoned.left > 0; }));

    World far = arena();
    far.player.position = at(280, 90);
    Enemy& away = put_enemy(far, EnemyKind::spider, at(60, 90));
    away.reload = 1;
    while(distance_to(far, far.player.position) > small_spider_reach + 2)
    {
        far.step(Input());
        CHECK(alive(far.enemy_shots) == 0);
    }
    // Ready since long, it spits as soon as it is near enough
    CHECK(run_until(far, 10, "", [&]{ return alive(far.enemy_shots) > 0; }));
}

// Puts the alchemist far from the player and lets it throw
static World with_a_cauldron(EnemyColour colour = EnemyColour::none)
{
    World world = arena();
    world.player.position = at(200, 90);
    put_enemy(world, EnemyKind::alchemist, at(60, 90), colour).reload = 1;
    world.step(Input());
    return world;
}

static void test_an_alchemist_throws_a_cauldron_to_where_its_target_stood()
{
    World world = with_a_cauldron();
    CHECK(alive(world.enemy_shots) == 1);
    CHECK(world.enemy_shots[0].glob && world.enemy_shots[0].cauldron);
    CHECK(std::abs(world.enemy_shots[0].duration - 140 * 60 / 75) <= 2);
    CHECK(world.enemies[0].attack && world.enemies[0].facing == Side::right);
    // Whoever has gone is not hurt, nor by the cauldron on its way
    world.player.position = at(200, 150);
    Vec last = {};
    CHECK(run_until(world, 200, "", [&]
    {
        if(! (world.events & event_cauldron_breaks)) last = world.enemy_shots[0].position;
        return world.events & event_cauldron_breaks;
    }));
    CHECK(std::abs(last.x - at(200, 90).x) < 3 * unit && std::abs(last.y - at(200, 90).y) < 3 * unit);
    CHECK(! (world.events & event_glob_lands));
    CHECK(alive(world.enemy_shots) == 5);
    for(const EnemyShot& shot : world.enemy_shots) CHECK(! shot.alive || (! shot.cauldron && ! shot.glob && shot.burns && ! shot.poisons && shot.damage == 1));
}

static void test_the_shots_of_a_cauldron_fly_unevenly()
{
    World world = with_a_cauldron();
    world.player.position = at(200, 150);
    CHECK(run_until(world, 200, "", [&]{ return world.events & event_cauldron_breaks; }));
    double slowest = 1e9, fastest = 0, nearest = 1e9, farthest = 0;
    for(const EnemyShot& shot : world.enemy_shots)
    {
        if(! shot.alive) continue;
        const double speed = std::hypot(shot.velocity.x, shot.velocity.y);
        const double range = speed * shot.duration / unit;
        slowest = std::min(slowest, speed);
        fastest = std::max(fastest, speed);
        nearest = std::min(nearest, range);
        farthest = std::max(farthest, range);
    }
    CHECK(slowest >= boss_shot_speed * 0.68 && fastest <= boss_shot_speed * 1.32 && fastest > slowest * 1.1);
    CHECK(nearest >= 40 * 0.55 && farthest <= 40 * 1.35 && farthest > nearest * 1.1);
}

static void test_the_shots_of_a_cauldron_hurt_and_burn()
{
    for(EnemyColour colour : { EnemyColour::none, EnemyColour::red, EnemyColour::green })
    {
        World world = with_a_cauldron(colour);
        const int before = world.player.half_hearts;
        CHECK(run_until(world, 300, "", [&]{ return world.player.half_hearts < before; }));
        CHECK(before - world.player.half_hearts == (colour == EnemyColour::red ? 2 : 1));
        CHECK(world.player.burning.left > 0 && ! world.player.poisoned.left);
    }
    World world = with_a_cauldron();
    world.staffs[0] = { true, at(200, 90), staff_half_hearts, 0, -100000, 0 };
    world.player.position = at(280, 150);
    CHECK(run_until(world, 300, "", [&]{ return world.staffs[0].half_hearts < staff_half_hearts; }));
}

static void test_an_alchemist_walks_up_to_its_target_and_throws_at_a_pace()
{
    World world = arena();
    world.player.position = at(280, 90);
    world.player.half_hearts = 100000;
    put_enemy(world, EnemyKind::alchemist, at(60, 90)).reload = alchemist_interval;
    int last = 0;
    int thrown = 0;
    bool touched = false;
    for(int i = 1; i < 12 * 60; ++i)
    {
        world.player.invulnerable = 10;
        world.step(Input());
        touched = touched || distance_to(world, world.player.position) < 16;
        if(world.enemies[0].attack != attack_frames) continue;
        if(++thrown > 1 && ! touched) CHECK(std::abs(i - last - alchemist_interval) <= mage_jitter);
        last = i;
    }
    CHECK(thrown >= 3 && touched);
}

// Lets the thrower throw at the player, who stands to the right of it and is not hurt
static World with_a_bone(EnemyColour colour = EnemyColour::none, unsigned seed = 1)
{
    World world = around(boss_layout, seed);
    world.enter(0, Side::left);
    world.boss = Boss();
    world.player.position = at(200, 90);
    put_enemy(world, EnemyKind::thrower, at(60, 90), colour).reload = 1;
    world.step(Input());
    return world;
}

static void test_a_thrower_throws_a_bone_to_one_side()
{
    int up = 0;
    for(unsigned seed = 1; seed <= 100; ++seed)
    {
        const World world = with_a_bone(EnemyColour::none, seed);
        CHECK(alive(world.enemy_shots) == 1);
        const EnemyShot& bone = world.enemy_shots[0];
        CHECK(bone.bone && ! bone.glob && ! bone.poisons && ! bone.burns && ! bone.slows && bone.damage == 1);
        CHECK(world.enemies[0].attack && world.enemies[0].facing == Side::right);
        const double angle = std::atan2(bone.velocity.y, bone.velocity.x) * 180 / 3.14159265;
        CHECK(std::abs(std::abs(angle) - 60) < 3);
        up += angle < 0;
    }
    CHECK(up > 30 && up < 70);
}

static void test_a_bone_curves_into_whoever_stands_still()
{
    for(EnemyColour colour : { EnemyColour::none, EnemyColour::red, EnemyColour::green, EnemyColour::black })
    {
        World world = with_a_bone(colour);
        double before = std::atan2(world.enemy_shots[0].velocity.y, world.enemy_shots[0].velocity.x);
        const bool hit = run_until(world, bone_frames, "", [&]
        {
            const Vec velocity = world.enemy_shots[0].velocity;
            const double angle = std::atan2(velocity.y, velocity.x);
            CHECK(std::abs(angle - before) * 180 / 3.14159265 < 2);
            CHECK(std::abs(std::hypot(velocity.x, velocity.y) - bone_speed) < 4);
            before = angle;
            return world.player.half_hearts < player_half_hearts;
        });
        CHECK(hit);
        CHECK(alive(world.enemy_shots) == 0);
        CHECK(player_half_hearts - world.player.half_hearts == (colour == EnemyColour::red ? 2 : 1));
        CHECK((world.player.poisoned.left > 0) == (colour == EnemyColour::green));
        CHECK((world.player.slowed > 0) == (colour == EnemyColour::black));
    }
    World world = with_a_bone();
    world.staffs[0] = { true, at(160, 90), staff_half_hearts, 0, -100000, 0 };
    world.player.position = at(280, 150);
    CHECK(run_until(world, bone_frames, "", [&]{ return world.staffs[0].half_hearts < staff_half_hearts; }));
}

static void test_a_bone_turns_back_to_whoever_is_behind_it_and_ends_after_four_seconds()
{
    World world = with_a_bone();
    world.invincible = true;
    world.enemy_shots[0].position = at(200, 140);
    world.enemy_shots[0].velocity = { bone_speed, 0 };
    world.player.position = at(100, 140);
    run(world, 160);
    CHECK(world.enemy_shots[0].alive && world.enemy_shots[0].velocity.x < 0);

    World away = with_a_bone();
    const int left = away.enemy_shots[0].left;
    CHECK(std::abs(left - bone_frames) <= 1);
    // Always out of its reach
    for(int i = 1; i < left; ++i)
    {
        away.player.position = away.enemy_shots[0].position.x < at(160, 0).x ? at(280, 90) : at(40, 90);
        away.enemies[0] = Enemy();
        away.step(Input());
        CHECK(away.enemy_shots[0].alive);
    }
    away.step(Input());
    CHECK(! away.enemy_shots[0].alive);
}

static void test_a_bone_flies_on_through_whoever_cannot_be_hurt()
{
    World world = with_a_bone();
    EnemyShot& bone = world.enemy_shots[0];
    bone.position = at(200, 90);
    bone.velocity = { bone_speed, 0 };
    world.player.position = { bone.position.x + 5, bone.position.y };
    for(int i = 0; i < 40; ++i)
    {
        world.player.invulnerable = 10;
        world.step(Input());
        CHECK(std::abs(std::hypot(bone.velocity.x, bone.velocity.y) - bone_speed) < 4);
    }
}

static void test_a_thrower_throws_at_a_nearer_staff()
{
    World world = arena();
    world.player.position = at(280, 90);
    world.staffs[0] = { true, at(60, 150), staff_half_hearts, 0, -100000, 0 };
    put_enemy(world, EnemyKind::thrower, at(60, 60)).reload = 1;
    world.step(Input());
    CHECK(alive(world.enemy_shots) == 1);
    // To either side of straight down
    CHECK(world.enemy_shots[0].velocity.y > bone_speed / 3);
    CHECK(run_until(world, bone_frames, "", [&]{ return world.staffs[0].half_hearts < staff_half_hearts; }));
}

static void test_a_thrower_throws_again_a_second_after_its_bone_is_gone()
{
    World world = with_a_bone();
    for(int i = 0; i < 3 * thrower_interval; ++i)
    {
        world.enemy_shots[0].left = bone_frames;
        world.enemy_shots[0].position = at(160, 40);
        world.step(Input());
        CHECK(alive(world.enemy_shots) == 1);
    }
    world.enemy_shots[0].alive = false;
    int pause = 0;
    while(! alive(world.enemy_shots) && pause < 200)
    {
        world.step(Input());
        ++pause;
    }
    CHECK(std::abs(pause - thrower_interval) <= mage_jitter + 1);
}

static void test_only_high_obstacles_stop_enemy_shots()
{
    for(int layout = 0; layout < layout_count; ++layout)
    {
        World base = around(layout);
        base.enter(0, Side::left);
        base.floor.rooms[0].cleared = true;
        base.wave_left = 0;
        base.boss = Boss();
        for(int i = 0; i < base.layout().obstacle_count; ++i)
        {
            const Obstacle& obstacle = base.layout().obstacles[i];
            const Rect& box = obstacle.footprint;
            World world = base;
            EnemyShot& shot = world.enemy_shots[0];
            shot.alive = true;
            shot.position = at(box.x + box.w / 2, box.y + box.h / 2);
            shot.left = 10;
            world.step(Input());
            CHECK(shot.alive == obstacle.shoot_over);
        }
    }
}

static void test_the_one_after_a_blue_mage_does_not_shoot_at_once()
{
    World world = arena();
    world.player.position = at(280, 150);
    Enemy& mage = put_enemy(world, EnemyKind::mage, at(100, 60), EnemyColour::blue);
    mage.reload = 2;
    put_deadly_shot(world, at(100, 60));
    world.step(Input());
    CHECK(mage.state == EnemyState::dying);
    CHECK(! run_until(world, dying_frames + mage_interval - 10, "", [&]{ return alive(world.enemy_shots) > 0; }));
}

static void test_the_shots_of_a_beaten_wave_vanish()
{
    World world = arena();
    world.floor.rooms[0].cleared = false;
    put_enemy(world, EnemyKind::mage, at(200, 60));
    world.enemy_shots[0].alive = true;
    world.enemy_shots[0].position = at(250, 140);
    world.enemy_shots[0].left = 100;
    put_deadly_shot(world, at(200, 60));
    world.step(Input());
    CHECK(alive(world.enemy_shots) == 0);
}

static void test_skeletons_spiders_and_alchemists_have_their_own_voice()
{
    struct { EnemyKind kind; Event idle, hurt, dies; } voices[] = {
        { EnemyKind::warrior, event_skeleton_idle, event_skeleton_hurt, event_skeleton_dies },
        { EnemyKind::mage, event_skeleton_idle, event_skeleton_hurt, event_skeleton_dies },
        { EnemyKind::thrower, event_skeleton_idle, event_skeleton_hurt, event_skeleton_dies },
        { EnemyKind::spider, event_spider_idle, event_spider_hurt, event_spider_dies },
        { EnemyKind::alchemist, event_alchemist_idle, event_alchemist_hurt, event_alchemist_dies } };
    for(const auto& voice : voices)
    {
        World world = arena();
        world.player.half_hearts = 100000;
        put_enemy(world, voice.kind, at(250, 140)).hit_points = 100000;
        unsigned long long heard = 0;
        for(int i = 0; i < 20 * 60; ++i) { world.step(Input()); heard |= world.events; }
        CHECK(heard & voice.idle);
        CHECK(! (heard & (event_enemy_idle | event_slimelet_idle)));
        world.shots[0] = Shot();
        world.shots[0].alive = true;
        world.shots[0].position = world.enemies[0].position;
        world.shots[0].damage = 1;
        world.step(Input());
        CHECK(world.events & voice.hurt);
        put_deadly_shot(world, world.enemies[0].position);
        world.shots[0].damage = 200000;
        world.step(Input());
        CHECK(world.events & voice.dies);
    }
}

// --- staff

static void test_the_player_does_not_shoot_while_the_staff_stands()
{
    World world = arena();
    run(world, 1, "a");
    CHECK(world.staffs_held() == 0);
    run(world, 1);
    CHECK(! run_until(world, 2 * fire_interval, "b", [&]{ return alive(world.shots) > 0; }));
}

static void test_the_staff_shoots_at_enemies_in_any_direction()
{
    World world = arena();
    run(world, 1, "a");
    world.player.position = at(30, 30);
    world.player.half_hearts = 1000;
    run(world, 2 * fire_interval);
    CHECK(alive(world.shots) == 0);
    put_zombie(world, at(150, 140));
    world.step(Input());
    CHECK(alive(world.shots) == 1);
    CHECK(world.shots[0].velocity.x > 0 && world.shots[0].velocity.y > 0);
    CHECK(run_until(world, 600, "", [&]{ return world.enemies[0].hit_points < zombie_hit_points; }));
}

static void test_holding_the_button_takes_the_staff_back()
{
    World world = arena();
    run(world, take_frames * 2, "a");
    CHECK(world.staffs_held() == 0);
    run(world, 1);
    run(world, take_frames - 1, "a");
    CHECK(world.staffs_held() == 0);
    run(world, 1);
    run(world, take_frames, "a");
    CHECK(world.staffs_held() == 1);
    run(world, 1);
    run(world, 1, "a");
    run(world, 1);
    world.player.position.x += (take_distance + 6) * unit;
    run(world, take_frames * 2, "a");
    CHECK(world.staffs_held() == 0);
}

static void test_walking_away_cancels_taking_the_staff_back()
{
    World world = arena();
    run(world, 1, "a");
    run(world, 1);
    run(world, take_frames / 2, "a");
    CHECK(staff_of(world).take > 0);
    run(world, take_frames, "ar");
    CHECK(staff_of(world).take == 0);
    CHECK(world.staffs_held() == 0);
}

static void test_the_staff_shoots_at_the_players_rate()
{
    World world = arena();
    run(world, 1, "a");
    world.player.position = at(30, 30);
    world.player.half_hearts = 1000;
    Enemy& zombie = put_zombie(world, at(270, 140));
    zombie.hit_points = 100000;
    int count = 0;
    for(int i = 0; i < 4 * fire_interval; ++i)
    {
        world.step(Input());
        count += (world.events & event_shot) != 0;
    }
    CHECK(count == 4 || count == 3);
}

static void test_the_staff_blocks_nobody()
{
    World world = arena();
    run(world, 1, "a");
    run(world, 1);
    world.player.position = { staff_of(world).position.x - 20 * unit, staff_of(world).position.y };
    CHECK(run_until(world, 60, "r", [&]{ return world.player.position.x > staff_of(world).position.x + 10 * unit; }));
    CHECK(world.is_free(body_at(staff_of(world).position, enemy_half_width, enemy_half_height)));
}

static void test_the_player_does_not_shoot_while_the_staff_is_broken()
{
    World world = arena();
    world.staffs_owned = 0;
    world.recharge = recharge_frames;
    CHECK(! run_until(world, 2 * fire_interval, "b", [&]{ return alive(world.shots) > 0; }));
}

static void test_leaving_the_room_brings_the_staff_back()
{
    World world = around(start_layout);
    world.enter(0, Side::down);
    world.floor.rooms[0].cleared = true;
    run(world, 1, "a");
    CHECK(world.staffs_held() == 0);
    world.player.position = at(160, 30);
    CHECK(run_until(world, 200, "u", [&]{ return world.room; }));
    CHECK(world.staffs_held() == 1);
}

static void test_enemies_attack_the_nearer_staff_until_it_breaks()
{
    World world = arena();
    run(world, 1, "a");
    world.player.position = at(280, 150);
    Enemy& zombie = put_zombie(world, at(60, 90));
    zombie.hit_points = 100000;
    CHECK(run_until(world, 1200, "", [&]{ return ! world.staffs_owned; }));
    CHECK(world.player.half_hearts == player_half_hearts);
    world.enemies[0] = Enemy();
    run(world, recharge_frames - 2);
    CHECK(! world.staffs_owned);
    run(world, 1, "a");
    run(world, 2);
    CHECK(world.staffs_held() == 1);
    run(world, 1, "a");
    CHECK(staff_of(world).half_hearts == staff_half_hearts);
}

static void test_enemy_shots_hit_the_staff()
{
    World world = arena();
    run(world, 1, "a");
    world.player.position = at(280, 150);
    EnemyShot& shot = world.enemy_shots[0];
    shot.alive = true;
    shot.position = { staff_of(world).position.x - 10 * unit, staff_of(world).position.y };
    shot.velocity = { boss_shot_speed, 0 };
    shot.left = 60;
    run(world, 20);
    CHECK(staff_of(world).half_hearts == staff_half_hearts - 1);
    CHECK(! shot.alive);
}

// --- sword

static World with_sword()
{
    World world = arena();
    world.staffs_owned = 0;
    world.recharge = 100000;
    return world;
}

static void test_the_sword_strikes_in_front_only()
{
    struct Case { const char* key; int x; int y; bool hit; };
    const Case cases[] = { { "r", 24, 0, true }, { "l", -24, 0, true }, { "u", 0, -20, true }, { "d", 0, 20, true },
                           { "r", -20, 0, false }, { "u", 0, 30, false }, { "r", 50, 0, false }, { "d", 26, -4, false } };
    for(const Case& test : cases)
    {
        World world = with_sword();
        run(world, 1, test.key);
        run(world, 1);
        const Vec foot = world.player.position;
        put_zombie(world, { foot.x + test.x * unit, foot.y + test.y * unit });
        run(world, 1, "b");
        CHECK(world.events & event_swing);
        CHECK((world.enemies[0].hit_points == zombie_hit_points - shot_damage) == test.hit);
        CHECK(world.enemies[0].hit_points == zombie_hit_points || test.hit);
    }
}

static void test_the_sword_keeps_its_pace()
{
    World world = with_sword();
    int swings = 0;
    for(int i = 0; i < 3 * swing_interval; ++i)
    {
        world.step(pad("b"));
        swings += (world.events & event_swing) != 0;
    }
    CHECK(swings == 3);
    World armed = arena();
    run(armed, 1, "b");
    CHECK(! (armed.events & event_swing));
}

static void test_the_sword_hits_everyone_and_throws_them_back()
{
    World world = with_sword();
    run(world, 1, "r");
    run(world, 1);
    const Vec foot = world.player.position;
    put_zombie(world, { foot.x + 24 * unit, foot.y - 6 * unit });
    world.enemies[1] = world.enemies[0];
    world.enemies[1].position.y = foot.y + 8 * unit;
    run(world, 1, "b");
    CHECK(world.enemies[0].hit_points < zombie_hit_points);
    CHECK(world.enemies[1].hit_points < zombie_hit_points);
    run(world, knockback_frames);
    CHECK(world.enemies[0].position.x >= foot.x + 33 * unit);
    CHECK(run_until(world, 20 * swing_interval, "b", [&]{ world.player.half_hearts = player_half_hearts; return living(world) == 0; }));
}

static void test_the_sword_hurts_the_boss_and_can_beat_it()
{
    World world = with_sword();
    world.floor.rooms[0].cleared = false;
    world.boss.state = BossState::fighting;
    world.boss.hit_points = shot_damage;
    world.boss.clock = 100000;
    world.boss.position = { world.player.position.x + 36 * unit, world.player.position.y };
    run(world, 1, "r");
    run(world, 1, "b");
    CHECK(world.boss.state == BossState::dying);
    CHECK(world.door(Side::up) == DoorState::exit);
}

static void test_a_shot_starts_in_the_figure()
{
    World world = around(1);
    run(world, 1, "b");
    CHECK(world.shots[0].alive);
    CHECK(world.shots[0].position.x - world.player.position.x == world.shots[0].velocity.x);
    CHECK(world.shots[0].position.y - world.player.position.y == world.shots[0].velocity.y);
}

static void test_the_sword_hits_an_enemy_in_the_door()
{
    World world = around(1);
    world.staffs_owned = 0;
    world.recharge = 100000;
    world.player.position = at(28, 90);
    run(world, 1);
    world.player.facing = Side::left;
    put_zombie(world, at(12, 90)).state = EnemyState::entering;
    run(world, 1, "b");
    CHECK(world.enemies[0].hit_points < zombie_hit_points);
}

static void test_an_obstacle_stops_the_sword()
{
    int tried = 0;
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        World world = around(layout);
        world.staffs_owned = 0;
        world.recharge = 100000;
        world.enter(0, Side::down);
        world.wave_left = 0;
        world.floor.rooms[0].cleared = true;
        for(int i = 0; i < world.layout().obstacle_count; ++i)
        {
            const Obstacle& obstacle = world.layout().obstacles[i];
            const Rect& box = obstacle.footprint;
            const Vec left = at(box.x - 6, box.y + box.h / 2);
            const Vec right = at(box.x + box.w + 6, box.y + box.h / 2);
            if(box.w > 17 || ! world.is_free(body_at(left, 6, 4)) || ! world.is_free(body_at(right, 6, 4))) continue;
            world.player.position = left;
            world.player.half_hearts = player_half_hearts;
            world.player.since_swing = swing_interval;
            run(world, 1);
            world.player.facing = Side::right;
            put_zombie(world, right);
            run(world, 1, "b");
            CHECK((world.events & event_swing) != 0);
            CHECK((world.enemies[0].hit_points < zombie_hit_points) == obstacle.shoot_over);
            ++tried;
            world.enemies[0] = Enemy();
            run(world, 1);
        }
    }
    CHECK(tried > 0);
}

// --- hearts and key

static void test_hearts_heal_only_the_wounded()
{
    World world = arena();
    Pickup& pickup = world.floor.rooms[0].loot[0];
    pickup = { PickupKind::heart, Item(), world.player.position };
    run(world, 5);
    CHECK(pickup.kind == PickupKind::heart);
    world.player.half_hearts = player_half_hearts - 1;
    run(world, 1);
    CHECK(pickup.kind == PickupKind::none);
    CHECK(world.player.half_hearts == player_half_hearts);
}

// --- boss

static World boss_fight(unsigned seed = 1)
{
    World world = around(boss_layout, seed);
    world.enter(0, Side::left);
    world.player.half_hearts = 100000;
    return world;
}

static void test_a_player_inside_the_boss_hits_it_in_every_direction()
{
    for(Side side : sides)
    {
        World world = boss_fight();
        world.player.position = world.boss.position;
        world.player.facing = side;
        world.player.since_shot = world.stats.fire_interval;
        run(world, 5, "b");
        CHECK(world.boss.hit_points < hit_points_of(BossKind::slime));
    }
}

static void test_the_boss_closes_the_door_and_fights()
{
    World world = boss_fight();
    CHECK(world.boss.state == BossState::fighting);
    CHECK(world.door(Side::left) == DoorState::closed);
    CHECK(world.door(Side::up) == DoorState::closed);
    bool seen[4] = {};
    int most_shots = 0;
    int most_slimelets = 0;
    for(int i = 0; i < 40 * boss_attack_interval; ++i)
    {
        world.step(Input());
        if(world.boss.attacking) seen[int(world.boss.attack)] = true;
        const int shots = alive(world.enemy_shots);
        most_shots = shots > most_shots ? shots : most_shots;
        most_slimelets = world.helpers() > most_slimelets ? world.helpers() : most_slimelets;
    }
    for(bool attack : seen) CHECK(attack);
    CHECK(most_shots >= 16);
    CHECK(most_slimelets > 0 && most_slimelets <= boss_rules[0].helpers_alive);
}

static void test_the_boss_attacks_at_a_fixed_interval()
{
    World world = boss_fight();
    int last = 0;
    int attacks = 0;
    for(int frame = 1; frame <= 6 * boss_attack_interval + 10; ++frame)
    {
        const bool before = world.boss.attacking;
        world.step(Input());
        if(before || ! world.boss.attacking) continue;
        CHECK(frame - last == boss_attack_interval);
        last = frame;
        ++attacks;
    }
    CHECK(attacks == 6);
}

static void test_every_boss_attack_has_its_size()
{
    World world = boss_fight(5);
    int seen[4] = {};
    for(int i = 0; i < 60 * boss_attack_interval; ++i)
    {
        const bool hits = world.boss.attacking == boss_attack_frames - boss_attack_hit + 1;
        if(hits)
        {
            for(EnemyShot& shot : world.enemy_shots) shot.alive = false;
            for(Enemy& enemy : world.enemies) enemy = Enemy();
        }
        world.step(Input());
        if(! hits) continue;
        const int shots = alive(world.enemy_shots);
        const bool shouts = world.events & event_boss_shot;
        ++seen[int(world.boss.attack)];
        switch(world.boss.attack)
        {
        case BossAttack::burst:
        {
            CHECK(shots >= 6 && shots <= 8);
            const double dx = world.player.position.x - world.boss.position.x;
            const double dy = world.player.position.y - world.boss.position.y;
            for(const EnemyShot& shot : world.enemy_shots)
            {
                if(! shot.alive) continue;
                const double turn = std::atan2(shot.velocity.y, shot.velocity.x) - std::atan2(dy, dx);
                CHECK(std::cos(turn) > std::cos(30 * 3.14159 / 180));
            }
            break;
        }
        case BossAttack::ring:
            CHECK(shots == 16);
            break;
        case BossAttack::globs:
            CHECK(shots == boss_glob_count);
            break;
        default:
            CHECK(shots == 0);
            CHECK(world.helpers() >= 1 && world.helpers() <= 3);
        }
        CHECK(shouts == (world.boss.attack != BossAttack::summon));
    }
    for(int count : seen) CHECK(count);
}

static void test_the_boss_is_heard_again_and_again()
{
    World world = boss_fight();
    int heard = 0;
    for(int i = 0; i < 20 * 60; ++i)
    {
        world.step(Input());
        heard += (world.events & event_boss_idle) != 0;
    }
    CHECK(heard >= 5 && heard <= 10);
}

static void test_a_hit_sounds_like_an_impact()
{
    World world = arena();
    put_zombie(world, { world.player.position.x + 30 * unit, world.player.position.y });
    run(world, 1, "r");
    CHECK(run_until(world, 60, "b", [&]{ return world.events & event_enemy_hurt; }));
    CHECK(world.events & event_impact);
    World fight = boss_fight();
    fight.boss.position = at(120, 90);
    run(fight, 1, "r");
    CHECK(run_until(fight, 60, "b", [&]{ return fight.events & event_enemy_hurt; }));
    CHECK(fight.events & event_impact);
}

static void test_boss_shots_hurt_the_player()
{
    World world = arena();
    EnemyShot& shot = world.enemy_shots[0];
    shot.alive = true;
    shot.position = at(80, 90);
    shot.velocity = { boss_shot_speed, 0 };
    shot.left = 60;
    run(world, 30);
    CHECK(world.player.half_hearts == player_half_hearts - 1);
}

static void test_shots_do_not_push_the_boss()
{
    World world = boss_fight();
    world.boss.position = at(120, 90);
    const int x = world.boss.position.x;
    run(world, 1, "r");
    run(world, 60, "b");
    CHECK(world.boss.hit_points < hit_points_of(BossKind::slime));
    CHECK(world.boss.position.x < x);
}

static void test_the_boss_takes_its_slimelets_and_shots_along()
{
    World world = boss_fight();
    CHECK(run_until(world, 60 * boss_attack_interval, "", [&]{ return world.helpers() > 0; }));
    world.enemy_shots[0].alive = true;
    world.enemy_shots[0].left = 100;
    put_deadly_shot(world, world.boss.position);
    world.step(Input());
    CHECK(world.boss.state == BossState::dying);
    CHECK(world.events & event_boss_dies);
    CHECK(world.helpers() == 0);
    CHECK(alive(world.enemy_shots) == 0);
    CHECK(world.door(Side::up) == DoorState::exit);
    world.level = level_count - 1;
    world.player.position = at(160, 30);
    CHECK(run_until(world, 200, "u", [&]{ return world.in_courtyard; }));
}

// --- death and screens

static void test_death_starts_a_new_run()
{
    World world = arena();
    world.player.half_hearts = 1;
    world.keys = 2;
    world.items = bit(Item::snake);
    world.staffs_owned = 3;
    put_zombie(world, world.player.position);
    world.step(Input());
    CHECK(world.player.dead);
    const Vec position = world.player.position;
    run(world, 10, "rb");
    CHECK(world.player.position.x == position.x);
    run(world, death_frames);
    CHECK(! world.player.dead);
    CHECK(world.room == start_room);
    CHECK(world.keys == 1 && ! world.items && ! world.stats.fans);
    CHECK(world.staffs_owned == 1);
    CHECK(! world.floor.rooms[world.floor.boss].cleared);
    CHECK(world.player.half_hearts == player_half_hearts);
}

static void test_the_screens_follow_the_start_button()
{
    static Game game;
    run(game, 10);
    CHECK(game.screen == Screen::title);
    run(game, 3, "s");
    CHECK(game.screen == Screen::playing);
    run(game, 1);
    const Vec position = game.world.player.position;
    run(game, 1, "s");
    CHECK(game.screen == Screen::paused);
    run(game, 20, "r");
    CHECK(game.world.player.position.x == position.x);
    run(game, 1, "s");
    CHECK(game.screen == Screen::playing);
    run(game, 1);
    run(game, 1, "s");
    run(game, 1);
    run(game, 1, "b");
    CHECK(game.screen == Screen::playing);
    run(game, 1);
    run(game, 1, "s");
    run(game, 1);
    CHECK(game.choice == choice_reset);
    run(game, 1);
    run(game, 1, "d");
    CHECK(game.choice == choice_restart);
    run(game, 1);
    run(game, 1, "d");
    CHECK(game.choice == choice_language && ! game.english);
    for(bool english : { true, false, true })
    {
        run(game, 1);
        run(game, 1, "a");
        CHECK(game.screen == Screen::paused && game.english == english);
    }
    run(game, 1);
    run(game, 1, "u");
    // Restarting asks first: no and B lead back, up and down stay with the question
    game.world.in_well = false;
    for(const char* refusal : { "a", "b" })
    {
        run(game, 1);
        run(game, 1, "a");
        CHECK(game.screen == Screen::paused && game.choice == choice_no);
        run(game, 1);
        run(game, 1, refusal);
        CHECK(game.screen == Screen::paused && game.choice == choice_restart && ! game.world.in_well);
    }
    run(game, 1);
    run(game, 1, "a");
    for(int choice : { choice_yes, choice_no, choice_yes })
    {
        run(game, 1);
        run(game, 1, "d");
        CHECK(game.choice == choice);
    }
    run(game, 1);
    run(game, 1, "a");
    CHECK(game.screen == Screen::playing && game.world.in_well && game.english);
    game.world.finished = true;
    run(game, 1);
    CHECK(game.screen == Screen::ending && game.english);
}

static void test_a_title_left_alone_tells_the_story()
{
    static Game game;
    run(game, title_idle_frames - 1);
    CHECK(game.screen == Screen::title);
    run(game, 1, "l");
    run(game, title_idle_frames - 1);
    CHECK(game.screen == Screen::title);
    run(game, 1);
    CHECK(game.screen == Screen::story);
    CHECK(game.story_picture() == 0 && game.story_fade() == story_fade_frames);

    // The three pictures, then the fall
    for(int picture = 0; picture <= story_fall; ++picture)
    {
        const int frames = picture == story_fall ? story_fall_frames : story_picture_frames;
        CHECK(! game.story_shown());
        run(game, story_fade_frames);
        CHECK(game.story_picture() == picture && ! game.story_fade());
        CHECK(game.story_shown() == story_fade_frames);
        run(game, frames - story_fade_frames - 1);
        CHECK(game.story_picture() == picture && game.story_fade() == story_fade_frames);
        run(game, 1);
    }

    CHECK(game.screen == Screen::playing);
    CHECK(game.world.in_well);
}

static void test_a_run_in_the_well_opens_at_once_and_after_the_story_from_black()
{
    static Game game;
    const World& world = game.world;
    run(game, title_idle_frames + story_fall * story_picture_frames + story_fall_frames);
    CHECK(world.in_well && world.opening == well_dark_frames + well_open_frames);
    run(game, well_dark_frames, "u");
    CHECK(world.opening == well_open_frames && world.fade() == fade_frames);
    CHECK(world.player.position.y == well_y * unit);
    run(game, fade_frames + 5, "u");
    CHECK(! world.fade() && world.player.position.y < well_y * unit);
    run(game, well_open_frames - fade_frames - 5);
    CHECK(! world.opening && world.in_well);

    // From the title, out of the story and by the restart of the menu
    game = Game();
    run(game, 1, "s");
    CHECK(world.in_well && world.opening == well_open_frames && world.keys == 1);
    run(game, fade_frames + 5, "u");
    CHECK(! world.fade() && world.player.position.y < well_y * unit);
    game = Game();
    run(game, title_idle_frames + 30);
    run(game, 1, "s");
    CHECK(world.in_well && world.opening == well_open_frames);
    run(game, fade_frames + 1);
    game.world.keys = 0;
    run(game, 1, "s");
    run(game, 1);
    game.choice = choice_yes;
    run(game, 1, "a");
    CHECK(game.screen == Screen::playing && world.in_well && world.opening == well_open_frames && world.keys == 1);

    // Out before it is all open: the first room shows at once
    for(int i = 0; i < 400 && world.in_well; ++i) run(game, 1, "u");
    CHECK(! world.in_well && ! world.opening);
}

static void test_the_well_holds_the_player_until_the_door()
{
    static World world;
    world.start_in_well(3);
    CHECK(world.in_well && ! world.armed() && ! world.combat());

    // Neither its wall nor the staff button lets go
    for(const char* keys : { "l", "ld", "d", "rd", "r", "ru", "a", "lu" })
    {
        run(world, 200, keys);
        const int x = world.player.position.x / unit - well_x;
        const int y = world.player.position.y / unit - well_y;
        CHECK(world.in_well && x * x + y * y <= well_radius * well_radius);
        CHECK(world.staffs_held() == 0 && ! world.staffs[0].standing);
    }

    run(world, 30, "b");
    CHECK(world.player.since_swing < 30 && ! world.shots[0].alive);

    for(int i = 0; i < room_count; ++i)
    {
        CHECK(world.on_map(i) == (i == start_room));
    }

    // The blocks beside the stairs stand in the way
    CHECK(world.is_free(body_at({ well_x * unit, 45 * unit }, player_half_width, player_half_height)));
    CHECK(! world.is_free(body_at({ 145 * unit, 45 * unit }, player_half_width, player_half_height)));
    CHECK(! world.is_free(body_at({ 175 * unit, 45 * unit }, player_half_width, player_half_height)));

    // Also when the reset comes while the picture already fades out
    world.player.position = { well_x * unit, (well_door + 1) * unit };
    run(world, 2, "u");
    CHECK(world.fade());
    world.reset_room();
    run(world, 2 * fade_frames);
    CHECK(world.in_well && ! world.fade());

    world.reset_room();
    CHECK(world.in_well && world.player.position.x == well_x * unit && world.player.position.y == well_y * unit);
    for(int i = 0; i < 300 && (world.in_well || world.fade()); ++i)
    {
        run(world, 1, "u");
    }

    CHECK(! world.in_well && ! world.fade() && world.player.position.y > 145 * unit);
    CHECK(world.room == start_room && world.waiting);
    CHECK(world.staffs[0].standing && world.staffs_owned == 1 && ! world.armed());
    CHECK(world.staffs[0].position.x == 160 * unit && world.staffs[0].position.y == 82 * unit);
    CHECK(world.is_free(body_at(world.player.position, player_half_width, player_half_height)));
}

static void test_the_time_in_the_well_draws_the_floor()
{
    static World first;
    static World second;
    int same = 0;

    for(int wait = 1; wait <= 10; ++wait)
    {
        first.start_in_well(3);
        second.start_in_well(3);
        run(second, fade_frames + wait);
        run(first, 200, "u");
        run(second, 200, "u");
        CHECK(! first.in_well && ! second.in_well);
        bool equal = true;

        for(int i = 0; i < room_count; ++i)
        {
            equal &= first.floor.rooms[i].x == second.floor.rooms[i].x && first.floor.rooms[i].y == second.floor.rooms[i].y;
        }

        same += equal;
    }

    CHECK(same < 3);
}

static void test_a_death_starts_in_the_first_room()
{
    static World world;
    world.start_in_well(5);
    run(world, 200, "u");
    world.player.half_hearts = 0;
    world.player.dead = 1;
    run(world, death_frames + 1);
    CHECK(! world.in_well && world.room == start_room && world.armed());
}

static void test_the_staff_of_the_first_room_is_marked_until_it_is_taken()
{
    static World world;
    world.start_in_well(3);
    CHECK(! world.staff_marked);
    for(int i = 0; i < 300 && (world.in_well || world.fade()); ++i) run(world, 1, "u");
    CHECK(! world.in_well && world.staff_marked);
    world.player.position = world.staffs[0].position;
    run(world, take_frames - 1, "a");
    CHECK(world.staff_marked);
    run(world, 1, "a");
    CHECK(world.armed() && ! world.staff_marked);
    run(world, 1);
    run(world, 1, "a");
    CHECK(! world.staffs_held() && ! world.staff_marked);
}

static void test_leaving_the_first_room_ends_the_mark()
{
    static World world;
    world.start_in_well(3);
    for(int i = 0; i < 300 && (world.in_well || world.fade()); ++i) run(world, 1, "u");
    CHECK(world.staff_marked);
    world.enter(1, Side::down);
    CHECK(! world.staff_marked);
}

static void test_the_fall_darkens_after_two_seconds()
{
    CHECK(story_fall_frames - story_dusk_frames == 2 * 60);
    static Game game;
    run(game, title_idle_frames + story_fall * story_picture_frames + story_fade_frames);

    for(int i = story_fade_frames; i < story_fall_frames - story_dusk_frames; ++i)
    {
        CHECK(game.story_picture() == story_fall && ! game.story_fade());
        run(game, 1);
    }

    int before = 0;

    for(int i = 0; i < story_dusk_frames - 1; ++i)
    {
        CHECK(game.story_fade() - before == 0 || game.story_fade() - before == 1);
        before = game.story_fade();
        run(game, 1);
    }

    CHECK(game.screen == Screen::story && game.story_fade() == story_fade_frames);
    run(game, 1);
    CHECK(game.world.in_well && game.world.fade() == fade_frames);
    run(game, well_dark_frames + fade_frames);
    CHECK(game.world.in_well && ! game.world.fade());
}

static void test_the_breaking_ground_shakes_once()
{
    CHECK(story_shake_start - story_fade_frames == 60);
    static Game game;
    run(game, title_idle_frames);

    for(int i = 0; i < story_fall * story_picture_frames + story_fall_frames; ++i)
    {
        const int since = i - story_break * story_picture_frames - story_shake_start;
        const bool shakes = since >= 0 && since < story_shake_frames;
        CHECK(game.story_shake() == (shakes ? story_shake_frames - since : 0));
        run(game, 1);
    }
}

static void test_start_skips_the_story()
{
    static Game game;
    run(game, title_idle_frames);
    run(game, story_picture_frames + 30);
    CHECK(game.screen == Screen::story);
    run(game, 1, "s");
    CHECK(game.screen == Screen::playing && game.world.in_well);

    game = ending();
    run(game, ending_choice_frames + 1);
    run(game, 1, "s");
    CHECK(game.screen == Screen::title);
    run(game, title_idle_frames);
    CHECK(game.screen == Screen::story && game.story_picture() == 0);
}

static void test_confirming_the_pause_does_not_set_the_staff()
{
    static Game game;
    run(game, 1, "s");
    game.world.start(1);
    run(game, 1);
    run(game, 1, "s");
    run(game, 1);
    CHECK(game.screen == Screen::paused);
    run(game, 5, "a");
    CHECK(game.screen == Screen::playing);
    run(game, 2 * fade_frames, "a");
    CHECK(game.world.staffs_held() == 1);
    run(game, 1);
    run(game, 1, "a");
    CHECK(game.world.staffs_held() == 0);
}

// --- sounds

static int heard(World& world, int frames, unsigned event)
{
    int count = 0;
    for(int i = 0; i < frames; ++i)
    {
        world.step(Input());
        count += (world.events & event) != 0;
    }
    return count;
}

static void test_enemies_are_heard_now_and_then()
{
    World world = arena();
    world.player.half_hearts = 100000;
    put_zombie(world, at(250, 140)).hit_points = 100000;
    const int groans = heard(world, 40 * 60, event_enemy_idle);
    CHECK(groans >= 5 && groans <= 11);
    world.enemies[0].kind = EnemyKind::slimelet;
    const int blubs = heard(world, 40 * 60, event_slimelet_idle);
    CHECK(blubs >= 9 && blubs <= 21);
    world.enemies[0] = Enemy();
    CHECK(heard(world, 20 * 60, event_enemy_idle | event_slimelet_idle) == 0);
}

static void test_every_hit_on_the_player_is_heard()
{
    World world = arena();
    world.player.half_hearts = 100;
    put_zombie(world, world.player.position).hit_points = 100000;
    int before = world.player.half_hearts;
    int hits = 0;
    for(int i = 0; i < 10 * 60; ++i)
    {
        world.step(Input());
        const bool hit = world.player.half_hearts < before;
        before = world.player.half_hearts;
        hits += hit;
        CHECK(hit == ((world.events & event_player_hurt) != 0));
    }
    CHECK(hits > 5);
}

static void test_a_drop_the_exit_and_the_charged_staff_are_heard()
{
    World world = around(3);
    world.enter(0, Side::down);
    kill_all(world);
    // Two frames later, as death and drop together take longer than one
    CHECK(! (world.events & event_item_drops));
    run(world, 2);
    CHECK(world.events & event_item_drops);
    World fight = boss_fight();
    fight.step(Input());
    put_deadly_shot(fight, fight.boss.position);
    fight.step(Input());
    CHECK(fight.events & event_exit_appears);
    World alone = arena();
    alone.staffs_owned = 0;
    alone.recharge = 5;
    CHECK(heard(alone, 10, event_staff_charged) == 1);
}

static void test_the_boss_and_the_returning_staff_are_heard_on_the_way_in()
{
    World world;
    world.step(Input());
    world.staffs[0].standing = true;
    world.events = 0;
    world.enter(world.floor.boss, Side::left);
    CHECK(world.events & event_boss_appears);
    CHECK(world.events & event_pickup);
}

// Down through the door at the lower edge of the first room
static void go_down(World& world)
{
    world.player.position = at(160, 150);
    for(int i = 0; i < 200 && (! world.in_well || world.fade()); ++i)
    {
        run(world, 1, "d");
        CHECK(! (world.events & event_door_closes));
    }
}

static void go_up(World& world)
{
    for(int i = 0; i < 300 && (world.in_well || world.fade()); ++i) run(world, 1, "u");
}

static void test_the_first_room_leads_back_into_the_well()
{
    World world(1);
    world.start_in_well(3);
    go_up(world);
    CHECK(world.door(Side::down) == DoorState::open);
    const Floor laid = world.floor;
    world.keys = 5;
    world.items = bit(Item::bean);
    world.stats = stats_of(world.items);
    world.carried = PickupKind::herbs;
    world.player.half_hearts = 1;

    // Before the wave of the first room and once it is won
    for(int times = 0; times < 2; ++times)
    {
        go_down(world);
        CHECK(world.in_well && ! world.fade() && ! world.armed() && ! world.combat());
        const int y = world.player.position.y / unit;
        CHECK(world.player.position.x == well_x * unit && y > well_door && y < 60);
        run(world, 1, "x");
        CHECK(world.carried == PickupKind::herbs);
        run(world, 200, "d");
        CHECK(world.in_well);
        go_up(world);
        CHECK(! world.in_well && world.room == start_room && world.player.position.y > 145 * unit);
        CHECK(world.staffs_held() == 1 && world.armed() && world.keys == 5 && world.items == bit(Item::bean));
        CHECK(world.player.half_hearts == 1 && world.carried == PickupKind::herbs);
        for(int i = 0; i < room_count; ++i) CHECK(world.floor.rooms[i].layout == laid.rooms[i].layout && world.floor.rooms[i].x == laid.rooms[i].x);
        CHECK(world.waiting == ! times);
        world.kill_all();
        run(world, 1);
    }

    CHECK(world.floor.rooms[start_room].cleared);
}

static void test_the_way_into_the_well_is_shut_in_a_fight_and_only_in_the_first_room()
{
    World world(1);
    world.countdown = 60;
    CHECK(world.waiting && world.door(Side::down) == DoorState::closed);
    world.player.position = at(160, 150);
    run(world, 50, "d");
    CHECK(! world.in_well && ! world.fade());

    World elsewhere(1);
    for(int i = 1; i < room_count; ++i)
    {
        elsewhere.enter(i, Side::up);
        CHECK((elsewhere.door(Side::down) != DoorState::none) ==
              (elsewhere.floor.rooms[i].next[int(Side::down)] >= 0 || (i == elsewhere.floor.boss && elsewhere.floor.exit == Side::down)));
    }
}

static void test_a_due_reward_stays_out_of_the_next_room()
{
    World world = around(3);
    world.enter(0, Side::down);
    kill_all(world);
    world.start_in_well(1);
    CHECK(heard(world, 10, event_item_drops) == 0);
}

static void test_the_well_keeps_the_run_after_a_jump_of_the_debug_menu()
{
    for(bool boss : { false, true })
    {
        World world(1);
        world.start_in_well(3);
        run(world, fade_frames + 1);
        if(boss) world.go_to_boss();
        else world.go_to_floor(0);
        run(world, 2 * fade_frames);
        if(boss) world.enter(start_room, Side::up);
        world.keys = 7;
        world.items = bit(Item::feather);
        go_down(world);
        CHECK(world.in_well);
        go_up(world);
        CHECK(! world.in_well && world.keys == 7 && world.items == bit(Item::feather));
    }
}

int main()
{
    test_player_walks_and_keeps_the_facing_while_its_direction_is_held();
    test_a_diagonal_walk_moves_both_axes_in_the_same_frames();
    test_a_diagonal_walk_along_a_wall_is_as_fast_beside_as_below_it();
    test_the_player_glides_around_a_corner_it_hardly_touches();
    test_a_hit_throws_the_player_back();
    test_a_room_entered_anew_ends_the_throw();
    test_the_walk_starts_with_its_first_step_and_follows_the_speed();
    test_player_stays_inside_every_room();
    test_holding_shoot_fixes_the_direction_and_keeps_the_rate();
    test_shots_fly_along_a_wall_the_player_stands_at();
    test_walking_through_a_door_leads_to_the_next_room();
    test_every_door_and_middle_can_be_reached();
    test_enemies_get_from_anywhere_to_anywhere();
    test_enemies_do_not_flicker_between_two_facings();
    test_enemies_on_one_way_do_not_hold_each_other_up();
    test_only_the_player_fits_through_narrow_gaps();
    test_a_player_inside_the_boss_hits_it_in_every_direction();
    test_a_shot_pushes_and_a_strike_throws_an_enemy_away();
    test_a_zombie_groans_after_four_seconds_at_the_earliest();
    test_the_last_exit_leads_into_the_courtyard();
    test_the_courtyard_fades_to_white_and_ends_the_run();
    test_the_figure_of_the_ending_shoots_for_a_second();
    test_the_figure_of_the_ending_has_a_staff_even_if_the_last_one_broke();
    test_the_ending_offers_the_title_after_three_seconds();
    test_the_courtyard_knows_no_pause();
    test_a_wave_closes_the_doors_until_its_last_enemy_dies();
    test_a_hit_costs_half_a_heart_and_protects_for_a_while();
    test_shots_wear_a_zombie_down();
    test_an_enemy_right_at_the_player_can_be_shot();
    test_half_of_the_waves_have_one_costly_enemy_drawn_from_those_of_the_floor();
    test_more_waves_wear_a_colour_on_every_floor();
    test_yellow_enemies_ratlings_and_spiderlings_share_the_fast_pace();
    test_a_red_enemy_costs_a_full_heart();
    test_another_one_stands_up_where_a_blue_enemy_died();
    test_one_that_stands_up_in_the_door_still_comes_in();
    test_a_mage_shoots_at_the_player_or_the_nearer_staff();
    test_a_spider_keeps_its_distance_and_faces_its_target();
    test_a_spider_against_a_wall_keeps_spitting();
    test_a_spider_beside_a_wall_hits_whoever_stands_above_it();
    test_a_spider_takes_its_whole_time_before_the_first_spit();
    test_a_spider_spits_poison_only_from_near();
    test_an_alchemist_throws_a_cauldron_to_where_its_target_stood();
    test_the_shots_of_a_cauldron_fly_unevenly();
    test_the_shots_of_a_cauldron_hurt_and_burn();
    test_an_alchemist_walks_up_to_its_target_and_throws_at_a_pace();
    test_a_thrower_throws_a_bone_to_one_side();
    test_a_bone_curves_into_whoever_stands_still();
    test_a_bone_turns_back_to_whoever_is_behind_it_and_ends_after_four_seconds();
    test_a_bone_flies_on_through_whoever_cannot_be_hurt();
    test_a_thrower_throws_at_a_nearer_staff();
    test_a_thrower_throws_again_a_second_after_its_bone_is_gone();
    test_only_high_obstacles_stop_enemy_shots();
    test_the_one_after_a_blue_mage_does_not_shoot_at_once();
    test_the_shots_of_a_beaten_wave_vanish();
    test_skeletons_spiders_and_alchemists_have_their_own_voice();
    test_the_player_does_not_shoot_while_the_staff_stands();
    test_the_staff_shoots_at_enemies_in_any_direction();
    test_holding_the_button_takes_the_staff_back();
    test_walking_away_cancels_taking_the_staff_back();
    test_the_staff_shoots_at_the_players_rate();
    test_the_staff_blocks_nobody();
    test_the_player_does_not_shoot_while_the_staff_is_broken();
    test_leaving_the_room_brings_the_staff_back();
    test_enemies_attack_the_nearer_staff_until_it_breaks();
    test_enemy_shots_hit_the_staff();
    test_the_sword_strikes_in_front_only();
    test_the_sword_keeps_its_pace();
    test_the_sword_hits_everyone_and_throws_them_back();
    test_the_sword_hurts_the_boss_and_can_beat_it();
    test_a_shot_starts_in_the_figure();
    test_the_sword_hits_an_enemy_in_the_door();
    test_an_obstacle_stops_the_sword();
    test_hearts_heal_only_the_wounded();
    test_the_boss_closes_the_door_and_fights();
    test_the_boss_attacks_at_a_fixed_interval();
    test_every_boss_attack_has_its_size();
    test_the_boss_is_heard_again_and_again();
    test_a_hit_sounds_like_an_impact();
    test_boss_shots_hurt_the_player();
    test_shots_do_not_push_the_boss();
    test_the_boss_takes_its_slimelets_and_shots_along();
    test_death_starts_a_new_run();
    test_a_title_left_alone_tells_the_story();
    test_the_fall_darkens_after_two_seconds();
    test_the_breaking_ground_shakes_once();
    test_start_skips_the_story();
    test_a_run_in_the_well_opens_at_once_and_after_the_story_from_black();
    test_the_well_holds_the_player_until_the_door();
    test_the_time_in_the_well_draws_the_floor();
    test_the_staff_of_the_first_room_is_marked_until_it_is_taken();
    test_leaving_the_first_room_ends_the_mark();
    test_a_death_starts_in_the_first_room();
    test_confirming_the_pause_does_not_set_the_staff();
    test_the_screens_follow_the_start_button();
    test_enemies_are_heard_now_and_then();
    test_every_hit_on_the_player_is_heard();
    test_a_drop_the_exit_and_the_charged_staff_are_heard();
    test_the_boss_and_the_returning_staff_are_heard_on_the_way_in();
    test_the_first_room_leads_back_into_the_well();
    test_the_way_into_the_well_is_shut_in_a_fight_and_only_in_the_first_room();
    test_a_due_reward_stays_out_of_the_next_room();
    test_the_well_keeps_the_run_after_a_jump_of_the_debug_menu();
    return report();
}
