#include "support.h"

// The floors of a run, the way from one to the next, and their bosses

// Leaves the boss room of the floor through its exit
static void leave_floor(World& world)
{
    const Side side = world.floor.exit;
    world.floor.rooms[world.floor.boss].cleared = true;
    world.enter(world.floor.boss, opposite(side));
    constexpr Vec doors[] = { at(160, 30), at(290, 90), at(160, 150), at(30, 90) };
    constexpr const char* keys[] = { "u", "r", "d", "l" };
    world.player.position = doors[int(side)];
    const int level = world.level;
    run_until(world, 100, keys[int(side)], [&]{ return world.in_courtyard || world.level != level; });
}

static World on_level(int level, unsigned seed = 1)
{
    World world(seed);
    for(int i = 0; i < level; ++i) leave_floor(world);
    CHECK(world.level == level);
    return world;
}

static World fight(BossKind kind, unsigned seed = 1)
{
    World world = around(boss_layout, seed);
    world.level = int(kind);
    world.enter(0, Side::left);
    world.player.half_hearts = 100000;
    return world;
}

static void test_the_exit_leads_to_the_middle_of_the_next_floor()
{
    for(unsigned seed = 1; seed < 20; ++seed)
    {
        World world(seed);
        for(int level = 1; level < level_count; ++level)
        {
            leave_floor(world);
            CHECK(world.level == level);
            CHECK(! world.in_courtyard);
            CHECK(world.fade() == fade_frames);
            CHECK(world.room == start_room);
            CHECK(world.layout().level == level);
            CHECK(world.waiting);
            CHECK(! world.floor.rooms[world.floor.boss].visited);
            world.items = bit(Item::map);
            for(int i = 0; i < room_count; ++i) CHECK(world.on_map(i) == (i < world.floor.count));
            world.items = 0;
            CHECK(std::abs(world.player.position.x - 160 * unit) < 20 * unit && std::abs(world.player.position.y - 90 * unit) < 20 * unit);
            CHECK(world.is_free(body_at(world.player.position, player_half_width, player_half_height)));
            CHECK(world.climbs);
            run(world, climb_slowness * (fade_frames - 1));
            CHECK(world.fade() && world.climbs);
            run(world, 2 * climb_slowness);
            CHECK(! world.fade() && ! world.climbs);
        }
        leave_floor(world);
        CHECK(world.in_courtyard);
        CHECK(world.level == level_count - 1);
    }
}

static void test_the_player_keeps_everything_on_the_way_up()
{
    World world(3);
    world.items = bit(Item::dried_meat) | bit(Item::snake);
    world.stats = stats_of(world.items);
    world.player.half_hearts = 3;
    world.keys = 4;
    world.staffs_owned = 2;
    world.staffs[0].standing = true;
    leave_floor(world);
    CHECK(world.level == 1);
    CHECK(world.items == (bit(Item::dried_meat) | bit(Item::snake)) && world.stats.fans);
    CHECK(world.player.half_hearts == 3);
    CHECK(world.keys == 4);
    CHECK(world.staffs_owned == 2 && world.staffs_held() == 2);
}

static void test_the_name_of_a_floor_shows_for_a_while()
{
    World world(3);
    CHECK(world.level_left > 0);
    run(world, found_frames + 1);
    CHECK(! world.level_left);
    leave_floor(world);
    CHECK(world.level_left > 0);
    run(world, found_frames + 1);
    CHECK(! world.level_left);
}

static void test_a_run_offers_two_different_items_on_every_floor()
{
    for(unsigned seed = 1; seed <= 100; ++seed)
    {
        World world(seed);
        Items seen = 0;
        for(int level = 0; level < level_count; ++level)
        {
            if(level) leave_floor(world);
            int count = 0;
            for(const Room& room : world.floor.rooms)
            {
                for(const Pickup& pickup : room.loot)
                {
                    if(pickup.kind != PickupKind::item) continue;
                    CHECK(! (seen & bit(pickup.item)));
                    seen |= bit(pickup.item);
                    ++count;
                }
            }
            CHECK(count == 2);
        }
    }
}

