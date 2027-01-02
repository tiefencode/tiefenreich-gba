#include "support.h"

#include <bit>

// What makes every run different: the floor, keys, chests, items and further staffs

static constexpr int seeds = 1000;

static int behind(const World& world, int room, Side side)
{
    return world.floor.rooms[room].next[int(side)];
}

static World with(Items items)
{
    World world = arena();
    world.items = items;
    world.stats = stats_of(items);
    world.player.since_shot = world.stats.fire_interval;
    return world;
}

static Pickup& lay(World& world, PickupKind kind, Item item = Item())
{
    Pickup& pickup = world.floor.rooms[world.room].loot[0];
    pickup = { kind, item, world.player.position };
    return pickup;
}

static constexpr PickupKind one_use[] = { PickupKind::speed_book, PickupKind::range_book, PickupKind::damage_book,
                                          PickupKind::rate_book, PickupKind::herbs, PickupKind::glass_ball, PickupKind::cross };

static int count_loot(const World& world, PickupKind kind)
{
    int count = 0;
    for(const Pickup& pickup : world.floor.rooms[world.room].loot) count += pickup.kind == kind;
    return count;
}

// --- floor

static void test_the_depths_hold_the_originals_rooms()
{
    for(unsigned seed = 1; seed <= seeds; ++seed)
    {
        const World world(seed);
        int seen[layout_count] = {};
        for(const Room& room : world.floor.rooms) ++seen[room.layout];
        CHECK(world.floor.rooms[start_room].layout == start_layout && seen[start_layout] == 1);
        CHECK(world.floor.count == room_count);
        CHECK(world.floor.rooms[world.floor.boss].layout == boss_layout && seen[boss_layout] == 1);
        int items = 0;
        int chests = 0;
        for(int layout = start_layout + 1; layout < boss_layout; ++layout)
        {
            if(room_layouts[layout].level) { CHECK(! seen[layout]); continue; }
            CHECK(seen[layout] == 1 || (seen[layout] == 2 && ! room_layouts[layout].item));
            items += room_layouts[layout].item ? seen[layout] : 0;
            chests += room_layouts[layout].chest >= 0 ? seen[layout] : 0;
        }
        CHECK(items == 2);
        CHECK(chests == 3);
    }
}

static void test_every_other_floor_holds_eight_different_rooms_of_its_own()
{
    for(int level = 1; level < level_count; ++level)
    {
        int seen[layout_count] = {};
        for(unsigned seed = 1; seed <= seeds; ++seed)
        {
            Floor floor;
            Random random(seed);
            lay_out(floor, level, random);
            CHECK(floor.count == 8);
            int items = 0;
            int chests = 0;
            unsigned long long here = 0;
            for(int i = 0; i < floor.count; ++i)
            {
                const int layout = floor.rooms[i].layout;
                CHECK(! (here & 1ull << layout));
                here |= 1ull << layout;
                ++seen[layout];
                CHECK((i == floor.boss) == (layout == boss_layout));
                CHECK(i == floor.boss || room_layouts[layout].level == level);
                items += room_layouts[layout].item;
                chests += room_layouts[layout].chest >= 0;
            }
            // Every run starts in the same room
            CHECK(seen[floor.rooms[start_room].layout] == int(seed));
            CHECK(items == 2);
            CHECK(chests == 2);
        }
        // Every room of the floor comes up in some run
        for(int layout = 0; layout < layout_count; ++layout) CHECK(room_layouts[layout].level != level || seen[layout]);
    }
}

static void test_every_floor_hangs_together()
{
    for(unsigned seed = 1; seed <= unsigned(seeds * level_count); ++seed)
    {
        Floor floor;
        Random random(seed);
        lay_out(floor, int(seed) % level_count, random);
        const int room_count = floor.count;
        const int boss_room = floor.boss;
        int distance[game::room_count];
        for(int i = 0; i < room_count; ++i) distance[i] = i == start_room ? 0 : 1000;
        for(int round = 0; round < room_count; ++round)
        {
            for(int own = 0; own < room_count; ++own)
            {
                for(int next : floor.rooms[own].next)
                {
                    if(next >= 0 && distance[next] > distance[own] + 1) distance[next] = distance[own] + 1;
                }
            }
        }
        // The well the player came from lies there
        CHECK(floor.rooms[start_room].next[int(Side::down)] < 0);
        int left = 0, right = 0, top = 0, bottom = 0;
        for(int i = 0; i < room_count; ++i)
        {
            const Room& room = floor.rooms[i];
            CHECK(distance[i] < room_count);
            left = room.x < left ? room.x : left;
            right = room.x > right ? room.x : right;
            top = room.y < top ? room.y : top;
            bottom = room.y > bottom ? room.y : bottom;
            for(int j = 0; j < room_count; ++j)
            {
                const Room& other = floor.rooms[j];
                CHECK(i == j || room.x != other.x || room.y != other.y);
                for(Side side : sides)
                {
                    const Vec out = outwards(side);
                    const bool beside = room.x + out.x == other.x && room.y + out.y == other.y;
                    CHECK((room.next[int(side)] == j) == beside);
                }
            }
        }
        CHECK(right - left < floor_width);
        CHECK(bottom - top < floor_height);
        const Room& boss = floor.rooms[boss_room];
        int neighbours = 0;
        for(int next : boss.next) neighbours += next >= 0;
        CHECK(neighbours == 1);
        CHECK(boss.next[int(floor.exit)] < 0);
        for(int i = 0; i < room_count; ++i)
        {
            const Room& room = floor.rooms[i];
            const bool item = room_layouts[room.layout].item;
            int doors = 0;
            for(int next : room.next)
            {
                doors += next >= 0;
                CHECK(! item || next != boss_room);
            }
            CHECK(! item || doors == 1);
            CHECK(room.locked == item);
            // A dead end is nowhere farther away than the boss
            CHECK(doors > 1 || distance[i] <= distance[boss_room]);
        }
    }
}

static void test_floors_differ()
{
    int differ = 0;
    const World first(1);
    for(unsigned seed = 2; seed < 30; ++seed)
    {
        const World other(seed);
        bool same = true;
        for(int i = 0; i < room_count; ++i)
        {
            same = same && first.floor.rooms[i].x == other.floor.rooms[i].x && first.floor.rooms[i].y == other.floor.rooms[i].y;
        }
        differ += ! same;
    }
    CHECK(differ > 25);
}

static void test_the_first_room_has_a_wave_like_any_other()
{
    for(unsigned seed = 1; seed < 20; ++seed)
    {
        World world(seed);
        CHECK(world.room == start_room);
        CHECK(world.player.position.x == 160 * unit && world.player.position.y == 98 * unit);
        run(world, 200);
        CHECK(world.waiting && ! living(world));
        for(Side side : sides)
        {
            if(world.door(side) != DoorState::closed) continue;
            // Every door counts, as the player came through none
            World other = world;
            start_wave(other, side);
            CHECK(! other.waiting && other.wave_side == side);
        }
        kill_all(world);
        CHECK(world.floor.rooms[start_room].cleared);
    }
}

static void test_a_repeated_room_has_its_own_wave()
{
    World world = around(3);
    world.floor.rooms[1].layout = 3;
    world.floor.rooms[1].cleared = false;
    world.enter(0, Side::down);
    kill_all(world);
    world.enter(1, Side::down);
    CHECK(world.combat());
}

static void test_the_boss_rooms_exit_lies_where_the_floor_puts_it()
{
    World world = arena();
    CHECK(world.door(Side::up) == DoorState::exit);
    for(Side side : { Side::right, Side::down, Side::left }) CHECK(world.door(side) == DoorState::open);
}

// --- map

static void test_the_map_shows_visited_rooms_and_those_beside_them()
{
    World world(3);
    for(int i = 0; i < room_count; ++i)
    {
        bool beside = i == start_room;
        for(Side side : sides) beside |= behind(world, start_room, side) == i;
        CHECK(world.on_map(i) == beside);
        CHECK(world.left_in(i) == Left::nothing);
    }
}

static void test_the_map_marks_what_was_left_in_a_visited_room()
{
    for(PickupKind kind : { PickupKind::half_heart, PickupKind::heart, PickupKind::key, PickupKind::crystal, PickupKind::item, PickupKind::glass_ball })
    {
        World world = arena();
        CHECK(world.left_in(0) == Left::nothing);
        lay(world, kind);
        CHECK(world.left_in(0) == (kind == PickupKind::half_heart || kind == PickupKind::heart ? Left::heart : Left::thing));
        world.floor.rooms[0].visited = false;
        CHECK(world.left_in(0) == Left::nothing);
    }
    World world = around(chest_layout);
    world.enter(0, Side::down);
    for(Chest chest : { Chest::closed, Chest::locked, Chest::open, Chest::locked_open })
    {
        world.floor.rooms[0].chest = chest;
        CHECK(world.left_in(0) == (chest == Chest::closed || chest == Chest::locked ? Left::chest : Left::nothing));
    }

    // A heart goes before a chest, a chest before all else
    world.floor.rooms[0].chest = Chest::closed;
    world.floor.rooms[0].loot[0].kind = PickupKind::key;
    CHECK(world.left_in(0) == Left::chest);
    world.floor.rooms[0].loot[1].kind = PickupKind::heart;
    CHECK(world.left_in(0) == Left::heart);
}

// --- keys and rewards

static void test_a_run_starts_with_one_key_and_rooms_leave_some_by_chance()
{
    int first = 0;
    for(unsigned seed = 1; seed <= 200; ++seed)
    {
        CHECK(World(seed).keys == 1);
        World world = around(3, seed);
        world.enter(0, Side::down);
        kill_all(world);
        run(world, 2);
        first += count_loot(world, PickupKind::key);
    }
    CHECK(first > 20 && first < 60);
}

static void test_rewards_vary_and_stay_where_they_lie()
{
    int seen[int(PickupKind::cross) + 1] = {};
    for(unsigned seed = 1; seed <= 100; ++seed)
    {
        World world = around(3, seed);
        world.enter(0, Side::right);
        kill_all(world);
        run(world, 2);
        world.floor.rooms[1].layout = 1;
        world.floor.rooms[1].cleared = false;
        world.enter(1, Side::down);
        kill_all(world);
        run(world, 2);
        PickupKind kind = PickupKind::none;
        for(const Pickup& pickup : world.floor.rooms[1].loot) kind = pickup.kind != PickupKind::none ? pickup.kind : kind;
        ++seen[int(kind)];
        world.enter(0, Side::left);
        world.enter(1, Side::down);
        CHECK(kind == PickupKind::none || count_loot(world, kind) == 1);
    }
    for(int kind = 0; kind < int(PickupKind::item); ++kind) CHECK(seen[kind]);
    CHECK(! seen[int(PickupKind::item)]);
    int uses = 0;
    for(PickupKind kind : one_use) uses += seen[int(kind)];
    CHECK(uses && uses < 18);
}

static void test_a_key_opens_one_item_room_for_good()
{
    for(Side side : sides)
    {
        World world = around(start_layout);
        const int behind_it = behind(world, 0, side);
        world.floor.rooms[behind_it].locked = true;
        world.floor.rooms[0].cleared = true;
        const char* keys[] = { "u", "r", "d", "l" };
        world.enter(0, side);
        CHECK(world.door(side) == DoorState::locked);
        run(world, 100, keys[int(side)]);
        CHECK(world.room == 0);
        world.keys = 2;
        world.enter(0, side);
        CHECK(run_until(world, 100, keys[int(side)], [&]{ return world.room == behind_it; }));
        CHECK(world.keys == 1);
        world.enter(0, side);
        CHECK(world.door(side) == DoorState::open);
        // From inside, the door back is open
        world.floor.rooms[behind_it].locked = true;
        world.enter(behind_it, opposite(side));
        CHECK(world.door(opposite(side)) == DoorState::open);
    }
}

static void test_keys_are_counted()
{
    World world = arena();
    for(int i = 1; i <= 3; ++i)
    {
        lay(world, PickupKind::key);
        run(world, 1);
        CHECK(world.keys == i);
    }
}

// --- chests

// The player beside the chest, a step below it
static World at_chest(int layout, Chest chest, unsigned seed = 1)
{
    World world = around(layout, seed);
    world.floor.rooms[0].cleared = true;
    world.floor.rooms[0].chest = chest;
    world.enter(0, Side::down);
    const Rect& box = world.layout().obstacles[world.layout().chest].footprint;
    world.player.position = at(box.x + box.w / 2, box.y + box.h + player_half_height);
    return world;
}

static void test_a_closed_chest_opens_on_touch_and_stays_open()
{
    World world = at_chest(chest_layout, Chest::closed);
    run(world, 1);
    CHECK(world.floor.rooms[0].chest == Chest::open);
    CHECK(world.events & event_chest_opens);
    world.enter(1, Side::down);
    world.enter(0, Side::up);
    CHECK(world.floor.rooms[0].chest == Chest::open);
}

static void test_a_locked_chest_costs_a_key()
{
    World world = at_chest(chest_layout, Chest::locked);
    run(world, 5);
    CHECK(world.floor.rooms[0].chest == Chest::locked);
    world.keys = 2;
    run(world, 1);
    CHECK(world.floor.rooms[0].chest == Chest::locked_open);
    CHECK(world.keys == 1);
}

static void test_chests_and_locked_doors_open_at_any_speed()
{
    const unsigned fast = bit(Item::feather) | bit(Item::sneakers) | bit(Item::box) | bit(Item::music_box);
    for(const Stats& stats : { base, stats_of(bit(Item::feather)), stats_of(bit(Item::sneakers)), stats_of(fast), stats_of(bit(Item::bean)),
                               stats_of(bit(Item::bean) | fast), stats_of(0, { 30 }), stats_of(bit(Item::bean), { 30 }) })
    {
        // Every distance to start from, as the last step is the one that does not fit
        for(int away = 0; away < 4 * unit; away += 32)
        {
            World world = at_chest(chest_layout, Chest::closed);
            world.stats = stats;
            world.player.position.y += 6 * unit + away;
            CHECK(run_until(world, 60, "u", [&]{ return world.floor.rooms[0].chest == Chest::open; }));

            World door = around(start_layout);
            door.floor.rooms[0].cleared = true;
            door.floor.rooms[behind(door, 0, Side::up)].locked = true;
            door.keys = 1;
            door.enter(0, Side::up);
            door.stats = stats;
            door.player.position.y += 6 * unit + away;
            CHECK(run_until(door, 60, "u", [&]{ return ! door.keys; }));
        }
    }
}

