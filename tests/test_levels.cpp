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
    run_until(world, 100, keys[int(side)], [&]{ return world.finished || world.level != level; });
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
            CHECK(! world.finished);
            CHECK(world.fade() == fade_frames);
            CHECK(world.room == start_room);
            CHECK(world.layout().level == level);
            CHECK(world.waiting);
            CHECK(! world.floor.rooms[world.floor.boss].visited);
            CHECK(std::abs(world.player.position.x - 160 * unit) < 20 * unit && std::abs(world.player.position.y - 90 * unit) < 20 * unit);
            CHECK(world.is_free(body_at(world.player.position, player_half_width, player_half_height)));
            CHECK(world.climbs);
            run(world, climb_slowness * (fade_frames - 1));
            CHECK(world.fade() && world.climbs);
            run(world, 2 * climb_slowness);
            CHECK(! world.fade() && ! world.climbs);
        }
        leave_floor(world);
        CHECK(world.finished);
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
        unsigned seen = 0;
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
            run(world, 2);
            CHECK(! world.combat());
            for(const Pickup& pickup : world.floor.rooms[0].loot) crystals[level] += pickup.kind == PickupKind::crystal;
        }
    }
    CHECK(crystals[0] > 160 && crystals[0] < 240);
    CHECK(crystals[1] > 70 && crystals[1] < 130);
}

// --- rat

static void test_the_rat_runs_and_stands_to_attack()
{
    World world = fight(BossKind::rat);
    CHECK(world.boss.kind == BossKind::rat);
    CHECK(world.boss.hit_points == rat_hit_points);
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
    World world = fight(kind, 5);
    int seen[int(BossAttack::leap) + 1] = {};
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
        CHECK(world.helpers() <= max_helpers);
        if(! hits) continue;
        ++seen[int(world.boss.attack)];
        const int shots = alive(world.enemy_shots);
        if(world.boss.attack == BossAttack::burst) CHECK(shots >= 6 && shots <= 8);
        if(world.boss.attack == BossAttack::globs)
        {
            CHECK(shots == thrown);
            for(const EnemyShot& shot : world.enemy_shots) CHECK(! shot.alive || shot.glob);
        }
        if(world.boss.attack != BossAttack::summon) continue;
        CHECK(world.helpers() >= 2 && world.helpers() <= 3);
        for(const Enemy& enemy : world.enemies)
        {
            if(enemy.state == EnemyState::none) continue;
            CHECK(enemy.kind == helper && enemy.hit_points == helper_hit_points);
        }
    }
    CHECK(seen[int(BossAttack::burst)] && seen[int(BossAttack::globs)] && seen[int(BossAttack::summon)]);
    CHECK(! seen[int(BossAttack::ring)]);
    CHECK((seen[int(BossAttack::leap)] > 0) == (kind == BossKind::spider));
}

static void test_every_attack_has_its_size()
{
    check_attacks(BossKind::rat, rat_bag_count, EnemyKind::ratling, ratling_hit_points);
    check_attacks(BossKind::spider, spider_web_count, EnemyKind::spiderling, spiderling_hit_points);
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
    CHECK(world.boss.hit_points == spider_hit_points);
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

int main()
{
    test_only_the_first_floor_leads_to_the_well();
    test_no_name_shows_in_the_well();
    test_the_exit_leads_to_the_middle_of_the_next_floor();
    test_the_player_keeps_everything_on_the_way_up();
    test_the_name_of_a_floor_shows_for_a_while();
    test_a_run_offers_two_different_items_on_every_floor();
    test_a_death_leads_back_to_the_first_floor();
    test_crystals_are_rarer_on_the_later_floors();
    test_the_rat_runs_and_stands_to_attack();
    test_the_rat_is_no_faster_than_fast_enemies();
    test_every_attack_has_its_size();
    test_the_spider_dies_on_the_floor();
    test_the_spider_dashes_and_rests();
    test_the_spider_lands_where_its_shadow_held_still();
    test_the_spider_neither_hurts_nor_is_hurt_in_the_air();
    test_ratlings_go_with_the_rat();
    return report();
}