static void test_every_boss_leaves_an_item()
{
    for(int kind = 0; kind < level_count; ++kind)
    {
        Items seen = 0;
        for(unsigned seed = 1; seed <= 300; ++seed)
        {
            World world = fight(BossKind(kind), seed);
            run(world, 5);
            // Where the item would lie
            world.player.position = at(160, 90);
            world.kill_all();
            run(world, 2);
            CHECK(world.floor.rooms[0].cleared && (world.events & event_item_drops));
            const Pickup* item = nullptr;
            for(const Pickup& pickup : world.floor.rooms[0].loot)
            {
                CHECK(pickup.kind == PickupKind::none || (pickup.kind == PickupKind::item && ! item));
                item = pickup.kind == PickupKind::item ? &pickup : item;
            }
            CHECK(item);
            if(! item) continue;
            const int x = item->position.x / unit - 160;
            const int y = item->position.y / unit - 90;
            CHECK(x * x + y * y < 40 * 40);
            seen |= bit(item->item);
            run(world, 10);
            CHECK(! world.items);
            world.player.position = item->position;
            run(world, 1);
            CHECK(world.items == bit(world.found) && world.found_left);
        }
        CHECK(seen == every_item);
    }
}

static void test_a_boss_leaves_nothing_once_every_item_was_drawn()
{
    World world = fight(BossKind::slime);
    for(int i = 0; i < item_count; ++i) world.lay_down({ PickupKind::item, Item(i) });
    for(Pickup& pickup : world.floor.rooms[0].loot) pickup.kind = PickupKind::none;
    world.kill_all();
    CHECK(world.floor.rooms[0].cleared && ! (world.events & event_item_drops));
    for(const Pickup& pickup : world.floor.rooms[0].loot) CHECK(pickup.kind == PickupKind::none);
}

static void test_a_death_leads_back_to_the_first_floor()
{
    World world = on_level(level_count - 1);
    run(world, climb_slowness * fade_frames + climb_slowness);
    world.player.half_hearts = 0;
    world.player.dead = 1;
    run(world, death_frames + 1);
    CHECK(! world.player.dead);
    CHECK(world.level == 0 && world.layout().level == 0);
}

static void test_crystals_are_rarer_on_the_later_floors()
{
    int crystals[2] = {};
    for(unsigned seed = 1; seed <= 1000; ++seed)
    {
        for(int level : { 0, 1 })
        {
            World world = around(3, seed);
            world.level = level;
            world.enter(0, Side::down);
            world.waiting = false;
            world.wave_left = 0;
            put_zombie(world, at(100, 90));
            put_deadly_shot(world, at(100, 90));
            run(world, 4);
            CHECK(! world.combat());
            for(const Pickup& pickup : world.floor.rooms[0].loot) crystals[level] += pickup.kind == PickupKind::crystal;
        }
    }
    CHECK(crystals[0] > 160 && crystals[0] < 240);
    CHECK(crystals[1] > 70 && crystals[1] < 130);
}

// How many shots of a player without items it takes
static int shots_for(int hit_points)
{
    return (hit_points + base.damage - 1) / base.damage;
}

static void test_enemies_and_bosses_take_more_shots_on_every_floor()
{
    for(int level = 0; level < level_count; ++level)
    {
        World world = around(3);
        world.level = level;
        world.enter(0, Side::down);
        start_wave(world);
        CHECK(run_until(world, 600, "", [&]{ return living(world) > 0; }));
        CHECK(shots_for(world.enemies[0].hit_points) == first_floor_shots + level);
        CHECK(shots_for(fight(BossKind(level)).boss.hit_points) == boss_shots * (level + 1));
    }
}

static void test_the_one_after_a_blue_enemy_is_as_strong_as_its_floor()
{
    World world = arena();
    world.level = 2;
    world.floor.rooms[0].cleared = false;
    const Enemy& enemy = put_enemy(world, EnemyKind::warrior, at(200, 60), EnemyColour::blue);
    put_deadly_shot(world, enemy.position);
    world.step(Input());
    CHECK(enemy.state == EnemyState::dying);
    CHECK(run_until(world, dying_frames + 1, "", [&]{ return living(world) == 1; }));
    CHECK(shots_for(enemy.hit_points) == first_floor_shots + world.level);
}

// --- rat