static void test_chests_hold_what_their_kind_promises()
{
    int empty = 0, pairs = 0, uses[2] = {}, each[use_count] = {};
    for(unsigned seed = 1; seed <= 300; ++seed)
    {
        for(Chest chest : { Chest::closed, Chest::locked })
        {
            const bool locked = chest == Chest::locked;
            World world = at_chest(chest_layout, chest, seed);
            world.keys = 1;
            run(world, 1);
            const int found = max_loot - count_loot(world, PickupKind::none);
            int use = 0;
            for(int i = 0; i < use_count; ++i)
            {
                const int count = count_loot(world, one_use[i]);
                use += count;
                each[i] += count;
            }
            uses[locked] += use;
            CHECK(use <= 1 && (! use || found == 1));
            CHECK(! locked || found);
            CHECK(! count_loot(world, PickupKind::item));
            CHECK(found <= (locked ? 2 : 1));
            empty += ! locked && ! found;
            pairs += found == 2;
        }
    }
    CHECK(empty > 30 && empty < 100);
    // A one-use item comes first, and what it leaves is a pair half the time
    CHECK(pairs > 40 && pairs < 80);
    CHECK(uses[0] > 118 && uses[0] < 170 && uses[1] > 154 && uses[1] < 206);
    for(int count : each) CHECK(count > 30 && count < 82);
}

static void test_chests_and_their_contents_can_be_reached(Items items, int half_width, int half_height)
{
    for(int layout = 0; layout < layout_count; ++layout)
    {
        if(room_layouts[layout].chest < 0) continue;
        for(unsigned seed = 1; seed < 60; ++seed)
        {
            World world = around(layout, seed);
            world.floor.rooms[0].cleared = true;
            world.floor.rooms[0].chest = Chest::locked;
            world.enter(0, Side::down);
            const Vec door = world.player.position;
            const int count = find_walkable(world, door, half_width, half_height);
            const Rect& box = world.layout().obstacles[world.layout().chest].footprint;
            int beside = 0;
            for(int i = 0; i < count; ++i)
            {
                const Vec place = at(walkable[i] % grid_wide * 2, walkable[i] / grid_wide * 2);
                if(! overlaps(body_at(place, half_width + 2, half_height + 2), box)) continue;
                ++beside;
                world.player.position = place;
            }
            CHECK(beside > 5);
            world.keys = 1;
            world.stats = stats_of(items);
            for(const char* keys : { "u", "l", "r", "d" }) run(world, 2, keys);
            CHECK(world.floor.rooms[0].chest == Chest::locked_open);
            for(const Pickup& pickup : world.floor.rooms[0].loot)
            {
                if(pickup.kind == PickupKind::none) continue;
                bool reached = false;
                for(int i = 0; i < count; ++i)
                {
                    const Vec place = at(walkable[i] % grid_wide * 2, walkable[i] / grid_wide * 2);
                    reached |= overlaps(body_at(place, half_width, half_height), body_at(pickup.position, 6, 5));
                }
                CHECK(reached);
            }
        }
    }
}

// --- items

static void test_each_item_room_holds_another_item()
{
    Items seen = 0;
    for(unsigned seed = 1; seed <= 200; ++seed)
    {
        const World world(seed);
        Items here = 0;
        int count = 0;
        for(const Room& room : world.floor.rooms)
        {
            for(const Pickup& pickup : room.loot)
            {
                if(pickup.kind != PickupKind::item) continue;
                CHECK(room_layouts[room.layout].item);
                here |= bit(pickup.item);
                ++count;
            }
        }
        CHECK(count == 2);
        CHECK(here & (here - 1));
        seen |= here;
    }
    CHECK(seen == every_item);
}

static void test_items_are_drawn_evenly_from_those_left()
{
    Random random(1);
    int each[item_count] = {};
    const Items drawn = bit(Item::feather) | bit(Item::sneakers) | bit(Item::box);
    constexpr int expected = 1000;
    for(int i = 0; i < expected * (item_count - 3); ++i) ++each[int(draw_item(drawn, random))];
    for(int i = 0; i < item_count; ++i)
    {
        CHECK(drawn & bit(Item(i)) ? ! each[i] : std::abs(each[i] - expected) < expected / 5);
    }
    for(int i = 0; i < item_count; ++i) CHECK(draw_item(~bit(Item(i)), random) == Item(i));
}

static void test_half_of_the_chests_are_locked()
{
    int locked = 0;
    int chests = 0;
    for(unsigned seed = 1; seed <= seeds; ++seed)
    {
        const World world(seed);
        for(const Room& room : world.floor.rooms)
        {
            CHECK((room.chest != Chest::none) == (room_layouts[room.layout].chest >= 0));
            chests += room.chest != Chest::none;
            locked += room.chest == Chest::locked;
        }
    }
    CHECK(std::abs(2 * locked - chests) < chests / 10);
}

static void test_a_found_item_takes_effect_and_is_named_for_a_while()
{
    World world = arena();
    world.player.half_hearts = 3;
    lay(world, PickupKind::item, Item::dried_meat);
    run(world, 1);
    CHECK(world.items == bit(Item::dried_meat));
    CHECK(world.stats.half_hearts == base.half_hearts + 2);
    CHECK(world.player.half_hearts == 5);
    CHECK(world.found == Item::dried_meat && world.found_left > 0);
    run(world, found_frames);
    CHECK(! world.found_left);
    lay(world, PickupKind::item, Item::feather);
    const int before = world.player.position.x;
    run(world, 1);
    run(world, 10, "r");
    CHECK(world.player.position.x - before == 10 * stats_of(bit(Item::feather)).speed);
    CHECK(world.stats.speed > base.speed);
}

static void test_values_of_several_items_add_up()
{
    const Stats all = stats_of(bit(Item::box) | bit(Item::needle));
    const Stats box = stats_of(bit(Item::box));
    CHECK(box.damage == base.damage + 4 && box.speed == base.speed * 110 / 100);
    CHECK(all.damage == box.damage * 3 / 2);
    CHECK(all.range == base.range + 20 * unit);
    CHECK(all.fire_interval == 24);
    CHECK(stats_of(bit(Item::snake)).fire_interval == 2 * base.fire_interval);
    CHECK(stats_of(bit(Item::evil_spell)).speed == base.speed * 90 / 100);
    CHECK(stats_of(bit(Item::evil_spell) | bit(Item::feather)).speed == base.speed);
    const Stats music_box = stats_of(bit(Item::music_box));
    CHECK(music_box.damage == box.damage && music_box.speed == box.speed && music_box.range == box.range);
    CHECK(music_box.fire_interval == box.fire_interval && music_box.half_hearts == box.half_hearts);
    const Stats both = stats_of(bit(Item::box) | bit(Item::music_box));
    CHECK(both.damage == base.damage + 8 && both.fire_interval == 20 && both.half_hearts == base.half_hearts + 4);
}

static void test_the_snake_splits_a_shot_into_a_fan()
{
    World world = with(bit(Item::snake));
    run(world, 1, "r");
    run(world, 1, "b");
    CHECK(alive(world.shots) == 3);
    int up = 0, down = 0, straight = 0;
    for(const Shot& shot : world.shots)
    {
        if(! shot.alive) continue;
        CHECK(shot.velocity.x > 0);
        up += shot.velocity.y < 0;
        down += shot.velocity.y > 0;
        straight += ! shot.velocity.y;
    }
    CHECK(up == 1 && down == 1 && straight == 1);
    // 45 degrees apart, as in the original
    for(const Shot& shot : world.shots)
    {
        CHECK(! shot.velocity.y || std::abs(std::abs(shot.velocity.y) - shot.velocity.x) < shot_speed / 50);
    }
}

static void test_shots_keep_their_speed_whatever_the_fire_rate()
{
    for(Items items : { Items(0), bit(Item::box) })
    {
        World world = with(items);
        run(world, 1, "r");
        run(world, 1, "b");
        CHECK(world.shots[0].alive && world.shots[0].velocity.x == shot_speed);
    }
}

static void test_shots_bounce_off_high_obstacles()
{
    int tried = 0;
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        for(int i = 0; i < room_layouts[layout].obstacle_count; ++i)
        {
            const Obstacle& obstacle = room_layouts[layout].obstacles[i];
            if(obstacle.shoot_over) continue;
            World world = around(layout);
            world.floor.rooms[0].cleared = true;
            world.enter(0, Side::down);
            const Rect& box = obstacle.footprint;
            const Vec from = at(box.x - 12, box.y + box.h / 2);
            if(! world.is_free(body_at(from, 10, 4))) continue;
            world.stats = stats_of(bit(Item::ball));
            world.shots[0].alive = true;
            world.shots[0].position = from;
            world.shots[0].velocity = { shot_speed, 0 };
            // At its random angle it may soon meet the next obstacle
            bool back = false;
            for(int j = 0; j < 12; ++j) { run(world, 1); back |= world.shots[0].alive && world.shots[0].velocity.x < 0; }
            ++tried;
            CHECK(back);
        }
    }
    CHECK(tried > 5);
}

static void test_shots_bounce_off_walls_until_their_range_ends()
{
    World world = with(bit(Item::ball));
    world.player.position = at(playfield.x + playfield.w - 40, 90);
    run(world, 1, "r");
    run(world, 1, "b");
    CHECK(run_until(world, 60, "", [&]{ for(const Shot& shot : world.shots) { if(shot.alive && shot.velocity.x < 0) return true; } return false; }));
    CHECK(run_until(world, 100, "", [&]{ return ! alive(world.shots); }));
}

static void test_shots_bounce_off_at_a_random_angle()
{
    World world = with(bit(Item::ball));
    int up = 0, down = 0;
    for(const Vec velocity : { Vec{ shot_speed, 0 }, Vec{ shot_speed * 7 / 10, shot_speed * 7 / 10 },
                                Vec{ shot_speed * 98 / 100, shot_speed * 17 / 100 } })
    {
        int mirrored = 0;
        for(int i = 0; i < 200; ++i)
        {
            Shot& shot = world.shots[0];
            shot = Shot();
            shot.alive = true;
            shot.position = at(playfield.x + playfield.w - 20, 90);
            shot.velocity = velocity;
            CHECK(run_until(world, 30, "", [&]{ return shot.pressed > 0; }));
            CHECK(shot.velocity.x <= 0);
            const double speed = std::hypot(shot.velocity.x, shot.velocity.y);
            CHECK(speed > 0.95 * shot_speed && speed < 1.05 * shot_speed);
            up += shot.velocity.y < -unit / 4;
            down += shot.velocity.y > unit / 4;
            mirrored += shot.velocity.x == -velocity.x && shot.velocity.y == velocity.y;
        }
        CHECK(mirrored < 40);
    }
    CHECK(up > 50 && down > 50);
}

static void test_a_shot_flies_down_until_its_picture_meets_the_wall()
{
    World world = with(bit(Item::ball));
    Shot& shot = world.shots[0];
    shot.alive = true;
    shot.position = at(160, playfield.y + playfield.h - 30);
    shot.velocity = { 0, shot_speed };
    CHECK(run_until(world, 60, "", [&]{ return shot.pressed > 0; }));
    const int gap = playfield.y + playfield.h - (shot.position.y / unit - orb_height + orb_radius);
    CHECK(gap >= 0 && gap <= shot_speed / unit + 1);
}

static void test_a_bounce_presses_a_shot_flat_for_a_moment()
{
    World world = with(bit(Item::ball));
    const auto bounce = [&](const Vec& from, const Vec& velocity)
    {
        Shot& shot = world.shots[0];
        shot = Shot();
        shot.alive = true;
        shot.position = from;
        shot.velocity = velocity;
        run(world, 2);
        CHECK(! shot.pressed);
        CHECK(run_until(world, 30, "", [&]{ return shot.pressed > 0; }));
        const bool upright = shot.pressed_upright;
        CHECK(run_until(world, pressed_frames, "", [&]{ return ! shot.pressed; }));
        CHECK(shot.alive);
        return upright;
    };
    CHECK(bounce(at(playfield.x + playfield.w - 30, 90), { shot_speed, 0 }));
    CHECK(! bounce(at(160, playfield.y + 30), { 0, -shot_speed }));
}

// The places in a room where the player fits before growing, and whether a grown one does, too
template<typename Check>
static void each_place(const Check& check)
{
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        World world = around(layout);
        world.floor.rooms[0].cleared = true;
        world.enter(0, Side::down);
        const int count = find_walkable(world, world.player.position, player_half_width, player_half_height);
        world.items = bit(Item::bean);
        world.stats = stats_of(world.items);
        for(int i = 0; i < count; i += 3)
        {
            world.player.position = at(walkable[i] % grid_wide * 2, walkable[i] / grid_wide * 2);
            check(world, world.is_free(body_at(world.player.position, enemy_walk_half_width, enemy_walk_half_height)));
        }
    }
}

static void test_a_grown_player_fits_only_where_enemies_do()
{
    int stopped = 0;
    each_place([&](World world, bool roomy)
    {
        if(! roomy) return;
        World small = world;
        small.stats = stats_of(0);
        for(const char* keys : { "l", "r", "u", "d" })
        {
            World grown = world;
            World slim = small;
            // A crate pushed on the way would change the room
            for(Standing& obstacle : grown.obstacles) obstacle.movable = false;
            for(Standing& obstacle : slim.obstacles) obstacle.movable = false;
            run(grown, 6, keys);
            run(slim, 6, keys);
            CHECK(grown.is_free(body_at(grown.player.position, enemy_walk_half_width, enemy_walk_half_height)));
            stopped += grown.player.position.x != slim.player.position.x || grown.player.position.y != slim.player.position.y;
        }
    });
    CHECK(stopped > 100);
}