static void test_the_rat_runs_and_stands_to_attack()
{
    World world = fight(BossKind::rat);
    CHECK(world.boss.kind == BossKind::rat);
    CHECK(world.boss.hit_points == hit_points_of(BossKind::rat));
    int ran = 0;
    int attacks = 0;
    for(int i = 0; i < 60 * 60; ++i)
    {
        // Always somewhere else, so it has somewhere to run
        world.player.position = i / 200 % 2 ? at(40, 40) : at(280, 140);
        const Vec before = world.boss.position;
        const bool attacked = world.boss.attacking;
        world.step(Input());
        const bool moved = world.boss.position.x != before.x || world.boss.position.y != before.y;
        if(world.boss.attacking && ! attacked)
        {
            CHECK(ran >= rat_run_min - 1 && ran <= rat_run_max + 1);
            ran = 0;
            ++attacks;
        }
        CHECK(! (attacked && world.boss.attacking && moved));
        ran += ! world.boss.attacking;
    }
    CHECK(attacks > 15);
}

static void test_the_rat_is_no_faster_than_fast_enemies()
{
    World world = fight(BossKind::rat);
    world.player.position = at(40, world.boss.position.y / unit);
    const int before = world.boss.position.x;
    run(world, 30);
    CHECK(before - world.boss.position.x == 30 * rat_speed);
    CHECK(rat_speed <= fast_speed);
}

static void check_attacks(BossKind kind, int thrown, EnemyKind helper, int helper_hit_points)
{
    const BossRules& rules = boss_rules[int(kind)];
    World world = fight(kind, 5);
    int seen[int(BossAttack::cauldron) + 1] = {};
    for(int i = 0; i < 300 * 60; ++i)
    {
        const bool hits = world.boss.attack != BossAttack::leap && world.boss.attacking == boss_attack_frames - boss_attack_hit + 1;
        seen[int(BossAttack::leap)] += world.boss.attack == BossAttack::leap && world.boss.attacking == 1;
        if(hits)
        {
            for(EnemyShot& shot : world.enemy_shots) shot.alive = false;
            for(Enemy& enemy : world.enemies) enemy = Enemy();
        }
        world.step(Input());
        CHECK(world.helpers() <= rules.helpers_alive);
        if(! hits) continue;
        ++seen[int(world.boss.attack)];
        const int shots = alive(world.enemy_shots);
        if(world.boss.attack == BossAttack::burst) CHECK(shots >= 6 && shots <= 8);
        if(world.boss.attack == BossAttack::globs)
        {
            CHECK(shots == thrown);
            for(const EnemyShot& shot : world.enemy_shots) CHECK(! shot.alive || shot.glob);
        }
        if(world.boss.attack == BossAttack::cauldron) CHECK(shots == 1 && world.enemy_shots[0].cauldron && world.enemy_shots[0].glob);
        if(world.boss.attack == BossAttack::ring) CHECK(shots == ring_shots);
        if(world.boss.attack == BossAttack::falls)
        {
            CHECK(shots == fall_count);
            for(const EnemyShot& shot : world.enemy_shots) CHECK(! shot.alive || shot.falls);
        }
        if(world.boss.attack != BossAttack::summon) continue;
        CHECK(world.helpers() >= rules.fewest_helpers && world.helpers() <= rules.most_helpers);
        for(const Enemy& enemy : world.enemies)
        {
            if(enemy.state == EnemyState::none) continue;
            CHECK(enemy.kind == helper && enemy.hit_points == helper_hit_points && enemy.state == EnemyState::chasing);
        }
    }
    CHECK(seen[int(BossAttack::burst)] && seen[int(BossAttack::summon)]);
    CHECK((seen[int(BossAttack::globs)] > 0) == (kind != BossKind::rat));
    CHECK((seen[int(BossAttack::ring)] > 0) == (kind == BossKind::troll));
    CHECK((seen[int(BossAttack::cauldron)] > 0) == (kind == BossKind::troll));
    CHECK((seen[int(BossAttack::falls)] > 0) == (kind != BossKind::spider));
    CHECK((seen[int(BossAttack::leap)] > 0) == (kind == BossKind::spider));
}

static void test_every_attack_has_its_size()
{
    check_attacks(BossKind::rat, 0, EnemyKind::ratling, ratling_hit_points);
    check_attacks(BossKind::spider, spider_web_count, EnemyKind::spiderling, spiderling_hit_points);
    check_attacks(BossKind::troll, troll_ball_count, EnemyKind::warrior, enemy_hit_points(3));
}