static void test_a_grown_player_reaches_every_door()
{
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        World world = around(layout);
        world.floor.rooms[0].cleared = true;
        world.enter(0, Side::down);
        const int count = find_walkable(world, world.player.position, enemy_walk_half_width, enemy_walk_half_height);
        for(Side side : sides)
        {
            World other = around(layout);
            other.enter(0, side);
            const Vec inner = other.player.position;
            bool reached = false;
            for(int i = 0; i < count; ++i)
            {
                reached |= std::abs(walkable[i] % grid_wide * 2 - inner.x / unit) <= 2 &&
                           std::abs(walkable[i] / grid_wide * 2 - inner.y / unit) <= 2;
            }
            CHECK(reached);
        }
    }
}

static void test_who_grows_in_a_narrow_place_can_still_leave_it()
{
    int narrow = 0;
    each_place([&](World world, bool roomy)
    {
        if(roomy) return;
        ++narrow;
        for(const char* keys : { "l", "r", "u", "d" })
        {
            World grown = world;
            World slim = world;
            slim.stats.grown = false;
            run(grown, 1, keys);
            run(slim, 1, keys);
            CHECK(grown.player.position.x == slim.player.position.x && grown.player.position.y == slim.player.position.y);
        }
    });
    CHECK(narrow > 100);
}

static void test_bouncing_shots_stay_out_of_walls_and_high_obstacles()
{
    for(int layout = 0; layout < layout_count; ++layout)
    {
        World world = around(layout);
        world.floor.rooms[0].cleared = true;
        world.enter(0, Side::down);
        world.items = bit(Item::ball) | bit(Item::snake) | bit(Item::box) | (layout % 2 ? bit(Item::eel) : 0);
        world.stats = stats_of(world.items);
        for(int i = 0; i < 1200; ++i)
        {
            const char* keys[] = { "ub", "rb", "db", "lb", "u", "l", "r", "d" };
            if(world.room) break;
            world.step(pad(keys[(i / 45) % 8]));
            for(const Shot& shot : world.shots)
            {
                if(! shot.alive) continue;
                const Rect orb = body_at(shot.position, 2, 2);
                CHECK(orb.x >= playfield.x && orb.y >= playfield.y && orb.x + orb.w <= playfield.x + playfield.w &&
                      shot.position.y / unit - orb_height + orb_radius <= playfield.y + playfield.h);
            }
        }
    }
}

static void test_piercing_shots_hit_each_enemy_once()
{
    for(bool pierces : { false, true })
    {
        World world = with(pierces ? bit(Item::arrow) : 0);
        put_zombie(world, at(150, 96));
        world.enemies[1] = world.enemies[0];
        world.enemies[1].position = at(180, 96);
        run(world, 1, "r");
        run(world, 1, "b");
        run(world, 80);
        CHECK(world.enemies[0].hit_points == zombie_hit_points - base.damage);
        CHECK(world.enemies[1].hit_points == zombie_hit_points - (pierces ? base.damage : 0));
    }
}

static void test_the_chestnut_makes_some_shots_hit_harder()
{
    World world = with(bit(Item::chestnut));
    int harder = 0;
    int shots = 0;
    for(int i = 0; i < 300; ++i)
    {
        for(Shot& shot : world.shots) shot = Shot();
        world.player.since_shot = world.stats.fire_interval;
        world.step(pad("b"));
        ++shots;
        harder += world.shots[0].damage == harder_factor * base.damage;
        CHECK(world.shots[0].damage == base.damage || world.shots[0].damage == harder_factor * base.damage);
        CHECK(world.shots[0].harder == (world.shots[0].damage > base.damage));
    }
    CHECK(harder > shots / harder_chance / 2 && harder < shots * 2 / harder_chance);
}

// How far beside an enemy's hurtbox a shot flying up still hits it, in px
static int reach_of_a_shot(Items items, bool harder)
{
    int reach = 0;
    for(int beside = 0; beside < 20; ++beside)
    {
        World world = with(items);
        const Enemy& enemy = put_zombie(world, at(160, 60));
        const int hit_points = enemy.hit_points;
        world.shots[0].alive = true;
        world.shots[0].harder = harder;
        world.shots[0].damage = 1;
        world.shots[0].position = at(160 + beside, 90);
        world.shots[0].velocity = { 0, -shot_speed };
        for(int i = 0; i < 40 && world.shots[0].alive; ++i)
        {
            world.enemies[0].position = at(160, 60);
            world.step(Input());
        }
        reach = enemy.hit_points < hit_points ? beside : reach;
    }
    return reach;
}

static void test_the_frog_and_the_chestnut_hit_a_larger_area()
{
    const int plain = reach_of_a_shot(0, false);
    CHECK(plain > 0);
    CHECK(stats_of(bit(Item::frog)).swells && ! base.swells);
    CHECK(reach_of_a_shot(bit(Item::frog), false) == plain + 1);
    CHECK(reach_of_a_shot(0, true) == plain + 1);
    CHECK(reach_of_a_shot(bit(Item::frog), true) == plain + 2);
}

static void test_the_key_ring_holds_ten_keys()
{
    World world = arena();
    world.keys = 2;
    lay(world, PickupKind::item, Item::key_ring);
    run(world, 1);
    CHECK(world.keys == 12);
}

static void test_the_box_holds_one_to_three_things()
{
    int counts[package_most + 1] = {};
    for(unsigned seed = 1; seed <= 200; ++seed)
    {
        World world = arena(seed);
        // The room's reward stays
        world.floor.rooms[world.room].loot[1] = { PickupKind::key, Item(), at(30, 30) };
        lay(world, PickupKind::item, Item::package);
        run(world, 10);
        int count = -1;
        bool key = false;
        for(const Pickup& pickup : world.floor.rooms[world.room].loot)
        {
            count += pickup.kind != PickupKind::none;
            CHECK(pickup.kind <= PickupKind::crystal);
            key |= pickup.kind == PickupKind::key && pickup.position.x == 30 * unit && pickup.position.y == 30 * unit;
        }
        CHECK(key);
        CHECK(count >= 1 && count <= package_most);
        if(count >= 0) ++counts[count];
    }
    CHECK(counts[1] > 40 && counts[2] > 40 && counts[3] > 40);
}

static void test_the_juice_makes_fast_for_ten_new_rooms()
{
    const int top = 2 * base.speed;
    World world = arena();
    lay(world, PickupKind::item, Item::goblin_juice);
    run(world, 1);
    CHECK(world.stats.speed == top);
    // Other finds and books leave it as it is
    lay(world, PickupKind::item, Item::feather);
    run(world, 1);
    CHECK(world.stats.speed == top);
    for(int i = 0; i < juice_length; ++i)
    {
        CHECK(world.stats.speed == top);
        world.enter(0, Side::down);
        CHECK(world.stats.speed == top);
        world.floor.rooms[0].visited = false;
        world.enter(0, Side::down);
    }
    CHECK(world.stats.speed == stats_of(bit(Item::feather)).speed);
}

static void test_the_coin_buys_one_life()
{
    World world(3);
    for(Room& room : world.floor.rooms) room.cleared = true;
    world.items = bit(Item::ferry_coin) | bit(Item::bread);
    world.stats = stats_of(world.items);
    world.keys = 5;
    world.enter(2, Side::down);
    const auto die = [&]
    {
        world.player.half_hearts = 0;
        world.player.dead = 1;
        run(world, death_frames + 1);
        run(world, 2 * fade_frames);
        CHECK(! world.player.dead);
    };
    die();
    CHECK(world.room == start_room && world.items == bit(Item::bread) && world.keys == 5);
    CHECK(world.player.half_hearts == world.stats.half_hearts);
    CHECK(world.floor.rooms[2].visited);
    const int x = world.player.position.x;
    run(world, 5, "r");
    CHECK(world.player.position.x > x);
    die();
    CHECK(! world.items && world.keys == World(1).keys);
}

// Lets one shot fly to the right through an empty room and hands over its position in every frame
template<class See>
static int fly(Items items, const Vec& from, const See& see)
{
    World world = with(items);
    world.shots[0].alive = true;
    world.shots[0].position = from;
    world.shots[0].velocity = { shot_speed, 0 };
    int frames = 0;
    for(; frames < 400 && world.shots[0].alive; ++frames)
    {
        see(world.shots[0]);
        run(world, 1);
    }
    return frames;
}

static void test_the_eel_lets_shots_fly_in_waves()
{
    const Vec from = at(100, 90);
    int lowest = 0, highest = 0, far = 0, plain_far = 0, turns = 0, side = 0;
    Vec last = from;
    const int waved = fly(bit(Item::eel), from, [&](const Shot& shot)
    {
        const int aside = shot.position.y - from.y;
        lowest = std::min(lowest, aside);
        highest = std::max(highest, aside);
        if(aside && (aside > 0) != (side > 0)) { ++turns; side = aside; }
        // It flies the curve at the pace of any other shot
        const double step = std::hypot(shot.position.x - last.x, shot.position.y - last.y);
        CHECK((shot.position.x == from.x) || (step > shot_speed * 0.85 && step < shot_speed * 1.1));
        last = shot.position;
        far = shot.position.x - from.x;
    });
    const int plain = fly(0, from, [&](const Shot& shot)
    {
        CHECK(shot.position.y == from.y);
        plain_far = shot.position.x - from.x;
    });
    CHECK(std::abs(highest - wave_height * unit) < unit && std::abs(lowest + wave_height * unit) < unit);
    // Half a wave to each side
    CHECK(std::abs(turns - 2 * 100 / wave_length) <= 1);
    CHECK(std::abs(far - plain_far) < 3 * unit);
    CHECK(waved > plain * 5 / 4);
}

static void test_a_waving_shot_bounces_along_a_wall()
{
    // Along the lower wall the wave alone meets it; the shot turns there and does not stick to it
    const Vec from = at(60, playfield.y + playfield.h + orb_height - orb_radius - 5);
    int far = 0, still = 0, longest = 0;
    fly(bit(Item::eel) | bit(Item::ball), from, [&](const Shot& shot)
    {
        still = shot.position.x - from.x == far ? still + 1 : 0;
        longest = std::max(longest, still);
        far = shot.position.x - from.x;
    });
    CHECK(far > 80 * unit && longest <= 1);
}

static void test_the_evergreen_heart_heals_half_a_heart_a_minute()
{
    World world = arena();
    lay(world, PickupKind::item, Item::evergreen);
    run(world, 1);
    world.player.half_hearts = 2;
    run(world, regrowth_frames - 2);
    CHECK(world.player.half_hearts == 2);
    run(world, 2);
    CHECK(world.player.half_hearts == 3);
    run(world, regrowth_frames);
    CHECK(world.player.half_hearts == 4);
    world.player.half_hearts = world.stats.half_hearts;
    run(world, regrowth_frames + 1);
    CHECK(world.player.half_hearts == world.stats.half_hearts);

    World plain = arena();
    plain.player.half_hearts = 2;
    run(plain, regrowth_frames + 2);
    CHECK(plain.player.half_hearts == 2);
}

static void test_the_map_item_shows_every_room_and_makes_a_bit_faster()
{
    World world(3);
    world.items = bit(Item::map);
    for(int i = 0; i < room_count; ++i) CHECK(world.on_map(i) && world.left_in(i) == Left::nothing);
    CHECK(stats_of(bit(Item::map)).speed == base.speed * 115 / 100);
}

static void test_the_ring_wards_off_a_third_of_the_shots()
{
    for(Items items : { Items(0), bit(Item::ring) })
    {
        World world = with(items);
        int warded = 0;
        constexpr int tries = 900;
        for(int i = 0; i < tries; ++i)
        {
            world.player.half_hearts = 6;
            world.player.invulnerable = world.player.hurt = world.player.knockback = 0;
            world.player.position = at(160, 100);
            world.enemy_shots[0] = { true, false, at(160, 100), {}, 20, 20 };
            run(world, 1);
            const bool hurt = world.player.half_hearts < 6;
            CHECK(hurt != (world.enemy_shots[0].warded > 0) && hurt != world.enemy_shots[0].alive);
            if(! hurt)
            {
                ++warded;
                // It goes out where it was and no longer hurts
                const Vec stopped = world.enemy_shots[0].position;
                run(world, ward_frames - 1);
                CHECK(world.enemy_shots[0].alive && world.enemy_shots[0].position.x == stopped.x);
                run(world, 1);
                CHECK(! world.enemy_shots[0].alive && world.player.half_hearts == 6);
            }
        }
        CHECK(items ? std::abs(warded - tries / ward_chance) < 60 : ! warded);
    }
}

static World with_flying_eye()
{
    World world = with(bit(Item::eye));
    world.eye_flies = true;
    world.eye = Friend();
    world.eye.here = true;
    world.eye.target = -1;
    world.eye.position = at(100, 60);
    return world;
}

static void test_the_eye_keeps_shots_off_on_its_way_around_the_player()
{
    World world = with(bit(Item::eye));
    int left = 0, right = 0, up = 0, down = 0;
    for(int i = 0; i < orbit_frames; ++i)
    {
        world.player.half_hearts = 6;
        world.player.invulnerable = world.player.hurt = world.player.knockback = 0;
        world.player.position = at(160, 100);
        const Vec eye = world.orbiting();
        const int x = eye.x - at(160, 0).x, y = eye.y - at(0, 100 - orbit_middle).y;
        CHECK(std::abs(std::hypot(x, y) - orbit_radius * unit) < unit);
        left += x < -5 * unit; right += x > 5 * unit; up += y < -5 * unit; down += y > 5 * unit;
        world.enemy_shots[0] = { true, false, { eye.x, eye.y + shot_height * unit }, {}, 20, 20 };
        world.enemy_shots[1] = { true, true, { eye.x, eye.y + shot_height * unit }, {}, 20, 20 };
        run(world, 1);
        CHECK(world.enemy_shots[0].warded && world.player.half_hearts == 6);
        CHECK(world.enemy_shots[1].alive && ! world.enemy_shots[1].warded);
        world.enemy_shots[0] = world.enemy_shots[1] = EnemyShot();
    }
    CHECK(left > 50 && right > 50 && up > 50 && down > 50);

    // Away from the eye the player is hit as ever, and without it there is none
    for(Items items : { Items(0), bit(Item::eye) })
    {
        World other = with(items);
        const Vec eye = other.orbiting();
        const Vec from = items ? Vec{ 2 * other.player.position.x - eye.x, other.player.position.y } : Vec{ eye.x, eye.y + shot_height * unit };
        other.enemy_shots[0] = { true, false, from, {}, 20, 20 };
        run(other, 1);
        CHECK(! other.enemy_shots[0].warded);
    }
}