static void test_bags_land_one_after_another()
{
    World world = fight(BossKind::rat);
    world.boss.attack = BossAttack::falls;
    world.boss.attacking = boss_attack_frames - boss_attack_hit + 1;
    world.step(Input());
    int landed = 0;
    int last = 0;
    for(int frame = 1; landed < fall_count && frame < 1000; ++frame)
    {
        world.boss.clock = 100000;
        world.player.invulnerable = 10;
        world.step(Input());
        if(! (world.events & event_glob_lands)) continue;
        if(landed) CHECK(frame - last == fall_interval);
        last = frame;
        ++landed;
    }
    CHECK(landed == fall_count);
}

static void test_which_shots_of_the_bosses_poison_burn_and_slow()
{
    for(BossKind kind : { BossKind::slime, BossKind::rat, BossKind::spider, BossKind::troll })
    {
        const BossRules& rules = boss_rules[int(kind)];
        for(int i = 0; i < rules.attack_count; ++i)
        {
            World world = fight(kind);
            world.boss.attack = rules.attacks[i];
            world.boss.attacking = rules.attacks[i] == BossAttack::leap ? leap_frames : boss_attack_frames;
            const bool poisons = (kind == BossKind::spider && rules.attacks[i] == BossAttack::burst) ||
                                 (kind == BossKind::rat && rules.attacks[i] == BossAttack::falls);
            const bool slows = kind == BossKind::spider && rules.attacks[i] != BossAttack::burst;
            const bool burns = kind == BossKind::troll && rules.attacks[i] != BossAttack::globs && rules.attacks[i] != BossAttack::falls;
            int shots = 0;
            for(int frame = 0; frame < 2 * pile_stay_frames; ++frame)
            {
                world.boss.clock = 100000;
                world.player.invulnerable = 10;
                world.step(Input());
                for(const EnemyShot& shot : world.enemy_shots)
                {
                    if(! shot.alive || shot.glob || shot.falls) continue;
                    ++shots;
                    CHECK(shot.poisons == poisons && shot.burns == burns && shot.slows == slows);
                }
            }
            CHECK((shots > 0) == (rules.attacks[i] != BossAttack::summon));
        }
    }
}

static void test_bags_fall_and_burst_where_they_land()
{
    World world = fight(BossKind::rat);
    world.boss.clock = 100000;
    world.player.position = at(40, 40);
    world.enemy_shots[0] = EnemyShot();
    world.enemy_shots[0].alive = world.enemy_shots[0].falls = true;
    world.enemy_shots[0].position = at(240, 140);
    world.enemy_shots[0].left = 2;
    world.step(Input());
    CHECK(alive(world.enemy_shots) == 1 && world.enemy_shots[0].falls);
    world.step(Input());
    CHECK(alive(world.enemy_shots) == 5 && ! world.enemy_shots[0].falls);
}

// --- spider

static void test_the_spider_dies_on_the_floor()
{
    World world = fight(BossKind::spider);
    world.boss.attack = BossAttack::leap;
    world.boss.attacking = leap_land + leap_fall + leap_warn;
    CHECK(world.boss.height());
    world.kill_all();
    CHECK(world.boss.state == BossState::dying && ! world.boss.height());
}

static void test_the_spider_dashes_and_rests()
{
    World world = fight(BossKind::spider);
    CHECK(world.boss.hit_points == hit_points_of(BossKind::spider));
    int ran = 0;
    int stood = 0;
    int attacks = 0;
    for(int i = 0; i < 60 * 60; ++i)
    {
        // Always far away, so it has somewhere to run
        world.player.position = world.boss.position.x < 160 * unit ? at(280, 140) : at(40, 40);
        const Vec before = world.boss.position;
        const bool attacked = world.boss.attacking;
        world.step(Input());
        const int dx = world.boss.position.x - before.x;
        const int dy = world.boss.position.y - before.y;
        if(world.boss.attacking && ! attacked)
        {
            if(attacks++) CHECK(stood == spider_rest);
            CHECK(ran >= spider_run_min - 1 && ran <= spider_run_max + 1);
            ran = 0;
            stood = 0;
        }
        else if(! attacked)
        {
            const bool runs = dx || dy;
            if(runs) CHECK(std::abs(std::sqrt(double(dx) * dx + double(dy) * dy) - spider_speed) < 4);
            CHECK(runs || ! ran);
            ran += runs;
            stood += ! runs;
        }
    }
    CHECK(attacks > 12);
    CHECK(spider_speed > stats_of(0).speed);
}