static void test_the_eye_flies_from_the_next_floor_on()
{
    World world(3);
    world.items = bit(Item::eye);
    CHECK(! world.eye_flies && ! world.eye.here);
    world.go_to_floor(1);
    CHECK(world.eye_flies && world.eye.here);
    run(world, 2 * fade_frames);
    const Vec eye = world.orbiting();
    world.enemy_shots[0] = { true, false, { eye.x, eye.y + shot_height * unit }, {}, 20, 20 };
    run(world, 1);
    CHECK(! world.enemy_shots[0].warded);
    world.start(4);
    CHECK(! world.eye_flies && ! world.eye.here);
    world.go_to_floor(1);
    CHECK(! world.eye_flies && ! world.eye.here);
}

static void test_the_flying_eye_strikes_an_enemy_twice_a_second()
{
    World world = with_flying_eye();
    put_zombie(world, at(220, 120));
    world.enemies[0].hit_points = 1000;
    int hits = 0, last = -1, before = 1000;
    for(int i = 0; i < 600; ++i)
    {
        world.player.half_hearts = 6;
        run(world, 1);
        const int points = world.enemies[0].hit_points;
        if(points == before) continue;
        CHECK(before - points == eye_damage && (last < 0 || i - last >= friend_hit_interval));
        last = i;
        before = points;
        ++hits;
    }
    CHECK(hits > 8);
}

static void test_friends_strike_the_boss()
{
    World world = with_flying_eye();
    world.boss.state = BossState::fighting;
    world.boss.position = at(160, 86);
    world.boss.hit_points = 1000;
    world.boss.clock = 1000;
    run(world, 200);
    CHECK(world.boss.hit_points < 1000);
}

static void test_friends_stay_near_the_player_when_there_is_nobody_to_fight()
{
    World world = with_flying_eye();
    world.player.position = at(260, 140);
    run(world, 900);
    CHECK(std::hypot(world.eye.position.x - world.player.position.x, world.eye.position.y - world.player.position.y) <= (friend_distance + 2) * unit);
    const Vec rests = world.eye.position;
    run(world, 30);
    CHECK(world.eye.position.x == rests.x && ! world.eye.moves);
}

static void test_the_skunk_comes_along_to_a_quarter_of_the_new_rooms()
{
    int came = 0, rooms = 0;
    for(unsigned seed = 1; seed <= 300; ++seed)
    {
        World world(seed);
        world.items = bit(Item::skunk);
        for(int i = 1; i < 5; ++i)
        {
            world.enter(i, Side::down);
            ++rooms;
            came += world.skunk.here;
            world.enter(i, Side::down);
            CHECK(! world.skunk.here);
        }
        World plain(seed);
        plain.enter(1, Side::down);
        CHECK(! plain.skunk.here);
    }
    CHECK(std::abs(came - rooms / skunk_chance) < rooms / 20);
}

static void test_a_reset_room_keeps_the_skunk()
{
    for(unsigned seed = 1; seed <= 40; ++seed)
    {
        World world(seed);
        world.items = bit(Item::skunk);
        world.enter(1, Side::down);
        const bool here = world.skunk.here;
        world.reset_room();
        run(world, 2 * fade_frames);
        CHECK(world.skunk.here == here);
    }
}

static void test_the_skunk_walks_around_obstacles_and_fights()
{
    int struck = 0;
    for(int layout = 0; layout < boss_layout; ++layout)
    {
        World world = around(layout);
        world.floor.rooms[0].cleared = true;
        world.enter(0, Side::down);
        world.items = bit(Item::skunk);
        world.skunk = Friend();
        world.skunk.here = true;
        world.skunk.target = -1;
        world.skunk.position = world.player.position;
        put_zombie(world, at(160, 40));
        world.enemies[0].hit_points = 100000;
        for(int i = 0; i < 900; ++i)
        {
            world.player.half_hearts = 6;
            run(world, 1);
            CHECK(world.is_free(body_at(world.skunk.position, skunk_half_width, skunk_half_height)));
        }
        const int lost = 100000 - world.enemies[0].hit_points;
        CHECK(lost % skunk_damage == 0);
        struck += lost > 0;
    }
    CHECK(struck >= boss_layout * 9 / 10);
}

static World holding(Items items)
{
    World world = with(items);
    world.player.facing = Side::right;
    return world;
}

static int circling(const World& world)
{
    int count = 0;
    for(const Shot& shot : world.shots) count += shot.alive && shot.circles;
    return count;
}

static void test_more_items_than_a_word_has_bits_can_be_found()
{
    static_assert(sizeof(Items) == 8 && std::popcount(every_item) == item_count);
    CHECK(bit(Item(40)) == Items(1) << 40);
}

static void test_the_wine_barrel_hits_hard_and_seldom()
{
    const Stats stats = stats_of(bit(Item::wine_barrel));
    CHECK(stats.barrels && ! base.barrels);
    CHECK(stats.damage == base.damage && stats.fire_interval == 4 * base.fire_interval && stats.range == base.range);
    // The sword keeps the plain damage, a barrel fells a plain zombie
    World world = holding(bit(Item::wine_barrel));
    put_zombie(world, at(150, 90));
    run(world, 1, "b");
    CHECK(world.shots[0].alive && world.shots[0].barrel && world.shots[0].damage == barrel_damage * base.damage);
    for(int i = 0; i < 60; ++i) run(world, 1);
    CHECK(world.enemies[0].hit_points <= 0);
}

static void test_a_chestnut_takes_the_place_of_a_barrel()
{
    World world = holding(bit(Item::wine_barrel) | bit(Item::chestnut));
    int chestnuts = 0;
    int barrels = 0;
    for(int i = 0; i < 200; ++i)
    {
        for(Shot& shot : world.shots) shot.alive = false;
        for(Shards& broken : world.shards) broken.left = 0;
        world.player.position = at(270, 90);
        CHECK(run_until(world, 200, "b", [&]{ return world.shots[0].alive; }));
        const bool harder = world.shots[0].harder;
        CHECK(world.shots[0].barrel == ! harder);
        CHECK(world.shots[0].damage == (harder ? harder_factor : 1) * barrel_damage * base.damage);
        CHECK(run_until(world, 200, "", [&]{ return ! world.shots[0].alive; }));
        CHECK((world.shards[0].left > 0) == ! harder);
        ++(harder ? chestnuts : barrels);
    }
    CHECK(chestnuts > 15 && chestnuts < 60 && barrels > 0);
}

static void test_a_barrel_breaks_where_it_ends()
{
    // At an enemy, at a wall and at the end of its range
    for(int way = 0; way < 3; ++way)
    {
        World world = holding(bit(Item::wine_barrel) | (way == 2 ? bit(Item::arrow) : 0));
        if(way != 1) put_zombie(world, at(150, 90));
        if(way == 1) world.player.position = at(270, 90);
        run(world, 1, "b");
        Vec last = {};
        unsigned heard = 0;
        int frames = 0;
        while(world.shots[0].alive && frames < 200)
        {
            CHECK(! world.shards[0].left);
            last = world.shots[0].position;
            run(world, 1);
            heard |= world.events;
            ++frames;
        }
        CHECK(world.shards[0].left && std::abs(world.shards[0].position.x - last.x) < 4 * unit);
        CHECK(heard & event_obstacle_breaks);
        // It passes whom it hits with the arrow
        CHECK(way != 2 || last.x > at(170, 0).x);
        run(world, breaking_frames + 1);
        CHECK(! world.shards[0].left);
    }
    World plain = holding(0);
    run(plain, 1, "b");
    for(int i = 0; i < 100; ++i) { run(plain, 1); CHECK(! plain.shards[0].left); }
}

static void test_shots_circle_the_player_while_shooting()
{
    World world = holding(bit(Item::wasp_nest));
    int most = 0;
    int last_angle = 0, turned_by = 0;
    for(int i = 0; i < 600; ++i)
    {
        run(world, 1, "b");
        const int count = circling(world);
        most = std::max(most, count);
        CHECK(count <= max_circling);
        for(const Shot& shot : world.shots)
        {
            CHECK(! shot.alive || shot.circles);
            if(! shot.alive) continue;
            const double far = std::hypot(shot.position.x - world.player.position.x, shot.position.y - world.player.position.y) / unit;
            CHECK(far > circle_start - 1 && far < circle_start + circle_step * (max_circling - 1) + 1);
            if(count == max_circling && i > 500) CHECK(far > circle_start + circle_step * (max_circling - 1) - 1);
        }
        const Shot& first = world.shots[0];
        const int angle = int(std::atan2(first.position.y - world.player.position.y, first.position.x - world.player.position.x) * 1000);
        turned_by += angle != last_angle;
        last_angle = angle;
    }
    CHECK(most == max_circling && circling(world) == max_circling && turned_by > 500);
    run(world, 1);
    CHECK(! circling(world));
    for(const Shot& shot : world.shots)
    {
        if(! shot.alive) continue;
        const Vec out = { shot.position.x - world.player.position.x, shot.position.y - world.player.position.y };
        CHECK(out.x * (shot.velocity.x / 8) + out.y * (shot.velocity.y / 8) > 0);
        CHECK(std::abs(std::hypot(shot.velocity.x, shot.velocity.y) - shot_speed) < 8);
    }
    run(world, 200);
    for(const Shot& shot : world.shots) CHECK(! shot.alive);
}

static void test_a_circling_shot_hurts_whom_it_touches()
{
    for(Items items : { bit(Item::wasp_nest), bit(Item::wasp_nest) | bit(Item::arrow) })
    {
        World world = holding(items);
        run(world, 1, "b");
        put_zombie(world, at(100, 90));
        world.enemies[0].hit_points = 1000;
        world.player.invulnerable = 1000;
        for(int i = 0; i < 20; ++i)
        {
            world.enemies[0].position = { world.shots[0].position.x, world.shots[0].position.y + 4 * unit };
            run(world, 1, "b");
        }
        CHECK(world.enemies[0].hit_points == 1000 - base.damage);
        CHECK(world.shots[0].alive == ((items & bit(Item::arrow)) != 0));
    }
}

static void test_the_staffs_shots_do_not_circle()
{
    World world = holding(bit(Item::wasp_nest));
    run(world, 200, "b");
    CHECK(circling(world) == max_circling);
    // With a staff set the player holds the sword, so the circle goes as well
    world.staffs[0].standing = true;
    world.staffs[0].position = at(200, 60);
    put_zombie(world, at(260, 60));
    world.enemies[0].hit_points = 1000;
    int free = 0;
    for(int i = 0; i < 100; ++i)
    {
        run(world, 1, "b");
        CHECK(! circling(world));
        for(const Shot& shot : world.shots) free += shot.alive;
    }
    CHECK(free > 10);
}

static void test_the_dartboard_lets_shots_seek()
{
    const auto closest = [](Items items, const Vec& enemy)
    {
        World world = holding(items);
        put_zombie(world, enemy);
        world.shots[0].alive = true;
        world.shots[0].target = -1;
        world.shots[0].damage = 1;
        world.shots[0].position = at(60, 90);
        world.shots[0].velocity = { shot_speed, 0 };
        const int hit_points = world.enemies[0].hit_points;
        Vec before = world.shots[0].velocity;
        for(int i = 0; i < 200 && world.shots[0].alive; ++i)
        {
            world.enemies[0].position = enemy;
            run(world, 1);
            const Vec now = world.shots[0].velocity;
            CHECK(std::abs(std::hypot(now.x, now.y) - shot_speed) < 8);
            const double turn = std::abs(std::atan2(double(before.x) * now.y - double(before.y) * now.x, double(before.x) * now.x + double(before.y) * now.y));
            CHECK(turn < 0.025);
            before = now;
        }
        return world.enemies[0].hit_points < hit_points;
    };
    CHECK(closest(bit(Item::dartboard), at(140, 130)));
    CHECK(! closest(0, at(140, 130)));
    // Not for one behind it
    CHECK(! closest(bit(Item::dartboard), at(40, 130)));
}

static void test_a_seeking_shot_leaves_whom_it_went_through()
{
    World world = holding(bit(Item::dartboard) | bit(Item::arrow));
    world.enemies[1] = put_zombie(world, at(110, 90));
    world.enemies[0].hit_points = world.enemies[1].hit_points = 1000;
    world.shots[0].alive = true;
    world.shots[0].target = -1;
    world.shots[0].damage = 1;
    world.shots[0].position = at(80, 90);
    world.shots[0].velocity = { shot_speed, 0 };
    for(int i = 0; i < 100; ++i)
    {
        world.enemies[0].position = at(110, 90);
        world.enemies[1].position = at(165, 112);
        run(world, 1);
    }
    CHECK(world.enemies[0].hit_points == 999 && world.enemies[1].hit_points == 999);
}

static void test_every_mix_of_shot_items_works()
{
    constexpr Item kinds[] = { Item::snake, Item::ball, Item::arrow, Item::chestnut, Item::frog, Item::eel, Item::wine_barrel, Item::wasp_nest, Item::dartboard };
    for(int mix = 0; mix < 1 << 9; ++mix)
    {
        Items items = 0;
        for(int i = 0; i < 9; ++i) items |= mix >> i & 1 ? bit(kinds[i]) : 0;
        World world = holding(items);
        world.player.position = at(120, 90);
        world.enemies[1] = put_zombie(world, at(180, 60));
        world.enemies[1].position = at(180, 120);
        world.enemies[0].hit_points = world.enemies[1].hit_points = 100000;
        for(int i = 0; i < 240; ++i)
        {
            world.player.half_hearts = 6;
            run(world, 1, i % 120 < 90 ? "b" : "");
            for(const Shot& shot : world.shots)
            {
                CHECK(! shot.alive || (shot.position.x > 0 && shot.position.x < 320 * unit && shot.position.y > 0 && shot.position.y < 180 * unit));
            }
        }
        run(world, 250);
        for(const Shot& shot : world.shots) CHECK(! shot.alive);
    }
}

static void test_the_staff_and_the_sword_use_the_found_values()
{
    World world = with(bit(Item::bean) | bit(Item::snake));
    run(world, 1, "a");
    world.player.position = at(30, 30);
    put_zombie(world, at(150, 140)).hit_points = 100000;
    CHECK(run_until(world, 2 * world.stats.fire_interval, "", [&]{ return alive(world.shots) == 3; }));
    CHECK(world.shots[0].damage == world.stats.damage);
    World sword = with(bit(Item::bean));
    sword.staffs_owned = 0;
    sword.recharge = 1000;
    run(sword, 1, "r");
    put_zombie(sword, { sword.player.position.x + 20 * unit, sword.player.position.y });
    run(sword, 1, "b");
    CHECK(sword.enemies[0].hit_points == zombie_hit_points - sword.stats.damage);
}

// --- several staffs

static World with_staffs(int count)
{
    World world = arena();
    world.staffs_owned = count;
    world.player.half_hearts = 1000;
    return world;
}

static void set_staff_at(World& world, const Vec& position)
{
    world.player.position = position;
    run(world, 1);
    run(world, 1, "a");
    run(world, 1);
}

static void test_a_crystal_adds_a_staff_up_to_three()
{
    World world = arena();
    for(int owned : { 2, 3 })
    {
        lay(world, PickupKind::crystal);
        run(world, 1);
        CHECK(world.staffs_owned == owned);
    }
    Pickup& left = lay(world, PickupKind::crystal);
    run(world, 5);
    CHECK(left.kind == PickupKind::crystal);
    CHECK(world.staffs_owned == 3);
}

static void test_a_crystal_ends_the_recharge_and_adds_its_own_staff()
{
    World world = arena();
    world.staffs_owned = 0;
    world.recharge = recharge_frames;
    lay(world, PickupKind::crystal);
    run(world, 1);
    CHECK(world.staffs_owned == 2);
    run(world, recharge_frames + 10);
    CHECK(world.staffs_owned == 2);
}

static void test_a_broken_staff_is_lost_and_only_the_last_comes_back()
{
    World world = with_staffs(2);
    for(int left : { 1, 0 })
    {
        set_staff_at(world, at(100, 90));
        world.player.position = at(280, 150);
        Staff& staff = staff_of(world);
        staff.half_hearts = 1;
        put_zombie(world, staff.position);
        run(world, 1);
        CHECK(world.staffs_owned == left);
        CHECK(((world.events & event_staffs_gone) != 0) == ! left);
        world.enemies[0] = Enemy();
    }
    run(world, recharge_frames + 1);
    CHECK(world.staffs_owned == 1);
    run(world, recharge_frames + 1);
    CHECK(world.staffs_owned == 1);
}

static void test_staffs_stand_apart_and_no_more_than_owned()
{
    World world = with_staffs(2);
    set_staff_at(world, at(100, 90));
    CHECK(world.staffs_held() == 1);
    set_staff_at(world, at(100 + staff_spacing - 2, 90));
    CHECK(world.staffs_held() == 1);
    set_staff_at(world, at(100 + staff_spacing + 2, 90));
    CHECK(world.staffs_held() == 0);
    set_staff_at(world, at(200, 90));
    CHECK(world.staffs_held() == 0);
}

static void test_holding_the_button_takes_the_nearest_staff_back()
{
    World world = with_staffs(2);
    set_staff_at(world, at(100, 90));
    set_staff_at(world, at(118, 90));
    world.player.position = at(116, 96);
    run(world, take_frames, "a");
    CHECK(world.staffs_held() == 1);
    CHECK(staff_of(world).position.x == 100 * unit);
}

static void test_the_player_carries_the_sword_while_any_staff_stands()
{
    World world = with_staffs(2);
    set_staff_at(world, at(100, 90));
    CHECK(world.staffs_held() == 1);
    run(world, 1, "b");
    CHECK(world.events & event_swing);
    CHECK(! (world.events & event_shot));
}

static void test_more_staffs_shoot_more_often_but_not_as_often_as_that()
{
    int count[max_staffs + 1] = {};
    for(int staffs = 1; staffs <= max_staffs; ++staffs)
    {
        World world = with_staffs(staffs);
        for(int i = 0; i < staffs; ++i) set_staff_at(world, at(60 + 40 * i, 60));
        world.player.position = at(30, 140);
        // Shots at one enemy they pass through, so that they count only once
        for(int i = 0; i < 80 * fire_interval; ++i)
        {
            put_zombie(world, at(200, 60)).hit_points = 100000;
            for(Shot& shot : world.shots) shot = Shot();
            world.step(Input());
            count[staffs] += alive(world.shots);
        }
    }
    CHECK(std::abs(count[1] - 80) <= 1);
    CHECK(std::abs(count[2] - 100) <= 3);
    CHECK(std::abs(count[3] - 120) <= 3);
}

static void test_enemies_chase_the_nearest_of_several_staffs()
{
    World world = with_staffs(2);
    set_staff_at(world, at(80, 60));
    set_staff_at(world, at(240, 60));
    world.player.position = at(160, 150);
    put_zombie(world, at(200, 66));
    const int x = world.enemies[0].position.x;
    run(world, 20);
    CHECK(world.enemies[0].position.x > x);
}

static void test_all_staffs_come_along_to_the_next_room()
{
    World world = with_staffs(3);
    for(int x : { 60, 120, 180 }) set_staff_at(world, at(x, 60));
    CHECK(world.staffs_held() == 0);
    world.enter(1, Side::up);
    CHECK(world.staffs_held() == 3);
}

// --- one-use items

static World carrying(PickupKind kind)
{
    World world = arena();
    world.carried = kind;
    return world;
}

static void test_the_player_carries_one_one_use_item()
{
    World world = arena();
    lay(world, PickupKind::glass_ball);
    run(world, 1);
    CHECK(world.carried == PickupKind::glass_ball && ! count_loot(world, PickupKind::glass_ball) && ! world.items);
    CHECK(world.found_kind == PickupKind::glass_ball && world.found_left > 0 && (world.events & event_pickup));
    lay(world, PickupKind::herbs);
    run(world, 5);
    CHECK(world.carried == PickupKind::glass_ball && count_loot(world, PickupKind::herbs) == 1);
    world.enter(1, Side::down);
    CHECK(world.carried == PickupKind::glass_ball);
    lay(world, PickupKind::item, Item::feather);
    run(world, 1);
    CHECK(world.found_kind == PickupKind::item);
    world.player.half_hearts = 1;
    world.player.invulnerable = 0;
    world.player.dead = 1;
    run(world, death_frames);
    CHECK(! world.player.dead && world.carried == PickupKind::none);
}

static void test_herbs_fill_all_hearts()
{
    World world = carrying(PickupKind::herbs);
    world.player.half_hearts = 1;
    run(world, 1, "x");
    CHECK(world.player.half_hearts == world.stats.half_hearts && world.carried == PickupKind::none);
    CHECK(world.events & event_heal);
}

static void test_only_the_herbs_shine_and_only_for_a_moment()
{
    World world = carrying(PickupKind::herbs);
    world.player.half_hearts = 1;
    lay(world, PickupKind::heart);
    run(world, 1);
    CHECK(world.player.half_hearts > 1 && ! world.light);
    run(world, 1, "x");
    CHECK(world.light == light_frames);
    run(world, light_frames - 1);
    CHECK(world.light == 1);
    run(world, 1);
    CHECK(! world.light);
}

static void test_a_held_button_does_not_use_an_item_after_a_pause()
{
    World world = carrying(PickupKind::speed_book);
    world.release_buttons();
    run(world, 5, "x");
    CHECK(world.carried == PickupKind::speed_book);
    run(world, 1);
    run(world, 1, "x");
    CHECK(world.carried == PickupKind::none);
}

static void test_a_book_raises_its_value_for_the_run_each_time()
{
    World world = arena();
    const Stats before = world.stats;
    for(int times = 1; times <= 2; ++times)
    {
        for(PickupKind kind : { PickupKind::speed_book, PickupKind::range_book, PickupKind::damage_book, PickupKind::rate_book })
        {
            world.carried = kind;
            run(world, 1);
            run(world, 1, "x");
            CHECK(world.carried == PickupKind::none && (world.events & event_pickup));
        }
        CHECK(world.stats.speed == before.speed * (100 + 10 * times) / 100);
        CHECK(world.stats.range == before.range + 20 * times * unit);
        CHECK(world.stats.damage == before.damage + 3 * times);
        CHECK(world.stats.fire_interval == 120 / (4 + times));
    }
    const Stats read = world.stats;
    lay(world, PickupKind::item, Item::feather);
    run(world, 1);
    CHECK(world.stats.damage == read.damage && world.stats.speed > read.speed);
    world.player.dead = 1;
    run(world, death_frames);
    CHECK(world.stats.damage == before.damage && world.stats.speed == before.speed);
}

static void test_books_end_at_the_originals_limits()
{
    const Stats most = stats_of(0, { 30, 30, 30, 30 });
    CHECK(most.speed == 2 * base.speed && most.range == 240 * unit && most.fire_interval == 10);
    CHECK(most.damage == base.damage + 90);
}

static void test_the_glass_ball_changes_what_lies_in_the_room()
{
    int others = 0, changed = 0;
    for(unsigned seed = 1; seed <= 100; ++seed)
    {
        World world = around(boss_layout, seed);
        world.enter(0, Side::left);
        world.boss = Boss();
        world.floor.rooms[0].cleared = true;
        world.player.position = at(100, 90);
        world.carried = PickupKind::glass_ball;
        Pickup (&loot)[max_loot] = world.floor.rooms[0].loot;
        loot[0] = { PickupKind::item, Item::feather, at(200, 60) };
        loot[1] = { PickupKind::key, Item(), at(200, 90) };
        loot[2] = { PickupKind::herbs, Item(), at(200, 120) };
        run(world, 1);
        run(world, 1, "x");
        CHECK(world.carried == PickupKind::none);
        CHECK(loot[0].kind == PickupKind::item && loot[0].position.y == 60 * unit);
        CHECK(loot[1].kind != PickupKind::none && loot[1].kind < PickupKind::item && loot[1].kind != PickupKind::key);
        CHECK(is_use(loot[2].kind) && loot[2].kind != PickupKind::herbs);
        others += loot[1].kind == PickupKind::crystal;
        changed += loot[0].item != Item::feather;
    }
    CHECK(others > 10 && others < 60);
    CHECK(changed > 80);
}

static void test_no_item_comes_twice_and_then_there_is_none()
{
    World world(1);
    Room& here = world.floor.rooms[world.room];
    here.cleared = true;
    Items seen = 0;
    for(const Room& room : world.floor.rooms)
    {
        for(const Pickup& pickup : room.loot) seen |= pickup.kind == PickupKind::item ? bit(pickup.item) : 0;
    }
    CHECK(std::popcount(seen) == 2 && ! (seen & bit(Item::arrow)));
    // One laid down by the debug menu counts as well
    world.lay_down({ PickupKind::item, Item::arrow });
    seen |= bit(Item::arrow);
    Pickup* lying = nullptr;
    for(Pickup& pickup : here.loot) lying = pickup.kind == PickupKind::item ? &pickup : lying;
    CHECK(lying && lying->item == Item::arrow);
    const auto change = [&]
    {
        world.player.position = at(30, 30);
        world.carried = PickupKind::glass_ball;
        run(world, 1);
        run(world, 1, "x");
        CHECK(world.carried == PickupKind::none);
    };
    while(lying && seen != every_item)
    {
        change();
        const bool another = lying->kind == PickupKind::item && ! (seen & bit(lying->item));
        CHECK(another);
        if(! another) break;
        seen |= bit(lying->item);
    }
    change();
    CHECK(lying->kind == PickupKind::none);
    // And the item rooms of the next floor stay empty
    world.go_to_floor(1);
    for(const Room& room : world.floor.rooms)
    {
        for(const Pickup& pickup : room.loot) CHECK(pickup.kind != PickupKind::item);
    }
}

static void test_any_one_use_item_is_used_up_even_without_effect()
{
    for(PickupKind kind : one_use)
    {
        World world = carrying(kind);
        world.books = { 30, 30, 30, 30 };
        world.stats = stats_of(0, world.books);
        run(world, 1, "x");
        CHECK(world.carried == PickupKind::none);
    }
}

// --- burning

static void test_a_burning_enemy_is_hurt_three_times()
{
    World world = arena();
    Enemy& enemy = put_zombie(world, at(260, 140));
    enemy.hit_points = 1000;
    enemy.burning.left = burn_frames;
    int before = 1000;
    int hits = 0;
    for(int i = 1; i <= 2 * burn_frames; ++i)
    {
        world.player.half_hearts = 6;
        run(world, 1);
        if(enemy.hit_points == before) continue;
        ++hits;
        CHECK(before - enemy.hit_points == burn_damage && i == hits * burn_beat && enemy.flash);
        before = enemy.hit_points;
    }
    CHECK(hits == burn_frames / burn_beat && ! enemy.burning.left);
}

static void test_burning_again_starts_its_time_anew_without_adding_up()
{
    World world = carrying(PickupKind::cross);
    Enemy& enemy = put_zombie(world, at(260, 140));
    enemy.hit_points = 1000;
    run(world, 1, "x");
    CHECK(enemy.burning.left == burn_frames - 1);
    run(world, burn_beat - 10);
    world.carried = PickupKind::cross;
    run(world, 1, "x");
    CHECK(enemy.burning.left == burn_frames - 1 && enemy.hit_points == 1000);
    // The beat goes on, or whoever is hit often would never be hurt by it
    run(world, 10);
    CHECK(enemy.hit_points == 1000 - burn_damage);
}

static void test_burning_does_not_push_or_stop_an_enemy()
{
    World burning = arena();
    put_zombie(burning, at(260, 90)).burning.left = burn_frames;
    World plain = arena();
    put_zombie(plain, at(260, 90));
    run(burning, burn_beat + 10);
    run(plain, burn_beat + 10);
    CHECK(burning.enemies[0].hit_points < plain.enemies[0].hit_points);
    CHECK(burning.enemies[0].position.x == plain.enemies[0].position.x && burning.enemies[0].position.y == plain.enemies[0].position.y);
}