// Right before the spider leaves the ground
static World leaping()
{
    World world = fight(BossKind::spider);
    world.boss.position = at(100, 90);
    world.player.position = at(220, 90);
    world.boss.attack = BossAttack::leap;
    world.boss.attacking = leap_frames;
    world.boss.clock = 10000;
    run(world, leap_windup);
    CHECK(! world.boss.height() && world.boss.position.x == at(100, 90).x);
    return world;
}

static void test_the_spider_lands_where_its_shadow_held_still()
{
    World world = leaping();
    run(world, leap_follow);
    CHECK(world.boss.height() == leap_height);
    const Vec shadow = world.boss.position;
    CHECK(std::abs(shadow.x - at(100, 90).x - leap_follow * leap_speed) < unit);
    world.player.position = at(40, 40);
    run(world, leap_warn);
    CHECK(world.boss.height() == leap_height);
    run(world, leap_fall - 1);
    CHECK(world.boss.height() > 0 && world.boss.height() < leap_height && ! alive(world.enemy_shots));
    run(world, 1);
    CHECK(! world.boss.height() && alive(world.enemy_shots) == 16);
    CHECK(world.boss.position.x == shadow.x && world.boss.position.y == shadow.y);
    run(world, leap_land);
    CHECK(! world.boss.attacking);
}

static void test_the_spider_neither_hurts_nor_is_hurt_in_the_air()
{
    World world = leaping();
    run(world, 20);
    for(bool air : { true, false })
    {
        if(! air) run_until(world, leap_frames, "", [&]{ return ! world.boss.height(); });
        for(EnemyShot& shot : world.enemy_shots) shot.alive = false;
        world.player.invulnerable = 0;
        world.player.position = world.boss.position;
        const int hearts = world.player.half_hearts;
        const int hit_points = world.boss.hit_points;
        put_deadly_shot(world, world.boss.position);
        world.step(Input());
        CHECK((world.player.half_hearts == hearts) == air);
        CHECK((world.boss.hit_points == hit_points) == air);
    }
}

static void test_ratlings_go_with_the_rat()
{
    World last = fight(BossKind::rat);
    put_enemy(last, EnemyKind::ratling, at(60, 40));
    CHECK(last.helpers() == 1);
    put_deadly_shot(last, last.boss.position);
    last.step(Input());
    CHECK(last.boss.state == BossState::dying);
    CHECK(last.helpers() == 0);
}

static void test_no_name_shows_in_the_well()
{
    World world;
    world.start_in_well(1);
    CHECK(! world.level_left);
}

static void test_only_the_first_floor_leads_to_the_well()
{
    for(unsigned seed = 1; seed <= 50; ++seed)
    {
        World world;
        world.start(seed);
        CHECK(world.door(Side::down) != DoorState::none);
        world.go_to_floor(1);
        CHECK((world.door(Side::down) == DoorState::none) == (world.floor.rooms[start_room].next[int(Side::down)] < 0));
    }
}

// --- troll

static void test_the_troll_attacks_at_a_fixed_interval()
{
    World world = fight(BossKind::troll);
    CHECK(world.boss.hit_points == hit_points_of(BossKind::troll));
    int last = 0;
    int attacks = 0;
    for(int frame = 1; frame < 60 * 60; ++frame)
    {
        const bool attacked = world.boss.attacking;
        world.step(Input());
        if(attacked || ! world.boss.attacking) continue;
        if(attacks++) CHECK(frame - last == troll_walk + boss_attack_frames);
        last = frame;
    }
    CHECK(attacks > 25);
}

// The troll throws them while the player stands in the middle, then stays away
static World with_piles(unsigned seed)
{
    World world = fight(BossKind::troll, seed);
    world.boss.attack = BossAttack::falls;
    world.boss.attacking = boss_attack_frames - boss_attack_hit + 1;
    world.step(Input());
    CHECK(alive(world.enemy_shots) == fall_count);
    world.boss.clock = 100000;
    return world;
}

static void keep_away(World& world)
{
    world.boss.position = at(160, 90);
    world.boss.attacking = 0;
    world.boss.clock = 100000;
    world.player.invulnerable = 10;
}