static void test_an_enemy_can_burn_to_death()
{
    World world = arena();
    Enemy& enemy = put_zombie(world, at(260, 140));
    enemy.hit_points = burn_damage;
    enemy.burning.left = burn_frames;
    run(world, burn_beat - 1);
    CHECK(enemy.state == EnemyState::chasing);
    run(world, 1);
    CHECK(enemy.state == EnemyState::dying && (world.events & event_enemy_dies));
}

static void test_the_one_after_a_blue_enemy_does_not_burn()
{
    World world = arena();
    Enemy& enemy = put_enemy(world, EnemyKind::zombie, at(260, 140), EnemyColour::blue);
    enemy.hit_points = burn_damage;
    enemy.burning.left = burn_frames;
    run(world, burn_beat + dying_frames + 1);
    CHECK(enemy.state == EnemyState::chasing && enemy.hit_points == zombie_hit_points && ! enemy.burning.left);
}

static void test_the_boss_burns_and_can_die_of_it()
{
    World world = arena();
    world.boss.state = BossState::fighting;
    world.boss.position = at(260, 86);
    world.boss.hit_points = burn_damage + 1;
    world.boss.clock = 1000;
    world.boss.burning.left = burn_frames;
    run(world, burn_beat);
    CHECK(world.boss.hit_points == 1 && world.boss.state == BossState::fighting);
    world.player.half_hearts = 6;
    run(world, burn_beat);
    CHECK(world.boss.state == BossState::dying);
}

static void test_a_boss_does_not_die_of_a_beat_in_the_air(bool burns)
{
    World world = arena();
    Boss& boss = world.boss;
    boss.kind = BossKind::spider;
    boss.state = BossState::fighting;
    boss.position = at(200, 86);
    boss.hit_points = 1;
    boss.clock = 1000;
    boss.attack = BossAttack::leap;
    boss.attacking = leap_frames;
    (burns ? boss.burning : boss.poisoned) = { 2 * poison_beat, (burns ? burn_beat : poison_beat) - 40 };
    bool flew = false;
    for(int i = 0; i < leap_frames + poison_beat && boss.state == BossState::fighting; ++i)
    {
        world.player.half_hearts = 6;
        flew |= boss.height() > 0;
        const bool high = boss.height() > 0;
        run(world, 1);
        CHECK(! (high && boss.state == BossState::dying));
    }
    CHECK(flew && boss.state == BossState::dying);
}

static void test_the_fire_beetle_makes_shots_and_the_sword_ignite()
{
    for(Items items : { Items(0), bit(Item::fire_beetle) })
    {
        World world = with(items);
        put_zombie(world, at(140, 90)).hit_points = 1000;
        world.player.facing = Side::right;
        CHECK(run_until(world, 120, "b", [&] { return world.enemies[0].hit_points < 1000; }));
        CHECK((world.enemies[0].burning.left > 0) == (items != 0));

        World sword = with(items);
        sword.staffs[0] = { true, at(30, 30), staff_half_hearts, 0, 0, 0 };
        sword.player.since_swing = swing_interval;
        put_zombie(sword, { sword.player.position.x + 14 * unit, sword.player.position.y }).hit_points = 1000;
        sword.player.facing = Side::right;
        run(sword, 1, "b");
        CHECK(sword.enemies[0].hit_points < 1000 && (sword.enemies[0].burning.left > 0) == (items != 0));

        World boss = with(items);
        boss.boss.state = BossState::fighting;
        boss.boss.position = at(170, 95);
        boss.boss.hit_points = 1000;
        boss.boss.clock = 1000;
        boss.player.facing = Side::right;
        CHECK(run_until(boss, 120, "b", [&] { return boss.boss.hit_points < 1000; }));
        CHECK((boss.boss.burning.left > 0) == (items != 0));

        // The sword against the boss, then a staff's shot with the player idle
        World near = boss;
        near.boss.burning = {};
        near.boss.hit_points = 1000;
        near.staffs[0] = { true, at(30, 30), staff_half_hearts, 0, 0, 0 };
        for(Shot& shot : near.shots) shot = Shot();
        near.player.position = at(150, 95);
        near.player.since_swing = swing_interval;
        run(near, 1, "b");
        CHECK(near.boss.hit_points < 1000 && (near.boss.burning.left > 0) == (items != 0));

        World staff = with(items);
        staff.staffs[0] = { true, at(200, 90), staff_half_hearts, 0, 0, 0 };
        put_zombie(staff, at(250, 90)).hit_points = 1000;
        CHECK(run_until(staff, 120, "", [&] { return staff.enemies[0].hit_points < 1000; }));
        CHECK((staff.enemies[0].burning.left > 0) == (items != 0));
    }
}

static void test_every_heart_the_items_can_add_has_its_place_on_the_screen()
{
    CHECK(stats_of(every_item).half_hearts == 2 * max_hearts);
}

static void test_poison_stays_through_doors_and_rests_in_the_well()
{
    World world = around(chest_layout);
    world.player.poisoned = { poison_frames, 0 };
    world.enter(1, Side::left);
    CHECK(world.player.poisoned.left == poison_frames);

    World well;
    well.start_in_well(1);
    run(well, well.opening + fade_frames);
    well.player.poisoned = { poison_frames, 0 };
    run(well, 10);
    CHECK(well.player.poisoned.left == poison_frames);
}

static void test_the_lantern_burns_who_stands_in_its_circle()
{
    for(Side side : sides)
    {
        for(int distance : { lantern_radius - 4, lantern_radius + 4 })
        {
            World world = with(bit(Item::lantern));
            world.player.position = at(160, 90);
            const Vec out = outwards(side);
            const Enemy& enemy = put_zombie(world, at(160 + out.x * distance, 90 + out.y * distance));
            run(world, 1);
            CHECK((enemy.burning.left > 0) == (distance < lantern_radius));
        }
    }
    World without = arena();
    without.player.facing = Side::right;
    put_zombie(without, { without.player.position.x + 20 * unit, without.player.position.y });
    run(without, 1);
    CHECK(! without.enemies[0].burning.left);
}

static void test_the_lantern_hurts_at_the_beat_and_lingers_for_half_a_second()
{
    World world = with(bit(Item::lantern));
    Enemy& enemy = put_zombie(world, at(0, 0));
    enemy.hit_points = 1000;
    for(int i = 1; i <= 2 * burn_beat; ++i)
    {
        enemy.position = at(130, 90);
        run(world, 1);
        CHECK(enemy.hit_points == 1000 - i / burn_beat * burn_damage);
    }
    int frames = 0;
    while(enemy.burning.left && frames < 1000)
    {
        enemy.position = { world.player.position.x + 2 * lantern_radius * unit, world.player.position.y };
        run(world, 1);
        ++frames;
    }
    // The first frame of it passed in the light
    CHECK(frames == lantern_linger - 1);
}

static void test_the_lantern_does_not_shorten_a_longer_fire()
{
    World world = with(bit(Item::lantern));
    Enemy& enemy = put_zombie(world, at(130, 90));
    enemy.burning.left = burn_frames;
    run(world, 1);
    CHECK(enemy.burning.left >= burn_frames - 1);
}

static void test_the_lantern_burns_the_boss_only_on_the_floor()
{
    World world = with(bit(Item::lantern));
    Boss& boss = world.boss;
    boss.kind = BossKind::spider;
    boss.state = BossState::fighting;
    boss.position = at(130, 90);
    boss.hit_points = 1000;
    boss.clock = 1000;
    World flying = world;
    run(world, 1);
    CHECK(boss.burning.left > 0);
    flying.boss.attack = BossAttack::leap;
    flying.boss.attacking = leap_frames / 2;
    CHECK(flying.boss.height() > 0);
    run(flying, 1);
    CHECK(! flying.boss.burning.left);
}

static void test_friends_do_not_ignite()
{
    World world = with_flying_eye();
    world.items |= bit(Item::fire_beetle);
    world.stats = stats_of(world.items);
    put_zombie(world, at(220, 120)).hit_points = 1000;
    CHECK(run_until(world, 600, "", [&] { world.player.half_hearts = 6; return world.enemies[0].hit_points < 1000; }));
    CHECK(! world.enemies[0].burning.left);
}

static void test_the_cross_ignites_everybody_in_the_room()
{
    World world = carrying(PickupKind::cross);
    put_zombie(world, at(260, 140));
    world.enemies[1] = world.enemies[0];
    world.enemies[1].position = at(60, 140);
    world.enemies[2] = world.enemies[0];
    world.enemies[2].state = EnemyState::dying;
    world.enemies[2].timer = dying_frames;
    world.boss.state = BossState::fighting;
    world.boss.position = at(160, 50);
    world.boss.hit_points = 1000;
    world.boss.clock = 1000;
    run(world, 1, "x");
    CHECK(world.enemies[0].burning.left && world.enemies[1].burning.left && ! world.enemies[2].burning.left);
    CHECK(world.boss.burning.left && world.carried == PickupKind::none && (world.events & event_pickup));
}

// --- poison

static World beside(EnemyColour colour, Items items = 0)
{
    World world = with(items);
    world.player.half_hearts = 100;
    put_enemy(world, EnemyKind::zombie, world.player.position, colour).hit_points = 1000;
    return world;
}

static void test_a_green_enemy_poisons_by_touch_and_costs_a_whole_heart_more()
{
    for(EnemyColour colour : { EnemyColour::none, EnemyColour::green })
    {
        World world = beside(colour);
        run(world, 1);
        CHECK(world.player.half_hearts == 99);
        CHECK((world.player.poisoned.left > 0) == (colour == EnemyColour::green));
        world.enemies[0].state = EnemyState::none;
        run(world, poison_beat - 2);
        CHECK(world.player.half_hearts == 99);
        run(world, 2 * poison_frames);
        CHECK(world.player.half_hearts == (colour == EnemyColour::green ? 97 : 99) && ! world.player.poisoned.left);
    }
}

static void test_a_green_mages_shot_poisons()
{
    for(EnemyColour colour : { EnemyColour::none, EnemyColour::green })
    {
        World world = arena();
        put_enemy(world, EnemyKind::mage, at(160, 90), colour);
        CHECK(run_until(world, 200, "", [&]{ return world.player.half_hearts < player_half_hearts; }));
        CHECK((world.player.poisoned.left > 0) == (colour == EnemyColour::green));
    }
}

// --- slowing

static void test_a_black_enemy_slows_by_touch_and_by_a_mages_shot()
{
    for(EnemyColour colour : { EnemyColour::none, EnemyColour::black })
    {
        World world = beside(colour);
        run(world, 1);
        CHECK(world.player.half_hearts == 99);
        CHECK((world.player.slowed > 0) == (colour == EnemyColour::black));

        World shot = arena();
        put_enemy(shot, EnemyKind::mage, at(160, 90), colour);
        CHECK(run_until(shot, 200, "", [&]{ return shot.player.half_hearts < player_half_hearts; }));
        CHECK((shot.player.slowed > 0) == (colour == EnemyColour::black));
    }
}

static void test_a_slowed_player_walks_slower_for_two_seconds_but_shoots_as_fast()
{
    for(const char* keys : { "r", "rd" })
    {
        World plain = arena();
        World slowed = arena();
        plain.player.position = slowed.player.position = at(60, 60);
        slowed.player.slowed = slow_frames;
        run(plain, 40, keys);
        run(slowed, 40, keys);
        const int way = plain.player.position.x - 60 * unit;
        CHECK(std::abs(slowed.player.position.x - 60 * unit - way * slow_percent / 100) < unit);
        CHECK(slowed.player.walked < plain.player.walked);
    }

    World world = arena();
    world.player.slowed = slow_frames;
    run(world, slow_frames - 1);
    CHECK(world.player.slowed);
    run(world, 1);
    CHECK(! world.player.slowed);

    World plain = arena();
    World slowed = arena();
    slowed.player.slowed = slow_frames;
    run(plain, 1, "b");
    run(slowed, 1, "b");
    run(plain, fire_interval, "b");
    run(slowed, fire_interval, "b");
    CHECK(alive(plain.shots) == alive(slowed.shots) && alive(plain.shots) == 2);
}

static void test_slowing_again_starts_over_and_never_adds_up()
{
    World world = beside(EnemyColour::black);
    world.player.slowed = slow_frames / 2;
    run(world, 1);
    CHECK(world.player.slowed == slow_frames);
}

static void test_slowing_stays_through_doors_and_healing_and_ends_with_a_death()
{
    World world = arena();
    world.player.slowed = slow_frames;
    world.enter(0, Side::left);
    CHECK(world.player.slowed == slow_frames);
    world.player.half_hearts = 1;
    lay(world, PickupKind::heart);
    run(world, 1);
    CHECK(world.player.half_hearts > 1 && world.player.slowed);

    World dying = with(bit(Item::ferry_coin));
    dying.player.half_hearts = 1;
    put_enemy(dying, EnemyKind::zombie, dying.player.position, EnemyColour::black);
    CHECK(run_until(dying, 2 * death_frames, "", [&]{ return dying.player.dead > 0; }));
    CHECK(run_until(dying, 2 * death_frames, "", [&]{ return ! dying.player.dead; }));
    CHECK(! dying.player.slowed);
}

static void test_a_black_enemy_leaves_a_ring_of_slowing_shots_half_a_second_after_its_death()
{
    for(EnemyColour colour : { EnemyColour::none, EnemyColour::black })
    {
        World world = arena();
        world.player.position = at(40, 90);
        Enemy& enemy = put_enemy(world, EnemyKind::warrior, at(200, 90), colour);
        enemy.hit_points = burn_damage;
        enemy.burning = { burn_frames, burn_beat - 1 };
        run(world, 1);
        CHECK(enemy.state == EnemyState::dying);
        // The last of its wave: the doors are open, the ring comes nevertheless
        CHECK(! world.combat());
        run(world, dying_frames - 2);
        CHECK(alive(world.enemy_shots) == 0);
        run(world, 1);
        CHECK(alive(world.enemy_shots) == (colour == EnemyColour::black ? black_shots : 0));
        run(world, 20);
        Vec sum = {};

        for(const EnemyShot& shot : world.enemy_shots)
        {
            if(! shot.alive) continue;
            CHECK(shot.slows && ! shot.poisons && ! shot.burns && ! shot.glob && shot.damage == 1);
            CHECK(std::abs(std::hypot(shot.velocity.x, shot.velocity.y) - mage_shot_speed) < 4);
            CHECK(std::abs(shot.duration * mage_shot_speed - boss_shot_range) < 2 * mage_shot_speed);
            sum.x += shot.velocity.x;
            sum.y += shot.velocity.y;
        }

        CHECK(std::abs(sum.x) < 16 && std::abs(sum.y) < 16);
        CHECK(alive(world.enemy_shots) == (colour == EnemyColour::black ? black_shots : 0));
    }
}

static void test_the_ring_of_a_black_enemy_never_meets_the_costly_reward_in_a_frame()
{
    int rewards = 0;

    for(unsigned seed = 1; seed <= 20; ++seed)
    {
        for(int left = 3; left <= 8; ++left)
        {
            World world = around(3, seed);
            world.enter(0, Side::down);
            world.wave_left = 0;
            world.waiting = false;
            put_enemy(world, EnemyKind::zombie, at(200, 90), EnemyColour::black);
            world.enemies[0].state = EnemyState::dying;
            world.enemies[0].timer = left;
            world.enemies[1] = world.enemies[0];
            world.enemies[1].colour = EnemyColour::none;
            world.enemies[1].state = EnemyState::chasing;
            world.enemies[1].hit_points = burn_damage;
            world.enemies[1].burning = { burn_frames, burn_beat - 2 };
            bool ring = false;

            for(int i = 0; i < 12; ++i)
            {
                run(world, 1);
                const bool fires = ! ring && alive(world.enemy_shots);
                ring = ring || fires;
                rewards += (world.events & event_item_drops) != 0;
                CHECK(! (fires && (world.events & event_item_drops)));
            }

            CHECK(ring);
        }
    }

    CHECK(rewards > 60);
}

static void test_the_ring_of_a_black_enemy_is_turned_at_random()
{
    int turns = 0;
    Vec last = {};

    for(unsigned seed = 1; seed <= 10; ++seed)
    {
        World world = around(item_layout, seed);
        world.player.position = at(40, 90);
        Enemy& enemy = put_enemy(world, EnemyKind::zombie, at(200, 90), EnemyColour::black);
        enemy.state = EnemyState::dying;
        enemy.timer = 1;
        run(world, 1);
        const Vec& first = world.enemy_shots[0].velocity;
        turns += first.x != last.x || first.y != last.y;
        last = first;
    }

    CHECK(turns > 7);
}

static World hit_by_fire(int half_hearts)
{
    World world = arena();
    world.player.half_hearts = half_hearts;
    EnemyShot& shot = world.enemy_shots[0];
    shot = EnemyShot();
    shot.alive = shot.burns = true;
    shot.position = world.player.position;
    shot.left = 10;
    run(world, 1);
    CHECK(! shot.alive && world.player.half_hearts == half_hearts - 1);
    return world;
}

static void test_a_burning_shot_costs_another_half_heart_a_beat_later()
{
    World world = hit_by_fire(100);
    CHECK(world.player.burning.left && ! world.player.poisoned.left);
    run(world, burn_beat - 2);
    CHECK(world.player.half_hearts == 99);
    run(world, 2 * burn_frames);
    CHECK(world.player.half_hearts == 98 && ! world.player.burning.left);
}

static void test_the_player_can_die_of_fire_and_wakes_without_it()
{
    World world = hit_by_fire(2);
    world.items = bit(Item::ferry_coin);
    CHECK(run_until(world, 2 * burn_beat, "", [&]{ return world.player.dead > 0; }));
    CHECK(run_until(world, 2 * death_frames, "", [&]{ return ! world.player.dead; }));
    CHECK(! world.player.burning.left);
}

static void test_a_beat_of_poison_waits_for_the_end_of_the_invulnerability_and_pushes_nobody()
{
    World world = with(0);
    world.player.poisoned = { poison_frames, poison_beat - 10 };
    world.player.invulnerable = invulnerable_frames;
    const Vec stood = world.player.position;
    run(world, invulnerable_frames - 1);
    CHECK(world.player.half_hearts == player_half_hearts);
    run(world, 2);
    CHECK(world.player.half_hearts == player_half_hearts - 1 && world.player.invulnerable && ! world.player.knockback);
    CHECK(world.player.position.x == stood.x && world.player.position.y == stood.y);
}

static void test_the_player_can_die_of_poison_and_wakes_without_it()
{
    World world = with(bit(Item::ferry_coin));
    world.player.half_hearts = 1;
    world.player.poisoned = { poison_frames, poison_beat - 1 };
    run(world, 1);
    CHECK(world.player.dead);
    CHECK(run_until(world, 2 * death_frames, "", [&]{ return ! world.player.dead; }));
    CHECK(! world.player.poisoned.left);
}

static void test_what_heals_ends_the_poison()
{
    World world = with(0);
    for(PickupKind kind : { PickupKind::half_heart, PickupKind::heart, PickupKind::item, PickupKind::key, PickupKind::herbs })
    {
        world.player.half_hearts = 2;
        world.player.poisoned.left = poison_frames;
        lay(world, kind, Item::bread);
        run(world, 1);
        CHECK((world.player.poisoned.left > 0) == (kind == PickupKind::key || kind == PickupKind::herbs));
    }
    run(world, 1, "x");
    CHECK(! world.player.poisoned.left);

    World growing = with(bit(Item::evergreen));
    growing.player.half_hearts = 2;
    growing.player.poisoned.left = poison_frames;
    growing.regrowth = regrowth_frames - 1;
    run(growing, 1);
    CHECK(growing.player.half_hearts == 3 && ! growing.player.poisoned.left);
}

static void test_the_egg_poisons_the_player_once_and_the_ham_halves_it()
{
    for(Items items : { Items(0), bit(Item::ham) })
    {
        World world = with(items);
        const int before = world.player.half_hearts = world.stats.half_hearts;
        lay(world, PickupKind::item, Item::rotten_egg);
        run(world, 2 * poison_frames);
        CHECK(world.stats.half_hearts == before + 2);
        CHECK(world.player.half_hearts == before + 2 - (items ? 1 : 2));
    }
}

static void test_whoever_touches_the_player_with_the_egg_is_poisoned()
{
    for(Items items : { Items(0), bit(Item::rotten_egg) })
    {
        World world = beside(EnemyColour::none, items);
        World boss = beside(EnemyColour::none, items);
        boss.enemies[0].state = EnemyState::none;
        boss.boss.state = BossState::fighting;
        boss.boss.position = boss.player.position;
        boss.boss.hit_points = 1000;
        boss.boss.clock = 1000;
        run(world, 1);
        run(boss, 1);
        CHECK(! world.player.poisoned.left);
        CHECK((world.enemies[0].poisoned.left > 0) == (items != 0) && (boss.boss.poisoned.left > 0) == (items != 0));
        world.player.position = at(290, 150);
        world.enemies[0].position = boss.boss.position = at(40, 40);
        boss.player.position = at(290, 150);
        for(int i = 0; i < egg_poison_frames; ++i)
        {
            world.enemies[0].position = boss.boss.position = at(40, 40);
            run(world, 1);
            run(boss, 1);
        }
        CHECK(world.enemies[0].hit_points == 1000 - (items ? 4 * poison_damage : 0) && ! world.enemies[0].poisoned.left);
        CHECK(boss.boss.hit_points == 1000 - (items ? 4 * poison_damage : 0));
    }
}

static void test_the_one_after_a_blue_enemy_is_not_poisoned()
{
    World world = arena();
    Enemy& enemy = put_enemy(world, EnemyKind::zombie, at(260, 140), EnemyColour::blue);
    enemy.hit_points = poison_damage;
    enemy.poisoned = { egg_poison_frames, poison_beat - 1 };
    run(world, dying_frames + 2);
    CHECK(enemy.state == EnemyState::chasing && ! enemy.poisoned.left);
}

// --- plague bag

static World throwing(const Vec& target)
{
    World world = with(bit(Item::plague_bag));
    world.player.facing = Side::right;
    put_zombie(world, target).hit_points = 1000;
    return world;
}

static int drops_of(const World& world)
{
    int drops = 0;
    for(const Shot& shot : world.shots) drops += shot.alive && shot.poisons && shot.damage == bag_damage;
    return drops;
}

static void test_a_shot_throws_a_bag_ahead_every_ten_seconds()
{
    World without = with(0);
    run(without, 1, "b");
    CHECK(! without.bag.left);

    World world = with(bit(Item::plague_bag));
    world.player.facing = Side::right;
    const Vec from = world.player.position;
    run(world, 1);
    CHECK(! world.bag.left);
    run(world, 10, "b");
    CHECK(world.bag.left && world.bag.position.x > from.x && world.bag.position.y == from.y);
    int frames = 10;
    while(! world.bag.bursts && frames < 1000) { run(world, 1); ++frames; }
    // It ends where a shot does
    CHECK(std::abs(world.bag.position.x - from.x - world.stats.range) <= 2 * shot_speed);
    CHECK(! world.bag.left && drops_of(world) == 5);
    run(world, 1);
    CHECK(! world.bag.bursts);
    ++frames;
    while(! world.bag.left && frames < 2000) { run(world, 1, "b"); ++frames; }
    CHECK(frames >= bag_interval && frames <= bag_interval + world.stats.fire_interval);
}

static void test_the_shot_of_a_standing_staff_throws_a_bag_from_the_player()
{
    World world = throwing(at(250, 140));
    world.staffs[0] = { true, at(200, 90), staff_half_hearts, 0, 0, 0 };
    CHECK(run_until(world, 120, "", [&] { return world.bag.left > 0; }));
    CHECK(std::abs(world.bag.position.x - world.player.position.x) < 8 * unit);
    CHECK(world.bag.velocity.x > 0 && world.bag.velocity.y > 0);
}

static void test_the_bag_bursts_at_an_enemy_and_its_drops_fly_on_to_others()
{
    World world = throwing(at(150, 90));
    run(world, 1, "b");
    for(Shot& shot : world.shots) shot = Shot();
    CHECK(run_until(world, 60, "", [&] { return world.bag.bursts; }));
    CHECK(drops_of(world) == glob_drops);
    run(world, 5);
    // Only the bag itself hurt it
    CHECK(world.enemies[0].hit_points == 1000 - bag_damage && world.enemies[0].poisoned.left > bag_poison_frames - 8);

    World other = throwing(at(200, 90));
    other.shots[0] = Shot();
    other.shots[0].alive = other.shots[0].poisons = true;
    other.shots[0].position = other.enemies[0].position;
    other.shots[0].damage = bag_damage;
    run(other, 1);
    CHECK(other.enemies[0].hit_points == 1000 - bag_damage && other.enemies[0].poisoned.left);
}

static void test_the_bag_poisons_the_boss()
{
    World world = with(bit(Item::plague_bag));
    world.player.facing = Side::right;
    world.boss.state = BossState::fighting;
    world.boss.position = at(160, 95);
    world.boss.hit_points = 1000;
    world.boss.clock = 1000;
    run(world, 1, "b");
    for(Shot& shot : world.shots) shot = Shot();
    CHECK(run_until(world, 60, "", [&] { return world.bag.bursts; }));
    CHECK(world.boss.hit_points == 1000 - bag_damage && world.boss.poisoned.left > 0);
}

static void test_a_bag_at_a_wall_bursts_into_the_room()
{
    World world = with(bit(Item::plague_bag));
    world.player.position = at(270, 90);
    world.player.facing = Side::right;
    run(world, 1, "b");
    for(Shot& shot : world.shots) shot = Shot();
    CHECK(run_until(world, 60, "", [&] { return world.bag.bursts; }));
    // Those that fly at the wall are gone at once
    CHECK(drops_of(world) >= glob_drops / 2);
}

static void test_a_bag_does_not_follow_into_the_next_room()
{
    World world = around(chest_layout);
    world.bag.left = 10;
    world.enter(1, Side::left);
    CHECK(! world.bag.left);
}

// --- Tollkirsche

static World enchanted(Step step, Items items = 0)
{
    World world = holding(bit(Item::belladonna) | items);
    for(Step& each : world.belladonna.order) each = step;
    return world;
}

static void test_the_belladonna_lowers_damage_and_fire_rate()
{
    const Stats stats = stats_of(bit(Item::belladonna));
    CHECK(stats.damage == base.damage * 65 / 100);
    CHECK(stats.fire_interval == base.fire_interval * 4 / 3);
    // Also what books and other items add
    Books books;
    books.damage = 2;
    CHECK(stats_of(bit(Item::belladonna), books).damage == stats_of(0, books).damage * 65 / 100);
    CHECK(stats_of(bit(Item::belladonna) | bit(Item::needle)).damage == stats_of(bit(Item::needle)).damage * 65 / 100);
}

static void test_the_effects_take_turns_in_a_shuffled_order()
{
    World world = holding(bit(Item::belladonna));
    CHECK(world.step_of_shots() == Step::none);
    Step orders[3][step_count];
    for(auto& order : orders)
    {
        unsigned seen = 0;
        for(Step& step : order)
        {
            run(world, 1);
            step = world.step_of_shots();
            seen |= 1u << int(step);
            run(world, belladonna_frames - 1);
            CHECK(world.step_of_shots() == step);
        }
        // Each once, and never none
        CHECK(seen == (1u << (step_count + 1)) - 2);
    }
    CHECK(! std::equal(orders[0], orders[0] + step_count, orders[1]) || ! std::equal(orders[0], orders[0] + step_count, orders[2]));
}

static void test_no_effect_comes_twice_in_a_row()
{
    World world = holding(bit(Item::belladonna));
    run(world, 1);
    for(int i = 0; i < 400; ++i)
    {
        const Step last = world.step_of_shots();
        world.belladonna.left = 1;
        run(world, 1);
        CHECK(world.step_of_shots() != last);
    }
}

static void test_the_ending_shows_no_effect()
{
    World world = enchanted(Step::poisons);
    run(world, 1);
    CHECK(world.step_of_shots() == Step::poisons);
    world.finished = true;
    CHECK(world.step_of_shots() == Step::none);
}