static void test_bone_piles_fall_and_lie()
{
    for(unsigned seed = 1; seed <= 50; ++seed)
    {
        World world = with_piles(seed);
        for(const EnemyShot& shot : world.enemy_shots)
        {
            if(! shot.alive) continue;
            CHECK(shot.falls && world.is_free(body_at(shot.position, 8, 6)));
            const int x = (shot.position.x - world.player.position.x) / unit;
            const int y = (shot.position.y - world.player.position.y) / unit;
            CHECK(x * x + y * y >= fall_distance * fall_distance);
        }
        // Far from all of them they stay, however long they fall
        for(EnemyShot& shot : world.enemy_shots) if(shot.alive) shot.position = at(280, 140);
        world.player.position = at(40, 40);
        for(int i = 0; i < 300; ++i) { keep_away(world); world.step(Input()); }
        CHECK(alive(world.enemy_shots) == fall_count);
        for(int i = 0; i < pile_stay_frames; ++i) { keep_away(world); world.step(Input()); }
        for(const EnemyShot& shot : world.enemy_shots) CHECK(! shot.alive || ! shot.falls);
    }
}

static World with_one_pile(int left)
{
    World world = fight(BossKind::troll);
    keep_away(world);
    world.player.position = at(40, 40);
    world.enemy_shots[0] = EnemyShot();
    world.enemy_shots[0].alive = world.enemy_shots[0].falls = true;
    world.enemy_shots[0].position = at(240, 140);
    world.enemy_shots[0].left = left;
    return world;
}

static void test_a_bone_pile_bursts_when_the_player_comes_near_or_a_shot_hits_it()
{
    World near = with_one_pile(0);
    near.player.position = at(240 - pile_reach + 2, 140);
    near.step(Input());
    CHECK(alive(near.enemy_shots) == glob_drops && ! near.enemy_shots[0].falls);

    World falling = with_one_pile(20);
    falling.player.position = at(240, 140);
    falling.step(Input());
    CHECK(alive(falling.enemy_shots) == 1 && falling.enemy_shots[0].falls);

    World shot_at = with_one_pile(0);
    put_deadly_shot(shot_at, at(240, 140));
    shot_at.step(Input());
    CHECK(alive(shot_at.enemy_shots) == glob_drops && ! shot_at.enemy_shots[0].falls);
    CHECK(! shot_at.shots[0].alive);

    World pierced = with_one_pile(0);
    pierced.stats.pierces = true;
    put_deadly_shot(pierced, at(240, 140));
    pierced.step(Input());
    CHECK(alive(pierced.enemy_shots) == glob_drops && pierced.shots[0].alive);
}

static void test_the_piles_vanish_with_the_troll()
{
    World world = with_one_pile(0);
    world.kill_all();
    world.step(Input());
    CHECK(! alive(world.enemy_shots));
}

int main()
{
    test_the_troll_attacks_at_a_fixed_interval();
    test_bone_piles_fall_and_lie();
    test_a_bone_pile_bursts_when_the_player_comes_near_or_a_shot_hits_it();
    test_the_piles_vanish_with_the_troll();
    test_only_the_first_floor_leads_to_the_well();
    test_no_name_shows_in_the_well();
    test_the_exit_leads_to_the_middle_of_the_next_floor();
    test_the_player_keeps_everything_on_the_way_up();
    test_the_name_of_a_floor_shows_for_a_while();
    test_a_run_offers_two_different_items_on_every_floor();
    test_every_boss_leaves_an_item();
    test_a_boss_leaves_nothing_once_every_item_was_drawn();
    test_a_death_leads_back_to_the_first_floor();
    test_crystals_are_rarer_on_the_later_floors();
    test_enemies_and_bosses_take_more_shots_on_every_floor();
    test_the_one_after_a_blue_enemy_is_as_strong_as_its_floor();
    test_the_rat_runs_and_stands_to_attack();
    test_the_rat_is_no_faster_than_fast_enemies();
    test_every_attack_has_its_size();
    test_bags_fall_and_burst_where_they_land();
    test_which_shots_of_the_bosses_poison_burn_and_slow();
    test_bags_land_one_after_another();
    test_the_spider_dies_on_the_floor();
    test_the_spider_dashes_and_rests();
    test_the_spider_lands_where_its_shadow_held_still();
    test_the_spider_neither_hurts_nor_is_hurt_in_the_air();
    test_ratlings_go_with_the_rat();
    return report();
}