static void test_a_step_makes_shots_fly_as_its_item_does()
{
    constexpr struct { Step step; Item item; } pairs[] = {
        { Step::bounces, Item::ball }, { Step::pierces, Item::arrow }, { Step::waves, Item::eel }, { Step::seeks, Item::dartboard },
        { Step::circles, Item::wasp_nest },
    };
    for(const auto& pair : pairs)
    {
        // The others hold it as well, so chance draws the same for all; poison moves no shot
        World step = enchanted(pair.step);
        World item = enchanted(Step::poisons, bit(pair.item));
        World plain = enchanted(Step::poisons);
        const Vec from = pair.step == Step::bounces ? at(270, 90) : at(120, 90);
        const Vec target = at(180, pair.step == Step::pierces ? 90 : 110);
        bool differs = false;
        for(World* world : { &step, &item, &plain })
        {
            world->player.position = from;
            put_zombie(*world, target).hit_points = 100000;
        }
        for(int i = 0; i < 170; ++i)
        {
            for(World* world : { &step, &item, &plain })
            {
                world->enemies[0].position = target;
                world->player.half_hearts = 6;
                run(*world, 1, "b");
            }
            for(int j = 0; j < max_shots; ++j)
            {
                const Shot& shot = step.shots[j];
                CHECK(shot.alive == item.shots[j].alive);
                CHECK(shot.position.x == item.shots[j].position.x && shot.position.y == item.shots[j].position.y);
                differs |= shot.alive != plain.shots[j].alive || shot.position.y != plain.shots[j].position.y;
            }
        }
        CHECK(differs);
    }
}

static void test_the_fan_of_a_step_does_not_slow_the_fire()
{
    World world = enchanted(Step::fans);
    CHECK(world.stats.fire_interval == base.fire_interval * 4 / 3);
    run(world, 1, "b");
    CHECK(alive(world.shots) == 3);
    CHECK(world.shots[0].velocity.y != world.shots[1].velocity.y || world.shots[0].velocity.x != world.shots[1].velocity.x);
}

static void test_a_step_burns_or_poisons_whom_the_shots_hit()
{
    for(const bool burns : { true, false })
    {
        World world = enchanted(burns ? Step::ignites : Step::poisons);
        world.player.facing = Side::right;
        put_zombie(world, { world.player.position.x + 40 * unit, world.player.position.y }).hit_points = 1000;
        CHECK(run_until(world, 60, "b", [&]{ return world.enemies[0].hit_points < 1000; }));
        CHECK((world.enemies[0].burning.left > 0) == burns);
        CHECK((world.enemies[0].poisoned.left > 0) == ! burns);

        World boss = enchanted(burns ? Step::ignites : Step::poisons);
        boss.player.facing = Side::right;
        boss.boss.state = BossState::fighting;
        boss.boss.position = { boss.player.position.x + 60 * unit, boss.player.position.y };
        boss.boss.hit_points = 1000;
        boss.boss.clock = 1000;
        CHECK(run_until(boss, 60, "b", [&]{ return boss.boss.hit_points < 1000; }));
        CHECK((boss.boss.burning.left > 0) == burns);
        CHECK((boss.boss.poisoned.left > 0) == ! burns);
    }
}

static void test_a_shot_keeps_the_effect_it_was_fired_with()
{
    for(const Step fired : { Step::ignites, Step::pierces })
    {
        World world = enchanted(fired);
        run(world, 1, "b");
        for(Step& each : world.belladonna.order) each = Step::poisons;
        put_zombie(world, { world.player.position.x + 40 * unit, world.player.position.y }).hit_points = 1000;
        CHECK(run_until(world, 60, "", [&]{ return world.enemies[0].hit_points < 1000; }));
        CHECK((world.enemies[0].burning.left > 0) == (fired == Step::ignites) && ! world.enemies[0].poisoned.left);
        CHECK(world.shots[0].alive == (fired == Step::pierces));
    }
}

static void test_the_sword_and_the_drops_of_a_bag_have_no_effect()
{
    World sword = enchanted(Step::ignites);
    sword.staffs_owned = 0;
    sword.recharge = 1000;
    put_zombie(sword, { sword.player.position.x + 20 * unit, sword.player.position.y }).hit_points = 1000;
    run(sword, 2, "b");
    CHECK(sword.enemies[0].hit_points < 1000 && ! sword.enemies[0].burning.left);

    World bag = enchanted(Step::ignites, bit(Item::plague_bag));
    run(bag, 1, "b");
    for(Shot& shot : bag.shots) shot = Shot();
    CHECK(run_until(bag, 100, "", [&]{ return bag.bag.bursts; }));
    CHECK(drops_of(bag) == glob_drops);
    for(const Shot& shot : bag.shots) CHECK(shot.effect == Step::none);
}

static void test_the_turn_of_an_item_the_player_has_adds_nothing()
{
    World world = enchanted(Step::fans, bit(Item::snake));
    run(world, 1, "b");
    CHECK(alive(world.shots) == 3);
}

static void test_the_circle_goes_as_its_turn_ends()
{
    World world = enchanted(Step::circles);
    run(world, 100, "b");
    CHECK(world.shots[0].alive && world.shots[0].circles);
    for(Step& each : world.belladonna.order) each = Step::waves;
    run(world, 2, "b");
    for(const Shot& shot : world.shots) CHECK(! shot.alive || ! shot.circles);
}

static void test_the_staffs_shots_have_the_effect_too()
{
    World world = enchanted(Step::poisons);
    world.staffs[0] = { true, at(200, 90), staff_half_hearts, 0, 0, 0 };
    put_zombie(world, at(250, 140)).hit_points = 1000;
    CHECK(run_until(world, 200, "", [&]{ return world.shots[0].alive; }));
    CHECK(world.shots[0].poisons);
}

static void test_a_new_run_starts_without_the_belladonna()
{
    World world = holding(bit(Item::belladonna));
    run(world, 10);
    CHECK(world.step_of_shots() != Step::none);
    world.start(1);
    CHECK(world.step_of_shots() == Step::none);
}

int main()
{
    test_the_depths_hold_the_originals_rooms();
    test_every_other_floor_holds_eight_different_rooms_of_its_own();
    test_every_floor_hangs_together();
    test_floors_differ();
    test_the_first_room_has_a_wave_like_any_other();
    test_a_repeated_room_has_its_own_wave();
    test_the_boss_rooms_exit_lies_where_the_floor_puts_it();
    test_the_map_shows_visited_rooms_and_those_beside_them();
    test_the_map_marks_what_was_left_in_a_visited_room();
    test_a_run_starts_with_one_key_and_rooms_leave_some_by_chance();
    test_rewards_vary_and_stay_where_they_lie();
    test_a_key_opens_one_item_room_for_good();
    test_keys_are_counted();
    test_a_closed_chest_opens_on_touch_and_stays_open();
    test_a_locked_chest_costs_a_key();
    test_chests_and_locked_doors_open_at_any_speed();
    test_chests_hold_what_their_kind_promises();
    test_chests_and_their_contents_can_be_reached(0, player_half_width, player_half_height);
    test_chests_and_their_contents_can_be_reached(bit(Item::bean), enemy_walk_half_width, enemy_walk_half_height);
    test_each_item_room_holds_another_item();
    test_a_found_item_takes_effect_and_is_named_for_a_while();
    test_values_of_several_items_add_up();
    test_the_snake_splits_a_shot_into_a_fan();
    test_shots_keep_their_speed_whatever_the_fire_rate();
    test_shots_bounce_off_high_obstacles();
    test_items_are_drawn_evenly_from_those_left();
    test_half_of_the_chests_are_locked();
    test_shots_bounce_off_walls_until_their_range_ends();
    test_shots_bounce_off_at_a_random_angle();
    test_a_shot_flies_down_until_its_picture_meets_the_wall();
    test_a_bounce_presses_a_shot_flat_for_a_moment();
    test_a_grown_player_fits_only_where_enemies_do();
    test_a_grown_player_reaches_every_door();
    test_who_grows_in_a_narrow_place_can_still_leave_it();
    test_bouncing_shots_stay_out_of_walls_and_high_obstacles();
    test_piercing_shots_hit_each_enemy_once();
    test_the_chestnut_makes_some_shots_hit_harder();
    test_the_frog_and_the_chestnut_hit_a_larger_area();
    test_the_key_ring_holds_ten_keys();
    test_the_box_holds_one_to_three_things();
    test_the_juice_makes_fast_for_ten_new_rooms();
    test_the_coin_buys_one_life();
    test_the_eel_lets_shots_fly_in_waves();
    test_a_waving_shot_bounces_along_a_wall();
    test_the_evergreen_heart_heals_half_a_heart_a_minute();
    test_the_map_item_shows_every_room_and_makes_a_bit_faster();
    test_the_ring_wards_off_a_third_of_the_shots();
    test_the_eye_keeps_shots_off_on_its_way_around_the_player();
    test_the_eye_flies_from_the_next_floor_on();
    test_the_flying_eye_strikes_an_enemy_twice_a_second();
    test_friends_strike_the_boss();
    test_friends_stay_near_the_player_when_there_is_nobody_to_fight();
    test_the_skunk_comes_along_to_a_quarter_of_the_new_rooms();
    test_a_reset_room_keeps_the_skunk();
    test_the_skunk_walks_around_obstacles_and_fights();
    test_more_items_than_a_word_has_bits_can_be_found();
    test_the_wine_barrel_hits_hard_and_seldom();
    test_a_chestnut_takes_the_place_of_a_barrel();
    test_a_barrel_breaks_where_it_ends();
    test_shots_circle_the_player_while_shooting();
    test_a_circling_shot_hurts_whom_it_touches();
    test_the_staffs_shots_do_not_circle();
    test_the_dartboard_lets_shots_seek();
    test_a_seeking_shot_leaves_whom_it_went_through();
    test_every_mix_of_shot_items_works();
    test_the_staff_and_the_sword_use_the_found_values();
    test_a_crystal_adds_a_staff_up_to_three();
    test_a_crystal_ends_the_recharge_and_adds_its_own_staff();
    test_a_broken_staff_is_lost_and_only_the_last_comes_back();
    test_staffs_stand_apart_and_no_more_than_owned();
    test_holding_the_button_takes_the_nearest_staff_back();
    test_the_player_carries_the_sword_while_any_staff_stands();
    test_more_staffs_shoot_more_often_but_not_as_often_as_that();
    test_enemies_chase_the_nearest_of_several_staffs();
    test_all_staffs_come_along_to_the_next_room();
    test_the_player_carries_one_one_use_item();
    test_herbs_fill_all_hearts();
    test_only_the_herbs_shine_and_only_for_a_moment();
    test_a_held_button_does_not_use_an_item_after_a_pause();
    test_a_book_raises_its_value_for_the_run_each_time();
    test_books_end_at_the_originals_limits();
    test_the_glass_ball_changes_what_lies_in_the_room();
    test_no_item_comes_twice_and_then_there_is_none();
    test_any_one_use_item_is_used_up_even_without_effect();
    test_a_burning_enemy_is_hurt_three_times();
    test_burning_again_starts_its_time_anew_without_adding_up();
    test_burning_does_not_push_or_stop_an_enemy();
    test_an_enemy_can_burn_to_death();
    test_the_one_after_a_blue_enemy_does_not_burn();
    test_the_boss_burns_and_can_die_of_it();
    test_a_boss_does_not_die_of_a_beat_in_the_air(true);
    test_a_boss_does_not_die_of_a_beat_in_the_air(false);
    test_the_fire_beetle_makes_shots_and_the_sword_ignite();
    test_every_heart_the_items_can_add_has_its_place_on_the_screen();
    test_poison_stays_through_doors_and_rests_in_the_well();
    test_the_lantern_burns_who_stands_in_its_circle();
    test_the_lantern_hurts_at_the_beat_and_lingers_for_half_a_second();
    test_the_lantern_does_not_shorten_a_longer_fire();
    test_the_lantern_burns_the_boss_only_on_the_floor();
    test_friends_do_not_ignite();
    test_the_cross_ignites_everybody_in_the_room();
    test_a_green_enemy_poisons_by_touch_and_costs_a_whole_heart_more();
    test_a_green_mages_shot_poisons();
    test_a_black_enemy_slows_by_touch_and_by_a_mages_shot();
    test_a_slowed_player_walks_slower_for_two_seconds_but_shoots_as_fast();
    test_slowing_again_starts_over_and_never_adds_up();
    test_slowing_stays_through_doors_and_healing_and_ends_with_a_death();
    test_a_black_enemy_leaves_a_ring_of_slowing_shots_half_a_second_after_its_death();
    test_the_ring_of_a_black_enemy_is_turned_at_random();
    test_the_ring_of_a_black_enemy_never_meets_the_costly_reward_in_a_frame();
    test_a_burning_shot_costs_another_half_heart_a_beat_later();
    test_the_player_can_die_of_fire_and_wakes_without_it();
    test_a_beat_of_poison_waits_for_the_end_of_the_invulnerability_and_pushes_nobody();
    test_the_player_can_die_of_poison_and_wakes_without_it();
    test_what_heals_ends_the_poison();
    test_the_egg_poisons_the_player_once_and_the_ham_halves_it();
    test_whoever_touches_the_player_with_the_egg_is_poisoned();
    test_the_one_after_a_blue_enemy_is_not_poisoned();
    test_a_shot_throws_a_bag_ahead_every_ten_seconds();
    test_the_shot_of_a_standing_staff_throws_a_bag_from_the_player();
    test_the_bag_bursts_at_an_enemy_and_its_drops_fly_on_to_others();
    test_the_bag_poisons_the_boss();
    test_a_bag_at_a_wall_bursts_into_the_room();
    test_a_bag_does_not_follow_into_the_next_room();
    test_the_belladonna_lowers_damage_and_fire_rate();
    test_the_effects_take_turns_in_a_shuffled_order();
    test_no_effect_comes_twice_in_a_row();
    test_the_ending_shows_no_effect();
    test_a_step_makes_shots_fly_as_its_item_does();
    test_the_fan_of_a_step_does_not_slow_the_fire();
    test_a_step_burns_or_poisons_whom_the_shots_hit();
    test_a_shot_keeps_the_effect_it_was_fired_with();
    test_the_sword_and_the_drops_of_a_bag_have_no_effect();
    test_the_turn_of_an_item_the_player_has_adds_nothing();
    test_the_circle_goes_as_its_turn_ends();
    test_the_staffs_shots_have_the_effect_too();
    test_a_new_run_starts_without_the_belladonna();
    return report();
}
