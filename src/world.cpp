#include "world.h"

#include "licences.h"

#include <algorithm>
#include <initializer_list>

namespace game
{

namespace
{
    constexpr int near_x = 28;                     // where an arriving player or enemy stands inside a door
    constexpr int far_x = 292;
    constexpr int near_y = 28;
    constexpr int far_y = 152;
    constexpr int door_x = 160;
    constexpr int door_y = 90;
    constexpr int door_reach = 14;                 // how far a door's corridor overlaps the playfield
    constexpr int leave_margin = 12;
    constexpr int chest_reach = 3;                 // more than a step of the fastest player, who stops that far off
    constexpr int staff_offset = 6;
    constexpr int staff_lift = 15;
    constexpr int shot_half = 2;
    constexpr int circle_growth = unit / 4;         // px per frame, as a shot comes or goes
    constexpr int seek_slope = 57;                 // a degree per frame, as in the original
    constexpr int bone_slope = 48;                 // 72 degrees per second, as in the original
    constexpr int diagonal = 181;                  // unit / sqrt(2)
    constexpr int glob_speed = 384;
    constexpr int glob_min_frames = 30;
    constexpr int glob_spread = 30;
    constexpr int glob_drop_range = 40 * unit;
    constexpr int full_turn = 1024;
    constexpr int idle_min_frames = 120;
    constexpr int detour_frames = 60;
    constexpr int look_ahead = 3;                  // steps of two cells
    constexpr int idle_max_frames = 240;
    constexpr int far_away = 1 << 30;
    constexpr int first_staffs = 1;
    constexpr int first_keys = 1;

    // Shares in percent, each up to which a draw means it
    constexpr int reward_key = 21;
    constexpr int reward_half_heart = 42;
    constexpr int reward_heart = 55;
    constexpr int reward_crystal = 75;
    constexpr int reward_use = 7;                  // on top of the crystals
    constexpr int later_reward_crystal = 65;       // on every floor but the first
    constexpr int chest_empty = 20;                // drawn one after the other, as in the original
    constexpr int chest_use = 60;
    constexpr int chest_key = 46;
    constexpr int chest_half_heart = 72;
    constexpr int package_key = 35;
    constexpr int package_half_heart = 70;
    constexpr int package_heart = 91;
    constexpr int carrier = 60;                    // of a wave's colour

    constexpr unsigned char unreachable = 255;

    constexpr short quarter_sine[] = { 0, 25, 50, 74, 98, 121, 142, 162, 181, 198, 213, 226, 237, 245, 251, 255, 256 };

    // Sine in 1/256 of an angle in 1/1024 turns
    [[nodiscard]] int sine(int angle)
    {
        angle &= full_turn - 1;
        const bool negative = angle >= full_turn / 2;
        angle &= full_turn / 2 - 1;

        if(angle > full_turn / 4)
        {
            angle = full_turn / 2 - angle;
        }

        const int index = angle / 16;
        const int low = quarter_sine[index];
        const int value = angle % 16 ? low + (quarter_sine[index + 1] - low) * (angle % 16) / 16 : low;
        return negative ? -value : value;
    }

    [[nodiscard]] Vec turned(const Vec& vector, int angle)
    {
        const int sin = sine(angle);
        const int cos = sine(angle + full_turn / 4);
        return { (vector.x * cos - vector.y * sin) / unit, (vector.x * sin + vector.y * cos) / unit };
    }

    // How far a waving shot gets ahead in a frame, in 1/256 of its way along the curve, by where in the wave it is
    struct Paces
    {
        short values[32];
    };

    [[nodiscard]] constexpr Paces make_paces()
    {
        Paces result = {};

        for(int i = 0; i < 32; ++i)
        {
            const int step = i % 16;
            const int sine = quarter_sine[step <= 8 ? 2 * (8 - step) : 2 * (step - 8)];
            // The steepest rise is 2 pi times the height by the length
            const int rise = sine * 6283 / 1000 * wave_height / wave_length;
            int root = 256;

            while((root + 1) * (root + 1) <= unit * unit + rise * rise)
            {
                ++root;
            }

            result.values[i] = short(unit * unit / root);
        }

        return result;
    }

    constexpr Paces paces = make_paces();

    [[nodiscard]] int absolute(int value)
    {
        return value < 0 ? -value : value;
    }

    [[nodiscard]] int limited(int value, int low, int high)
    {
        return value < low ? low : (value > high ? high : value);
    }

    [[nodiscard]] int square_root(int value)
    {
        int result = 0;
        int bit = 1 << 30;

        while(bit > value)
        {
            bit >>= 2;
        }

        while(bit)
        {
            if(value >= result + bit)
            {
                value -= result + bit;
                result = (result >> 1) + bit;
            }
            else
            {
                result >>= 1;
            }

            bit >>= 2;
        }

        return result;
    }

    // Square of the distance in whole pixels
    [[nodiscard]] int distance_squared(const Vec& a, const Vec& b)
    {
        const int dx = (a.x - b.x) / unit;
        const int dy = (a.y - b.y) / unit;
        return dx * dx + dy * dy;
    }

    // Vector of the given length towards a target, both in 1/256 px
    [[nodiscard]] Vec towards(const Vec& from, const Vec& to, int length)
    {
        const int dx = (to.x - from.x) / 16;
        const int dy = (to.y - from.y) / 16;
        const int distance = square_root(dx * dx + dy * dy);

        if(! distance)
        {
            return {};
        }

        return { dx * length / distance, dy * length / distance };
    }

    [[nodiscard]] constexpr bool inside(const Rect& body, const Rect& area)
    {
        return body.x >= area.x && body.y >= area.y && body.x + body.w <= area.x + area.w &&
                body.y + body.h <= area.y + area.h;
    }

    [[nodiscard]] Rect corridor(Side side)
    {
        switch(side)
        {
        case Side::up:
            return { door_x - door_half_width, 0, door_half_width * 2, playfield.y + door_reach };
        case Side::down:
            return { door_x - door_half_width, playfield.y + playfield.h - door_reach, door_half_width * 2,
                     playfield.y + door_reach };
        case Side::left:
            return { 0, door_y - door_half_width, playfield.x + door_reach, door_half_width * 2 };
        default:
            return { playfield.x + playfield.w - door_reach, door_y - door_half_width, playfield.x + door_reach,
                     door_half_width * 2 };
        }
    }

    [[nodiscard]] Vec inside_door(Side side)
    {
        constexpr Vec places[] = { { door_x * unit, near_y * unit }, { far_x * unit, door_y * unit },
                                   { door_x * unit, far_y * unit }, { near_x * unit, door_y * unit } };
        return places[int(side)];
    }

    [[nodiscard]] Side facing_of(const Vec& movement, Side current)
    {
        if(! movement.x && ! movement.y)
        {
            return current;
        }

        if(absolute(movement.x) >= absolute(movement.y))
        {
            return movement.x < 0 ? Side::left : Side::right;
        }

        return movement.y < 0 ? Side::up : Side::down;
    }

    // Where an orb is seen, which decides whom it hits
    [[nodiscard]] Rect orb_at(const Vec& ground, int half = shot_half)
    {
        Rect body = body_at(ground, half, half);
        body.y -= shot_height;
        return body;
    }

    [[nodiscard]] int cell_of(const Vec& position)
    {
        return limited((position.y / unit - playfield.y) / 8, 0, rows - 1) * columns +
                limited((position.x / unit - playfield.x) / 8, 0, columns - 1);
    }

    constexpr Vec centre_of(int cell)
    {
        return { (playfield.x + cell % columns * 8 + 4) * unit, (playfield.y + cell / columns * 8 + 4) * unit };
    }

    // Inlined, so it runs from fast memory with is_free
    template<class Any>
    [[gnu::always_inline]] constexpr bool hits_obstacle(const Any* obstacles, int count, const Rect& body, bool high_only)
    {
        for(int i = 0; i < count; ++i)
        {
            const Any& obstacle = obstacles[i];

            if(overlaps(body, obstacle.footprint) && ! (high_only && obstacle.shoot_over))
            {
                return true;
            }
        }

        return false;
    }

    constexpr int way_left = 1;
    constexpr int way_right = 2;
    constexpr int way_up = 4;
    constexpr int way_down = 8;
    constexpr int way_open = 16;

    struct WalkMaps
    {
        Cell cells[layout_count][game::cells];
    };

    // The obstacles around a cell, all that matter for its place and the ways out of it
    struct Close
    {
        Rect footprints[max_obstacles];
        int count = 0;

        constexpr void add(const Rect& footprint, const Rect& area)
        {
            if(overlaps(footprint, area))
            {
                footprints[count++] = footprint;
            }
        }

        [[nodiscard]] constexpr bool leaves(const Rect& body) const
        {
            for(int i = 0; i < count; ++i)
            {
                if(overlaps(body, footprints[i]))
                {
                    return false;
                }
            }

            return inside(body, playfield);
        }
    };

    constexpr Rect walker_at(int cell, int x, int y)
    {
        const Vec centre = centre_of(cell);
        return { centre.x / unit + x - enemy_walk_half_width, centre.y / unit + y - enemy_walk_half_height,
                 2 * enemy_walk_half_width, 2 * enemy_walk_half_height };
    }

    // Whether a body gets from one place to another, first along one axis and then along the other
    constexpr bool connects(const Close& close, const Rect& from, const Rect& to)
    {
        const int x = from.x < to.x ? from.x : to.x;
        const int y = from.y < to.y ? from.y : to.y;
        const int w = from.w + (from.x < to.x ? to.x - from.x : from.x - to.x);
        const int h = from.h + (from.y < to.y ? to.y - from.y : from.y - to.y);
        return (close.leaves({ x, from.y, w, from.h }) && close.leaves({ to.x, y, to.w, h })) ||
                (close.leaves({ from.x, y, from.w, h }) && close.leaves({ x, to.y, w, to.h }));
    }

    constexpr Cell walk_cell(const Close& close, int cell)
    {
        const Rect middle = walker_at(cell, 0, 0);

        for(int y : { 0, -1, 1, -2, 2, -3, 3, -4 })
        {
            for(int x : { 0, -1, 1, -2, 2, -3, 3, -4 })
            {
                if(close.leaves({ middle.x + x, middle.y + y, middle.w, middle.h }))
                {
                    return { static_cast<signed char>(x), static_cast<signed char>(y), way_open };
                }
            }
        }

        return {};
    }

    // What an enemy walking in a cell can touch, also on the way to the cells to the left and above
    constexpr Rect surroundings(int cell)
    {
        const Rect middle = walker_at(cell, 0, 0);
        return { middle.x - 12, middle.y - 12, middle.w + 16, middle.h + 16 };
    }

    constexpr void link(Cell* map, int from, int to, int way, int back, const Close& close)
    {
        const bool linked = map[from].ways && map[to].ways && connects(close, walker_at(from, map[from].x, map[from].y),
                                                                       walker_at(to, map[to].x, map[to].y));
        map[from].ways = static_cast<unsigned char>(linked ? map[from].ways | way : map[from].ways & ~way);
        map[to].ways = static_cast<unsigned char>(linked ? map[to].ways | back : map[to].ways & ~back);
    }

    constexpr WalkMaps make_walk_maps()
    {
        WalkMaps result = {};

        for(int index = 0; index < layout_count; ++index)
        {
            const RoomLayout& layout = room_layouts[index];
            Cell* map = result.cells[index];

            for(int i = 0; i < cells; ++i)
            {
                Close close;

                for(int j = 0; j < layout.obstacle_count; ++j)
                {
                    close.add(layout.obstacles[j].footprint, surroundings(i));
                }

                map[i] = walk_cell(close, i);

                if(i % columns)
                {
                    link(map, i, i - 1, way_left, way_right, close);
                }

                if(i >= columns)
                {
                    link(map, i, i - columns, way_up, way_down, close);
                }
            }
        }

        return result;
    }

    constexpr WalkMaps walk_maps = make_walk_maps();

    constexpr int plan_steps = 2 * rows;           // first every cell's place, then the ways between them

    [[nodiscard]] Vec point_of(const Cell* map, int cell)
    {
        const Vec centre = centre_of(cell);
        return { centre.x + map[cell].x * unit, centre.y + map[cell].y * unit };
    }

    // The cell of a place, or the nearest one with room for an enemy
    [[nodiscard]] int open_cell(const Cell* map, const Vec& position)
    {
        const int cell = cell_of(position);
        int best = cell;
        int nearest = far_away;

        for(int ring = 1; ring <= 4 && ! map[best].ways; ++ring)
        {
            for(int row = cell / columns - ring; row <= cell / columns + ring; ++row)
            {
                for(int column = cell % columns - ring; column <= cell % columns + ring; ++column)
                {
                    const int i = row * columns + column;

                    if(row < 0 || row >= rows || column < 0 || column >= columns || ! map[i].ways)
                    {
                        continue;
                    }

                    const int distance = distance_squared(point_of(map, i), position);

                    if(distance < nearest)
                    {
                        nearest = distance;
                        best = i;
                    }
                }
            }
        }

        return best;
    }

    // The nearest cell from which an enemy touches a goal that reaches so far from its middle, -1 for none
    [[nodiscard]] int touching_cell(const Cell* map, const Vec& goal, int half_width, int half_height)
    {
        const int cell = cell_of(goal);
        int best = -1;
        int nearest = far_away;

        for(int row = cell / columns - 2; row <= cell / columns + 2; ++row)
        {
            for(int column = cell % columns - 2; column <= cell % columns + 2; ++column)
            {
                const int i = row * columns + column;

                if(row < 0 || row >= rows || column < 0 || column >= columns || ! map[i].ways)
                {
                    continue;
                }

                const Vec place = point_of(map, i);
                const int distance = distance_squared(place, goal);

                if(distance < nearest && absolute(place.x - goal.x) < (half_width + enemy_walk_half_width) * unit &&
                        absolute(place.y - goal.y) < (half_height + enemy_walk_half_height) * unit)
                {
                    nearest = distance;
                    best = i;
                }
            }
        }

        return best;
    }

    [[nodiscard]] bool was_moved(const Standing& obstacle, const Obstacle& first)
    {
        return obstacle.footprint.x != first.footprint.x || obstacle.footprint.y != first.footprint.y;
    }

    // The middle of a door's inner edge
    [[nodiscard]] Vec edge_of(Side side)
    {
        constexpr Vec places[] = { { door_x * unit, playfield.y * unit }, { (playfield.x + playfield.w) * unit, door_y * unit },
                                   { door_x * unit, (playfield.y + playfield.h) * unit }, { playfield.x * unit, door_y * unit } };
        return places[int(side)];
    }

    [[nodiscard]] bool fights(const Enemy& enemy)
    {
        return enemy.state == EnemyState::entering || enemy.state == EnemyState::chasing;
    }

    void inflict(Status& status, bool catches, int frames)
    {
        status.left = catches && frames > status.left ? frames : status.left;
    }

    void ignite(Status& burning, bool catches)
    {
        inflict(burning, catches, burn_frames);
    }

    // Goes on by a frame, and whether it hurts in this one
    [[nodiscard]] bool hurts(Status& status, int beat)
    {
        status.beat = status.left ? status.beat + 1 : 0;
        status.left -= status.left > 0;
        const bool due = status.beat == beat;
        status.beat = due ? 0 : status.beat;
        return due;
    }

    struct Voice
    {
        Event idle;
        Event hurt;
        Event dies;
    };

    constexpr Voice skeleton_voice = { event_skeleton_idle, event_skeleton_hurt, event_skeleton_dies };
    constexpr Voice helper_voice = { event_slimelet_idle, event_enemy_hurt, event_slimelet_dies };

    // In the order of EnemyKind
    constexpr Voice voices[] = {
        { event_enemy_idle, event_enemy_hurt, event_enemy_dies }, skeleton_voice, skeleton_voice,
        { event_spider_idle, event_spider_hurt, event_spider_dies },
        { event_alchemist_idle, event_alchemist_hurt, event_alchemist_dies }, skeleton_voice, helper_voice, helper_voice, helper_voice
    };
    static_assert(sizeof(voices) / sizeof(voices[0]) == int(EnemyKind::spiderling) + 1);

    // On a slant it keeps its facing until the other axis clearly leads
    void turn(Enemy& enemy, const Vec& movement)
    {
        const Side side = facing_of(movement, enemy.facing);
        const bool sideways = enemy.facing == Side::left || enemy.facing == Side::right;
        const int along = absolute(sideways ? movement.x : movement.y);
        const int across = absolute(sideways ? movement.y : movement.x);

        if(side == opposite(enemy.facing) || across > along + along / 2)
        {
            enemy.facing = side;
        }
    }

    // Turns a flying thing towards its goal, by up to 1 / slope per frame
    [[nodiscard]] Vec steered(const Vec& position, const Vec& velocity, const Vec& goal, int speed, int slope)
    {
        const Vec way = { (goal.x - position.x) / 16, (goal.y - position.y) / 16 };
        const int ahead = way.x * velocity.x + way.y * velocity.y;
        const int aside = way.y * velocity.x - way.x * velocity.y;

        // Right on whoever cannot be hurt just now it flies on
        if(! way.x && ! way.y)
        {
            return velocity;
        }

        if(absolute(aside) <= ahead / slope)
        {
            return towards(position, goal, speed);
        }

        const int side = aside > 0 ? 64 : -64;
        return towards({}, { velocity.x * 64 - velocity.y * side / slope, velocity.y * 64 + velocity.x * side / slope }, speed);
    }

    // Between two attacks of whoever shoots
    [[nodiscard]] int interval_of(EnemyKind kind)
    {
        return kind == EnemyKind::spider ? small_spider_interval : kind == EnemyKind::alchemist ? alchemist_interval :
               kind == EnemyKind::thrower ? thrower_interval : mage_interval;
    }

    [[nodiscard]] int speed_of(const Enemy& enemy)
    {
        return enemy.kind >= EnemyKind::ratling || enemy.colour == EnemyColour::yellow ? fast_speed : enemy_speed;
    }

    // In half hearts
    [[nodiscard]] int damage_of(const Enemy& enemy)
    {
        return enemy.colour == EnemyColour::red ? 2 : 1;
    }

    [[nodiscard]] Rect hurtbox_of(const Enemy& enemy)
    {
        const int height = is_helper(enemy.kind) ? 10 : 20;
        return { enemy.position.x / unit - 8, enemy.position.y / unit - height, 16, height + 3 };
    }

    [[nodiscard]] Rect hurtbox_of(const Boss& boss)
    {
        return { boss.position.x / unit - 24, boss.position.y / unit - 36, 48, 42 };
    }

    [[nodiscard]] bool hits(const Rect& orb, const Enemy& enemy)
    {
        return fights(enemy) && overlaps(orb, hurtbox_of(enemy));
    }
}

Rect body_at(const Vec& position, int half_width, int half_height)
{
    return { position.x / unit - half_width, position.y / unit - half_height, half_width * 2, half_height * 2 };
}

void World::start(unsigned seed)
{
    _random = Random(seed);
    _drawn = 0;
    _frame = 0;
    _transition = 0;
    opening = 0;
    in_well = false;
    in_courtyard = false;
    _laid_out = true;
    _to_well = false;
    _to_courtyard = false;
    _resets = false;
    climbs = false;
    _staff_used = false;
    events = 0;
    keys = first_keys;
    items = 0;
    books = Books();
    found_left = 0;
    box_waits = false;
    light = 0;
    juice_rooms = 0;
    regrowth = 0;
    bag = Bag();
    belladonna = Belladonna();
    orbit = 0;
    eye_flies = false;
    eye = Friend();
    skunk = Friend();
    _unpacking = 0;
    found_kind = PickupKind::item;
    carried = PickupKind::none;
    stats = stats_of(items);
    finished = false;
    player = Player();
    player.half_hearts = stats.half_hearts;
    player.since_shot = stats.fire_interval;
    player.since_swing = swing_interval;
    staffs_owned = first_staffs;
    recharge = 0;

    for(Staff& staff : staffs)
    {
        staff = Staff();
    }

    _enter_floor(0);
}

// Lays out a floor and puts the player into the middle of its first room
void World::_enter_floor(int next)
{
    level = next;
    level_left = found_frames;
    eye_flies |= (items & bit(Item::eye)) != 0;
    lay_out(floor, level, _random);

    for(int i = 0; i < floor.count; ++i)
    {
        Room& place = floor.rooms[i];
        const RoomLayout& plan = room_layouts[place.layout];

        if(plan.chest >= 0)
        {
            place.chest = _random.draw(2) ? Chest::locked : Chest::closed;
        }

        if(plan.item)
        {
            place.loot[0].position = { door_x * unit, door_y * unit };
            _put_item(place.loot[0]);
        }
    }

    _enter_first_room();
}

void World::_enter_first_room()
{
    enter(start_room, Side::down);
    _arrival = { 160 * unit, 98 * unit };
    player.position = _arrival;
    player.facing = Side::down;
    _place_friends();
}

// A little ahead of the player, who has just come in
void World::_place_friends()
{
    const Vec out = outwards(_arrived);
    const Vec ahead = { player.position.x - out.x * friend_ahead * unit, player.position.y - out.y * friend_ahead * unit };
    eye.position = ahead;
    skunk.position = is_free(body_at(ahead, skunk_half_width, skunk_half_height)) ? ahead : player.position;
    eye.target = skunk.target = -1;
}

// The coin is spent, all else stays
void World::_revive()
{
    items &= ~bit(Item::ferry_coin);
    player.dead = 0;
    player.burning = player.poisoned = {};
    player.slowed = 0;
    player.half_hearts = stats.half_hearts;
    _enter_first_room();
    _transition = fade_frames;
    events |= event_heal;
}

void World::start_in_well(unsigned seed, bool after_story)
{
    start(seed);
    in_well = true;
    opening = well_open_frames + (after_story ? well_dark_frames : 0);
    level_left = 0;
    _laid_out = false;
    _transition = fade_frames;
    waiting = false;
    wave_left = 0;
    player.position = { well_x * unit, well_y * unit };
    floor.rooms[room].visited = false;

    for(Standing& obstacle : obstacles)
    {
        obstacle = Standing();
    }
}

// Its water and picture are loaded again behind the fade; the floor stays as it is
void World::_return_to_well()
{
    enter(start_room, Side::down);
    events &= ~static_cast<unsigned long long>(event_door_closes);
    level_left = 0;
    _to_well = false;
    in_well = true;
    waiting = false;
    wave_left = 0;
    player.position = { well_x * unit, (well_door + 6) * unit };
    player.facing = Side::down;

    for(Standing& obstacle : obstacles)
    {
        obstacle = Standing();
    }
}

bool World::_leads_to_well(Side side) const
{
    return side == Side::down && room == start_room && ! level && floor.rooms[room].next[int(side)] < 0;
}

void World::_leave_well()
{
    if(_laid_out)
    {
        in_well = false;
        enter(start_room, Side::down);
        player.facing = Side::up;
        return;
    }

    start(unsigned(_random.draw(1 << 24)) + unsigned(_frame));
    enter(start_room, Side::down);
    player.facing = Side::up;
    staffs[0] = { true, { door_x * unit, (door_y - 8) * unit }, staff_half_hearts, 0, 0, 0 };
    _staff_fields[0].goal = -1;
    staff_marked = true;
    _transition = fade_frames;
}

void World::enter(int new_room, Side side)
{
    room = new_room;
    _reward_wait = 0;

    if(juice_rooms && ! floor.rooms[room].visited && ! --juice_rooms)
    {
        stats = stats_of(items, books);
    }

    const bool is_new = ! floor.rooms[room].visited;
    floor.rooms[room].visited = true;
    staff_marked = false;
    _arrived = side;
    _arrival = inside_door(side);
    player.position = _arrival;
    player.knockback = 0;
    const bool stays = _resets && skunk.here;
    eye = Friend();
    skunk = Friend();
    eye.here = eye_flies;
    skunk.here = stays || (is_new && items & bit(Item::skunk) && ! _random.draw(skunk_chance));
    wave_left = 0;
    wave_side = side;
    _wave_timer = spawn_interval;
    boss = Boss();

    for(Staff& staff : staffs)
    {
        if(staff.standing)
        {
            staff.standing = false;
            events |= event_pickup;
        }
    }

    for(Enemy& enemy : enemies)
    {
        enemy = Enemy();
    }

    for(Shot& shot : shots)
    {
        shot = Shot();
    }

    for(Shards& broken : shards)
    {
        broken = Shards();
    }

    for(EnemyShot& shot : enemy_shots)
    {
        shot = EnemyShot();
    }

    bag.left = 0;

    for(int i = 0; i < max_obstacles; ++i)
    {
        obstacles[i] = Standing();

        if(i < layout().obstacle_count)
        {
            const Obstacle& first = layout().obstacles[i];
            obstacles[i].position = { first.footprint.x * unit, first.footprint.y * unit };
            obstacles[i].footprint = first.footprint;
            obstacles[i].shoot_over = first.shoot_over;
            obstacles[i].movable = first.look == Look::crate || first.look == Look::barrel;
        }
    }

    for(int i = 0; i < cells; ++i)
    {
        _plan[i] = _map(true)[i];
    }

    _place_friends();
    _plan_step = plan_steps;
    _player_field.goal = -1;
    waiting = false;
    countdown = 0;
    _left_door = false;

    if(floor.rooms[room].cleared)
    {
        return;
    }

    if(floor.rooms[room].layout == boss_layout)
    {
        boss.kind = BossKind(level);
        boss.state = BossState::fighting;
        boss.position = { 160 * unit, 86 * unit };
        boss.hit_points = hit_points_of(boss.kind);
        boss.clock = _boss_pause();
        boss.idle = idle_max_frames;
        events |= event_boss_appears;
    }
    else if(layout().enemies)
    {
        waiting = true;
        wave_left = layout().enemies;
        const int costly = _random.draw(2 * wave_left);
        _costly = level ? costly : -1;
        _costly_kind = level ? costly_kinds[_random.draw(costly_kinds_on[level])] : EnemyKind::zombie;
        _colour = _random.draw(100) < coloured_waves(level) ? EnemyColour(1 + _random.draw(5)) : EnemyColour::none;
        _carriers = 1u << _random.draw(wave_left);

        for(int i = 0; i < wave_left; ++i)
        {
            _carriers |= unsigned(_random.draw(100) < carrier) << i;
        }
    }

    events |= event_door_closes;
}

// No fight, or none yet
bool World::calm() const
{
    return ! combat() || (waiting && ! countdown);
}

bool World::combat() const
{
    if(wave_left || boss.state == BossState::fighting)
    {
        return true;
    }

    for(const Enemy& enemy : enemies)
    {
        if(fights(enemy) || (enemy.state == EnemyState::dying && enemy.colour == EnemyColour::blue))
        {
            return true;
        }
    }

    return false;
}

DoorState World::door(Side side) const
{
    const Room& here = floor.rooms[room];
    const int next = here.next[int(side)];
    const bool exit = here.layout == boss_layout && side == floor.exit;

    if(_leads_to_well(side))
    {
        return calm() ? DoorState::open : DoorState::closed;
    }

    if(next < 0 && ! exit)
    {
        return DoorState::none;
    }

    if(! exit && floor.rooms[next].locked)
    {
        return DoorState::locked;
    }

    // Before the wave the way into an item room stays open, all others would lead past the fight
    const bool side_trip = calm() && ! exit && room_layouts[floor.rooms[next].layout].item;
    return combat() && ! side_trip ? DoorState::closed : exit ? DoorState::exit : DoorState::open;
}

bool World::is_free(const Rect& body) const
{
    if(in_well)
    {
        const int x = std::max(well_x - body.x, body.x + body.w - well_x);
        const int y = std::max(well_y - body.y, body.y + body.h - well_y);
        return x * x + y * y <= well_radius * well_radius && ! overlaps(body, well_blocks[0]) && ! overlaps(body, well_blocks[1]);
    }

    if(in_courtyard)
    {
        return inside(body, playfield);
    }

    if(! inside(body, playfield))
    {
        bool in_door = false;

        for(int i = 0; i < 4 && ! in_door; ++i)
        {
            if(inside(body, corridor(Side(i))))
            {
                const DoorState state = door(Side(i));
                in_door = state == DoorState::open || state == DoorState::exit;
            }
        }

        if(! in_door)
        {
            return false;
        }
    }

    return ! hits_obstacle(obstacles, layout().obstacle_count, body, false);
}

int World::helpers() const
{
    int count = 0;

    for(const Enemy& enemy : enemies)
    {
        count += fights(enemy);
    }

    return count;
}

int World::staffs_held() const
{
    int count = in_well ? 0 : staffs_owned;

    for(const Staff& staff : staffs)
    {
        count -= staff.standing;
    }

    return count;
}

bool World::armed() const
{
    return staffs_owned && staffs_held() == staffs_owned;
}

Step World::step_of_shots() const
{
    return belladonna.at < step_count && ! finished ? belladonna.order[belladonna.at] : Step::none;
}

bool World::on_map(int index) const
{
    // The unused rooms of a smaller floor lie where its start room is
    bool shown = floor.rooms[index].visited || (items & bit(Item::map) && index < floor.count);

    for(int next : floor.rooms[index].next)
    {
        shown |= next >= 0 && floor.rooms[next].visited;
    }

    return shown;
}

Left World::left_in(int index) const
{
    const Room& place = floor.rooms[index];
    Left left = place.chest == Chest::closed || place.chest == Chest::locked ? Left::chest : Left::nothing;

    for(const Pickup& pickup : place.loot)
    {
        if(pickup.kind == PickupKind::half_heart || pickup.kind == PickupKind::heart)
        {
            left = Left::heart;
        }
        else if(pickup.kind != PickupKind::none && left == Left::nothing)
        {
            left = Left::thing;
        }
    }

    return place.visited ? left : Left::nothing;
}

int World::fade() const
{
    return _transition > fade_frames ? 2 * fade_frames - _transition + 1 : _transition;
}

int World::white() const
{
    return in_courtyard ? limited(outside - courtyard_stay, 0, courtyard_fade) : 0;
}

// From one attack of the boss to the next
int World::_boss_pause()
{
    return boss.kind == BossKind::rat ? rat_run_min + _random.draw(rat_run_max - rat_run_min + 1) :
           boss.kind == BossKind::spider ? spider_run_min + _random.draw(spider_run_max - spider_run_min + 1) :
           boss.kind == BossKind::troll ? troll_walk : boss_attack_interval;
}

// Frames to an enemy's next sound
int World::_pause(EnemyKind kind)
{
    const int pause = idle_min_frames + _random.draw(idle_max_frames - idle_min_frames + 1);
    return is_helper(kind) ? pause : 2 * pause;
}

void World::step(const Input& input)
{
    ++_frame;
    events = 0;
    _field_updated = false;
    found_left -= found_left > 0;
    level_left -= level_left > 0;
    light -= light > 0;
    bag.bursts = false;

    // Directions are tracked at all times, so a held key acts at once after a pause in control
    _track_direction(Side::left, input.left);
    _track_direction(Side::right, input.right);
    _track_direction(Side::up, input.up);
    _track_direction(Side::down, input.down);
    const bool use = input.use && ! _use_held;
    _use_held = input.use;
    opening -= opening > 0;

    // The way to it is searched in one frame and its place in the next, as each is costly, and so is a boss's death
    if(_reward_wait == 2)
    {
        _update_field(_player_field, player.position);
    }

    if(_reward_wait && ! --_reward_wait)
    {
        _drop_reward();
    }

    if(opening >= well_open_frames)
    {
        return;
    }

    if(_transition)
    {
        _step_transition();
        return;
    }

    for(Standing& obstacle : obstacles)
    {
        obstacle.breaking -= obstacle.breaking > 0;
    }

    for(Shards& broken : shards)
    {
        broken.left -= broken.left > 0;
    }

    if(player.dead)
    {
        ++player.dead;

        if(player.dead > death_frames && items & bit(Item::ferry_coin))
        {
            _revive();
        }
        else if(player.dead > death_frames)
        {
            start(unsigned(_random.draw(1 << 24)));
        }

        return;
    }

    if(in_courtyard)
    {
        _step_outside(input);
        return;
    }

    _step_player(input);

    if(in_well)
    {
        _transition = player.position.y < well_door * unit ? 2 * fade_frames : 0;
        return;
    }

    if(items & bit(Item::evergreen) && ++regrowth >= regrowth_frames)
    {
        regrowth = 0;
        events |= player.half_hearts < stats.half_hearts ? event_heal : Event();
        player.half_hearts += player.half_hearts < stats.half_hearts;
        player.poisoned = {};
    }

    if(use)
    {
        _use();
    }

    _step_staffs(input);
    _step_waiting();
    _step_plan();
    _step_wave();

    if(items & bit(Item::lantern))
    {
        _shine();
    }

    for(int i = 0; i < max_enemies; ++i)
    {
        _step_enemy(i);
    }

    _step_boss();

    if(eye.here)
    {
        _step_friend(eye, eye_damage, true);
    }

    if(skunk.here)
    {
        _step_friend(skunk, skunk_damage, false);
    }

    _step_bag();
    _step_shots();
    _step_enemy_shots();
    _step_status();
    _step_chest();
    _step_pickups();
    _step_doors();
}

void World::release_buttons()
{
    _staff_used = true;
    _use_held = true;
}

void World::_step_transition()
{
    if(climbs && _frame % climb_slowness)
    {
        return;
    }

    --_transition;
    climbs = climbs && _transition;

    if(_transition == fade_frames && climbs)
    {
        _enter_floor(level + 1);
    }
    else if(_transition == fade_frames && in_well)
    {
        _leave_well();
    }
    else if(_transition == fade_frames && _to_well)
    {
        _return_to_well();
    }
    else if(_transition == fade_frames)
    {
        const Vec before = _arrival;
        enter(_next_room, _next_side);
        in_courtyard = _to_courtyard;
        _to_courtyard = false;
        outside = 0;

        if(_resets)
        {
            _resets = false;
            _arrival = before;
            player.position = before;
            _place_friends();
        }
    }
}

void World::reset_room()
{
    if(in_well)
    {
        player.position = { well_x * unit, well_y * unit };
        _transition = fade_frames;
        return;
    }

    if(! _transition && ! player.dead)
    {
        _next_room = room;
        _next_side = _arrived;
        _resets = true;
        _transition = 2 * fade_frames;
    }
}

void World::go_to_boss()
{
    events = 0;

    if(_transition || player.dead)
    {
        return;
    }

    in_well = false;
    _laid_out = true;

    for(int i = 0; i < room_count; ++i)
    {
        const Room& place = floor.rooms[i];

        for(Side side : { Side::up, Side::right, Side::down, Side::left })
        {
            if(place.layout == boss_layout && place.next[int(side)] >= 0)
            {
                enter(i, side);
                _transition = fade_frames;
                return;
            }
        }
    }
}

// Ends the room's fight, also with those still to come
void World::kill_all()
{
    events = 0;

    if(_transition || player.dead || in_well)
    {
        return;
    }

    wave_left = 0;
    waiting = false;
    countdown = 0;

    for(Enemy& enemy : enemies)
    {
        enemy.colour = EnemyColour::none;          // so no other stands up after a blue one

        if(fights(enemy))
        {
            _hurt_enemy(enemy, {}, enemy.hit_points);
        }
    }

    if(boss.state == BossState::fighting)
    {
        _hurt_boss(boss.hit_points);
    }

    _check_cleared();
}

// The player keeps everything
void World::go_to_floor(int next)
{
    events = 0;

    if(_transition || player.dead)
    {
        return;
    }

    in_well = false;
    _laid_out = true;
    _enter_floor(next);
    _transition = fade_frames;
}

// In the middle of the room or near it
void World::lay_down(const Find& find)
{
    events = 0;

    if(_transition || player.dead || in_well)
    {
        return;
    }

    // One item at a time, as each needs a palette of its own
    for(Pickup& pickup : floor.rooms[room].loot)
    {
        pickup.kind = pickup.kind == PickupKind::item && find.kind == PickupKind::item ? PickupKind::none : pickup.kind;
    }

    _drop(find.kind, door_x, door_y).item = find.item;
    _drawn |= find.kind == PickupKind::item ? bit(find.item) : 0;
}

void World::_track_direction(Side direction, bool held)
{
    const int index = int(direction);

    if(held == _held[index])
    {
        return;
    }

    _held[index] = held;

    if(held)
    {
        _order[_order_size++] = static_cast<unsigned char>(index);
        return;
    }

    int kept = 0;

    for(int i = 0; i < _order_size; ++i)
    {
        if(_order[i] != index)
        {
            _order[kept++] = _order[i];
        }
    }

    _order_size = kept;
}

void World::_slide(Vec& position, const Vec& movement, int half_width, int half_height) const
{
    Vec moved = { position.x + movement.x, position.y };

    if(movement.x && is_free(body_at(moved, half_width, half_height)))
    {
        position = moved;
    }

    moved = { position.x, position.y + movement.y };

    if(movement.y && is_free(body_at(moved, half_width, half_height)))
    {
        position = moved;
    }
}

// Half the room the player needs, not what can be hit. Whoever grows in a narrow place stays slim until there is room
Vec World::_player_size() const
{
    constexpr Vec grown = { enemy_walk_half_width, enemy_walk_half_height };
    return stats.grown && is_free(body_at(player.position, grown.x, grown.y)) ? grown : Vec{ player_half_width, player_half_height };
}

int World::_walking_speed() const
{
    return player.slowed ? stats.speed * slow_percent / 100 : stats.speed;
}

// Moves the crates and barrels the player walks straight against, and tells whether there are any
bool World::_push(int x, int y, const Vec& size)
{
    const Rect body = body_at({ player.position.x + x * stats.speed, player.position.y + y * stats.speed }, size.x, size.y);
    const int speed = _walking_speed();
    bool against = false;

    for(int i = 0; i < layout().obstacle_count; ++i)
    {
        Standing& obstacle = obstacles[i];

        if(! obstacle.movable || ! overlaps(body, obstacle.footprint))
        {
            continue;
        }

        against = true;
        const Vec moved = { obstacle.position.x + x * speed / 2, obstacle.position.y + y * speed / 2 };
        const Rect footprint = { moved.x / unit, moved.y / unit, obstacle.footprint.w, obstacle.footprint.h };
        bool free = inside(footprint, playfield);

        for(int j = 0; j < layout().obstacle_count && free; ++j)
        {
            free = j == i || ! overlaps(footprint, obstacles[j].footprint);
        }

        if(free)
        {
            obstacle.position = moved;
            obstacle.footprint = footprint;
            obstacle.loose = true;
        }
    }

    return against;
}

// The step aside of a player who is stopped by at most half the body
Vec World::_around_corner(int x, int y, const Vec& size) const
{
    const int speed = _walking_speed();

    for(int aside = 1; aside <= (y ? size.x : size.y); ++aside)
    {
        for(int side : { -1, 1 })
        {
            const Vec beside = { player.position.x + (y ? side * aside * unit : 0), player.position.y + (x ? side * aside * unit : 0) };

            if(is_free(body_at({ beside.x + x * speed, beside.y + y * speed }, size.x, size.y)) &&
                    is_free(body_at(beside, size.x, size.y)))
            {
                const int step = side * std::min(speed, aside * unit);
                return { y ? step : 0, x ? step : 0 };
            }
        }
    }

    return {};
}

void World::_step_player(const Input& input)
{
    _step_belladonna();

    const bool armed = this->armed();
    const bool shooting = input.shoot;

    // Holding B keeps the direction, and so does a second one held with it
    if(_order_size && ! _held[int(player.facing)] && ! (shooting && player.shooting))
    {
        player.facing = Side(_order[_order_size - 1]);
    }

    const int x = int(input.right) - int(input.left);
    const int y = int(input.down) - int(input.up);
    const Vec size = _player_size();
    const bool pushes = ! player.knockback && ! x != ! y && _push(x, y, size);
    const int straight = _walking_speed();
    const int speed = pushes ? straight / 2 : x && y ? straight * diagonal / unit : straight;
    Vec movement = { x * speed, y * speed };

    if(player.knockback)
    {
        --player.knockback;
        movement = player.knockback_direction;
    }
    else if(x && y)
    {
        // Both axes cross into the next pixel in the same frame, or the figure would walk in stairs
        if(is_free(body_at({ player.position.x + movement.x, player.position.y }, size.x, size.y)))
        {
            const int part = player.position.x & (unit - 1);
            player.position.y = (player.position.y & ~(unit - 1)) | (x == y ? part : unit - 1 - part);
        }
    }
    else if(! pushes && (x || y) && ! is_free(body_at({ player.position.x + movement.x, player.position.y + movement.y }, size.x, size.y)))
    {
        movement = _around_corner(x, y, size);
    }

    _slide(player.position, movement, size.x, size.y);
    player.walking = x || y;
    player.walked = player.walking ? player.walked + square_root((pushes ? speed : straight) * unit) : 0;
    player.shooting = shooting;

    if(player.invulnerable)
    {
        --player.invulnerable;
    }

    if(player.hurt)
    {
        --player.hurt;
    }

    if(player.slowed)
    {
        --player.slowed;
    }

    if(player.since_shot < stats.fire_interval)
    {
        ++player.since_shot;
    }

    if(player.since_swing < swing_interval)
    {
        ++player.since_swing;
    }

    if(shooting && ! armed && player.since_swing >= swing_interval)
    {
        _swing();
    }

    if(shooting && armed && player.since_shot >= stats.fire_interval)
    {
        const Vec direction = outwards(player.facing);
        const bool circles = stats.circles || step_of_shots() == Step::circles;
        int circling = circles ? 0 : -1;

        for(const Shot& shot : shots)
        {
            circling += circles && shot.alive && shot.circles;
        }

        if(circling < max_circling)
        {
            const Vec velocity = { direction.x * shot_speed, direction.y * shot_speed };
            _shoot(player.position, velocity, 0, circling);
            _throw_bag(velocity);
            player.since_shot = 0;
        }
    }
}

void World::_step_staffs(const Input& input)
{
    const bool pressed = input.staff && ! _staff_held;
    _staff_held = input.staff;

    if(! input.staff)
    {
        _staff_used = false;
    }

    if(recharge && ! --recharge)
    {
        staffs_owned = 1;
        events |= event_staff_charged;
    }

    int nearest = _nearest_staff(player.position);

    if(nearest >= 0 &&
            distance_squared(player.position, staffs[nearest].position) > take_distance * take_distance)
    {
        nearest = -1;
    }

    if(pressed && ! _staff_used && nearest < 0 && staffs_held())
    {
        _set_staff();
    }

    // Two staffs together shoot 1.25 times as often as one, three 1.5 times
    const int standing = staffs_owned - staffs_held();
    const int interval = stats.fire_interval * 4 * standing / (standing + 3);

    for(int i = 0; i < max_staffs; ++i)
    {
        Staff& staff = staffs[i];

        if(! staff.standing)
        {
            continue;
        }

        if(staff.invulnerable)
        {
            --staff.invulnerable;
        }

        staff.take = input.staff && ! _staff_used && i == nearest ? staff.take + 1 : 0;

        if(staff.take >= take_frames)
        {
            staff.standing = false;
            staff_marked = false;
            events |= event_pickup;
            continue;
        }

        ++staff.since_shot;
        Vec target;

        if(staff.since_shot >= interval && _nearest_enemy(staff.position, target))
        {
            _shoot(staff.position, towards(staff.position, target, shot_speed), staff_lift, -1);
            _throw_bag(towards(player.position, target, shot_speed));
            staff.since_shot = 0;
        }
    }
}

void World::_set_staff()
{
    Vec position = { player.position.x, player.position.y + staff_offset * unit };

    if(! is_free(body_at(position, staff_half_width, staff_half_height)))
    {
        position = player.position;
    }

    int free = 0;

    for(int i = 0; i < max_staffs; ++i)
    {
        if(! staffs[i].standing)
        {
            free = i;
        }
        else if(distance_squared(position, staffs[i].position) < staff_spacing * staff_spacing)
        {
            return;
        }
    }

    staffs[free] = { true, position, staff_half_hearts, 0, 0, 0 };
    _staff_fields[free].goal = -1;
    _staff_used = true;
    events |= event_staff_set;
}

bool World::_nearest_enemy(const Vec& from, Vec& position) const
{
    int nearest = far_away;

    for(const Enemy& enemy : enemies)
    {
        const int distance = fights(enemy) ? distance_squared(from, enemy.position) : far_away;

        if(distance < nearest)
        {
            nearest = distance;
            position = enemy.position;
        }
    }

    if(_boss_on_floor() && distance_squared(from, boss.position) < nearest)
    {
        nearest = 0;
        position = boss.position;
    }

    return nearest < far_away;
}

void World::_shoot(const Vec& from, const Vec& velocity, int lift, int circling)
{
    const bool circles = circling >= 0;
    const Step effect = step_of_shots();
    const bool fans = stats.fans || effect == Step::fans;
    int left = fans ? 3 : 1;
    events |= event_shot;

    for(Shot& shot : shots)
    {
        if(! shot.alive && left)
        {
            --left;

            if(circles && circling++ >= max_circling)
            {
                return;
            }

            const bool harder = stats.hits_harder && ! _random.draw(harder_chance);
            shot = Shot();
            shot.alive = true;
            shot.position = from;
            shot.velocity = fans ? turned(velocity, (left - 1) * fan_angle) : velocity;
            shot.lift = lift;
            shot.damage = (harder ? harder_factor : 1) * (stats.barrels ? barrel_damage : 1) * stats.damage;
            shot.harder = harder;
            shot.barrel = stats.barrels && ! harder;
            shot.effect = effect;
            shot.poisons = effect == Step::poisons;
            shot.target = -1;
            shot.circles = circles;
            // Up is three quarters of a turn, and the others follow
            shot.angle = (int(player.facing) + 3) % 4 * (full_turn / 4) + (fans ? (left - 1) * fan_angle : 0) -
                    circle_turn / unit;
        }
    }
}

// Moves on to the next effect, or shuffles them once each has had its turn
void World::_step_belladonna()
{
    if(! (items & bit(Item::belladonna)) || --belladonna.left > 0)
    {
        return;
    }

    belladonna.left = belladonna_frames;

    if(++belladonna.at >= step_count)
    {
        belladonna.at = 0;
        const Step last = belladonna.order[step_count - 1];

        for(int i = step_count - 1; i; --i)
        {
            std::swap(belladonna.order[i], belladonna.order[_random.draw(i + 1)]);
        }

        if(belladonna.order[0] == last)
        {
            std::swap(belladonna.order[0], belladonna.order[1 + _random.draw(step_count - 1)]);
        }
    }
}

void World::_throw_bag(const Vec& velocity)
{
    if(items & bit(Item::plague_bag) && ! bag.wait)
    {
        bag = { bag_interval, stats.range / shot_speed, false, player.position, velocity };
    }
}

// It flies on until it hits somebody or something, then its drops spare whom it hit
void World::_step_bag()
{
    bag.wait -= bag.wait > 0;

    if(! bag.left)
    {
        return;
    }

    --bag.left;
    const Vec last = bag.position;
    bag.position = { last.x + bag.velocity.x, last.y + bag.velocity.y };
    const Rect box = orb_at(bag.position, bag_half);
    unsigned hit = 0;

    for(int i = 0; i < max_enemies && ! hit; ++i)
    {
        if(hits(box, enemies[i]))
        {
            hit = 1u << i;
            _hurt_enemy(enemies[i], { bag.velocity.x * knockback_speed / shot_speed,
                                      bag.velocity.y * knockback_speed / shot_speed }, bag_damage);
            inflict(enemies[i].poisoned, true, bag_poison_frames);
        }
    }

    const bool hit_boss = ! hit && _boss_on_floor() && overlaps(box, hurtbox_of(boss));
    const bool stopped = _stops_shot(bag.position);

    if(hit_boss)
    {
        _hurt_boss(bag_damage);
        inflict(boss.poisoned, true, bag_poison_frames);
    }

    if(bag.left && ! hit && ! hit_boss && ! stopped)
    {
        return;
    }

    bag.left = 0;
    bag.bursts = true;
    bag.position = stopped ? last : bag.position;
    int left = glob_drops;
    const int turn = _random.draw(full_turn);

    for(Shot& shot : shots)
    {
        if(! shot.alive && left)
        {
            --left;
            shot = Shot();
            shot.alive = true;
            shot.position = bag.position;
            shot.velocity = turned({ shot_speed, 0 }, turn + left * full_turn / glob_drops);
            shot.damage = bag_damage;
            shot.poisons = true;
            shot.target = -1;
            shot.hit = hit;
            shot.hit_boss = hit_boss;
        }
    }
}

bool World::_stops_shot(const Vec& position) const
{
    // Drawn above the ground, the orb would turn back long before the lower wall
    constexpr Rect field = { playfield.x, playfield.y, playfield.w, playfield.h + orb_height - orb_radius + shot_half };
    return ! inside(body_at(position, shot_half, shot_half), field) ||
            hits_obstacle(obstacles, layout().obstacle_count, body_at(position, shot_half, shot_half), true);
}

// Holds the shots around the player and lets them go outwards. The circle turns by the golden ratio between two shots,
// so each new one finds a place of its own
void World::_step_circle()
{
    int count = 0;

    for(const Shot& shot : shots)
    {
        count += shot.alive && shot.circles;
    }

    if(! count)
    {
        circle_radius = circle_start * unit;
        return;
    }

    constexpr int fastest = 6554;                  // one and a half turns per second
    int share = 1000 + 1618;

    while(full_turn * 1000 / share * unit / stats.fire_interval > fastest)
    {
        share += 1000;
    }

    circle_turn = (circle_turn + full_turn * 1000 / share * unit / stats.fire_interval) % (full_turn * unit);
    const int radius = (circle_start + circle_step * (count - 1)) * unit;
    circle_radius += limited(radius - circle_radius, -circle_growth, circle_growth);
    const bool held = player.shooting && armed() && (stats.circles || step_of_shots() == Step::circles);

    for(Shot& shot : shots)
    {
        if(shot.alive && shot.circles)
        {
            const int angle = shot.angle + circle_turn / unit;
            const Vec out = { sine(angle + full_turn / 4), sine(angle) };
            constexpr int margin = shot_half + 1;
            shot.position = { limited(player.position.x + out.x * circle_radius / unit, (playfield.x + margin) * unit,
                                      (playfield.x + playfield.w - margin) * unit),
                              limited(player.position.y + out.y * circle_radius / unit, (playfield.y + margin) * unit,
                                      (playfield.y + playfield.h - margin) * unit) };
            shot.velocity = { out.x * shot_speed / unit, out.y * shot_speed / unit };
            shot.circles = held;
        }
    }
}

// Turns a shot by up to a degree towards the nearest one ahead of it that it has not hit yet
void World::_seek(Shot& shot, int index)
{
    if((_frame + index) % seek_beat == 0)
    {
        int nearest = far_away;
        shot.target = -1;

        for(int i = 0; i <= max_enemies; ++i)
        {
            const bool hit = i == max_enemies ? shot.hit_boss : (shot.hit >> i & 1) != 0;

            if(hit || ! _can_reach(i))
            {
                continue;
            }

            const Vec& place = i == max_enemies ? boss.position : enemies[i].position;
            const int distance = distance_squared(shot.position, place);
            const int ahead = (place.x - shot.position.x) / unit * shot.velocity.x +
                    (place.y - shot.position.y) / unit * shot.velocity.y;

            if(distance < nearest && ahead > 0)
            {
                nearest = distance;
                shot.target = i;
            }
        }
    }

    const bool hit = shot.target == max_enemies ? shot.hit_boss : shot.target >= 0 && (shot.hit >> shot.target & 1);

    if(hit || ! _can_reach(shot.target))
    {
        shot.target = -1;
        return;
    }

    const Vec& goal = shot.target == max_enemies ? boss.position : enemies[shot.target].position;
    const Vec way = { (goal.x - shot.position.x) / 16, (goal.y - shot.position.y) / 16 };
    const int ahead = way.x * shot.velocity.x + way.y * shot.velocity.y;

    if(ahead <= 0)
    {
        shot.target = -1;
    }
    else
    {
        shot.velocity = steered(shot.position, shot.velocity, goal, shot_speed, seek_slope);
    }
}

// A barrel breaks, and its pieces take the place of those that have flown the longest
void World::_end(Shot& shot)
{
    shot.alive = false;
    events |= event_impact;

    if(shot.barrel)
    {
        Shards* oldest = shards;

        for(Shards& broken : shards)
        {
            oldest = broken.left < oldest->left ? &broken : oldest;
        }

        *oldest = { shot.position, breaking_frames };
        events |= event_obstacle_breaks;
    }
}

void World::_step_shots()
{
    _step_circle();

    for(int index = 0; index < max_shots; ++index)
    {
        Shot& shot = shots[index];

        if(! shot.alive)
        {
            continue;
        }

        if(shot.circles)
        {
            _strike(shot);
            continue;
        }

        if(stats.seeks || shot.effect == Step::seeks)
        {
            _seek(shot, index);
        }

        Vec step = shot.velocity;
        int ahead = shot_speed;

        if(stats.waves || shot.effect == Step::waves)
        {
            const int phase = shot.travelled * (full_turn / wave_length) / unit;
            ahead = shot_speed * paces.values[(phase + 30) / 32 % 32] / unit;
            const int next = (shot.travelled + ahead) * (full_turn / wave_length) / unit;
            const int swing = sine(next);
            const int aside = (swing - shot.swing) * (shot.turned_over ? -wave_height : wave_height);
            shot.swing = swing;
            step = { (shot.velocity.x * ahead - shot.velocity.y * aside) / shot_speed,
                     (shot.velocity.y * ahead + shot.velocity.x * aside) / shot_speed };
        }

        Vec moved = { shot.position.x + step.x, shot.position.y + step.y };

        if((stats.bounces || shot.effect == Step::bounces) && _stops_shot(moved))
        {
            const bool across = _stops_shot({ moved.x, shot.position.y });
            const bool along = _stops_shot({ shot.position.x, moved.y });
            const bool turns_x = across || ! along;
            const bool turns_y = along || ! across;
            shot.velocity.x = turns_x ? -shot.velocity.x : shot.velocity.x;
            shot.velocity.y = turns_y ? -shot.velocity.y : shot.velocity.y;
            shot.turned_over ^= turns_x != turns_y;
            const Vec aside = turned(shot.velocity, _random.draw(full_turn / 4 + 1) - full_turn / 8);

            // Never back into the wall
            if((! turns_x || aside.x * shot.velocity.x > 0) && (! turns_y || aside.y * shot.velocity.y > 0))
            {
                shot.velocity = aside;
            }

            shot.pressed = pressed_frames;
            shot.pressed_upright = across;
            moved = shot.position;
        }
        else if(shot.pressed)
        {
            --shot.pressed;
        }

        shot.position = moved;
        shot.travelled += ahead;

        if(shot.lift)
        {
            --shot.lift;
        }

        if(shot.travelled >= stats.range || _stops_shot(shot.position))
        {
            _end(shot);
            continue;
        }

        _strike(shot);
    }
}

// Whom the shot touches
void World::_strike(Shot& shot)
{
    // Half as large again for each, as in the original
    const int half = shot_half * (shot.harder ? 3 : 2) * (stats.swells ? 3 : 2) * (shot.barrel ? 3 : 2) / 8;
    const Rect orb = orb_at(shot.position, half);
    const bool pierces = stats.pierces || shot.effect == Step::pierces;
    const bool ignites = stats.ignites || shot.effect == Step::ignites;

    for(int i = 0; i < max_enemies && shot.alive; ++i)
    {
        if(hits(orb, enemies[i]) && ! (shot.hit & (1u << i)))
        {
            shot.hit |= 1u << i;
            events |= event_impact;
            _hurt_enemy(enemies[i], { shot.velocity.x * knockback_speed / shot_speed,
                                      shot.velocity.y * knockback_speed / shot_speed }, shot.damage);
            ignite(enemies[i].burning, ignites);
            inflict(enemies[i].poisoned, shot.poisons, bag_poison_frames);

            if(! pierces)
            {
                _end(shot);
            }
        }
    }

    if(shot.alive && ! shot.hit_boss && _boss_on_floor() && overlaps(orb, hurtbox_of(boss)))
    {
        shot.hit_boss = true;
        events |= event_impact;
        _hurt_boss(shot.damage);
        ignite(boss.burning, ignites);
        inflict(boss.poisoned, shot.poisons, bag_poison_frames);

        if(! pierces)
        {
            _end(shot);
        }
    }
}

void World::_hurt_enemy(Enemy& enemy, const Vec& push, int damage)
{
    enemy.hit_points -= damage;
    enemy.flash = flash_frames;

    if(push.x || push.y)
    {
        enemy.knockback = knockback_frames;
        enemy.knockback_direction = push;
    }

    if(enemy.hit_points > 0)
    {
        events |= voices[int(enemy.kind)].hurt;
        return;
    }

    events |= voices[int(enemy.kind)].dies;

    enemy.state = EnemyState::dying;
    enemy.timer = dying_frames;
    _check_cleared();
}

void World::_hurt_boss(int damage)
{
    boss.hit_points -= damage;
    boss.flash = flash_frames;

    if(boss.hit_points > 0)
    {
        events |= event_enemy_hurt;
        return;
    }

    boss.state = BossState::dying;
    boss.attacking = 0;
    boss.timer = boss_dying_frames;
    events |= event_boss_dies;

    for(Enemy& enemy : enemies)
    {
        if(fights(enemy))
        {
            enemy.state = EnemyState::dying;
            enemy.timer = dying_frames;
        }
    }

    _check_cleared();
}

void World::_swing()
{
    player.since_swing = 0;
    events |= event_swing;

    for(Enemy& enemy : enemies)
    {
        if(fights(enemy) && _strikes(hurtbox_of(enemy)))
        {
            _hurt_enemy(enemy, towards(player.position, enemy.position, knockback_speed * sword_throw),
                        stats.damage);
            ignite(enemy.burning, stats.ignites);
        }
    }

    if(_boss_on_floor() && _strikes(hurtbox_of(boss)))
    {
        _hurt_boss(stats.damage);
        ignite(boss.burning, stats.ignites);
    }
}

// Whether a point of the box lies in the quarter circle before the player, with nothing up to its middle
bool World::_strikes(const Rect& hurtbox) const
{
    const Vec direction = outwards(player.facing);
    const int x = player.position.x / unit;
    const int y = player.position.y / unit;
    const Rect reach = body_at(player.position, sword_reach + shot_height, sword_reach + shot_height);

    if(! overlaps(reach, hurtbox))
    {
        return false;
    }

    const Vec middle = { hurtbox.x + hurtbox.w / 2, hurtbox.y + hurtbox.h / 2 + shot_height };

    for(int step = 1; step <= 4; ++step)
    {
        const Vec position = { (x + (middle.x - x) * step / 4) * unit, (y + (middle.y - y) * step / 4) * unit };

        if(hits_obstacle(obstacles, layout().obstacle_count, body_at(position, shot_half, shot_half), true))
        {
            return false;
        }
    }

    for(int row = hurtbox.y; row <= hurtbox.y + hurtbox.h; row += 2)
    {
        for(int column = hurtbox.x; column <= hurtbox.x + hurtbox.w; column += 2)
        {
            const int dx = column - x;
            const int dy = row - (y - shot_height);
            const int ahead = dx * direction.x + dy * direction.y;
            const int aside = absolute(dx * direction.y) + absolute(dy * direction.x);

            if(ahead >= aside && dx * dx + dy * dy <= sword_reach * sword_reach)
            {
                return true;
            }
        }
    }

    return false;
}

void World::_check_cleared()
{
    if(floor.rooms[room].cleared || combat())
    {
        return;
    }

    floor.rooms[room].cleared = true;
    events |= event_door_opens;

    for(EnemyShot& shot : enemy_shots)
    {
        shot.alive = false;
    }

    events |= floor.rooms[room].layout == boss_layout ? event_exit_appears : Event();
    _reward_wait = 2;
}

void World::_drop_reward()
{
    if(floor.rooms[room].layout == boss_layout)
    {
        if(_drawn != every_item)
        {
            _put_item(_drop(PickupKind::item, door_x, door_y));
        }
        return;
    }

    const int drawn = _random.draw(100);
    const int crystal = level ? later_reward_crystal : reward_crystal;
    const PickupKind kind = drawn < reward_key ? PickupKind::key :
                            drawn < reward_half_heart ? PickupKind::half_heart :
                            drawn < reward_heart ? PickupKind::heart :
                            drawn < crystal ? PickupKind::crystal :
                            drawn < crystal + reward_use ? _draw_use() : PickupKind::none;

    if(kind != PickupKind::none)
    {
        _drop(kind, door_x, door_y);
    }
}

PickupKind World::_draw_use()
{
    return PickupKind(int(PickupKind::item) + 1 + _random.draw(use_count));
}

// Nothing once all items were drawn
void World::_put_item(Pickup& pickup)
{
    pickup.kind = _drawn == every_item ? PickupKind::none : PickupKind::item;

    if(pickup.kind == PickupKind::item)
    {
        pickup.item = draw_item(_drawn, _random);
        _drawn |= bit(pickup.item);
    }
}

// Lays something on the free place nearest to a point, where the player can walk to but does not stand. In a room full
// of loot, as the debug menu can make it, the first thing gives way.
Pickup& World::_drop(PickupKind kind, int x, int y)
{
    _update_field(_player_field, player.position);
    const Rect body = body_at(player.position, player_half_width, player_half_height);
    Pickup* free = floor.rooms[room].loot;
    int nearest = far_away;
    int place = cell_of(player.position);

    // Outwards from the point: a near place found early spares the costly look at all farther ones
    const auto outwards_from = [](int start, int step) { return start + (step % 2 ? -(step + 1) / 2 : step / 2); };
    const int first_row = limited((y - playfield.y) / 8, 0, rows - 1);
    const int first_column = limited((x - playfield.x) / 8, 0, columns - 1);

    for(int down = 0; down < 2 * rows; ++down)
    {
        const int row = outwards_from(first_row, down);
        const int dy = playfield.y + row * 8 + 4 - y;

        if(row < 0 || row >= rows || dy * dy >= nearest)
        {
            continue;
        }

        for(int across = 0; across < 2 * columns; ++across)
        {
            const int column = outwards_from(first_column, across);

            if(column < 0 || column >= columns)
            {
                continue;
            }

            const int i = row * columns + column;
            const int dx = playfield.x + column * 8 + 4 - x;
            const int distance = dx * dx + dy * dy;

            // The nearest first, as the rest costs more
            if(distance >= nearest || ! _plan[i].ways || _player_field.distance[i] == unreachable)
            {
                continue;
            }

            const Vec centre = centre_of(i);
            bool taken = overlaps(body_at(centre, 6, 5), body) || ! is_free(body_at(centre, 2, 2));

            for(const Pickup& other : floor.rooms[room].loot)
            {
                taken = taken || (other.kind != PickupKind::none && distance_squared(centre, other.position) < 14 * 14);
            }

            if(! taken)
            {
                nearest = distance;
                place = i;
            }
        }
    }

    for(Pickup& pickup : floor.rooms[room].loot)
    {
        free = pickup.kind == PickupKind::none ? &pickup : free;
    }

    *free = { kind, Item(), centre_of(place) };
    events |= event_item_drops;
    return *free;
}

// The wave starts at the first door the player comes near; the one behind counts only after leaving it
void World::_step_waiting()
{
    if(! waiting || ! wave_left || player.dead)
    {
        return;
    }

    if(countdown)
    {
        _count_down();
        return;
    }

    for(Side side : { Side::up, Side::right, Side::down, Side::left })
    {
        const Vec edge = edge_of(side);
        const int x = absolute(player.position.x - edge.x);
        const int y = absolute(player.position.y - edge.y);
        const bool upright = side == Side::left || side == Side::right;
        const bool near = door(side) == DoorState::closed && (upright ? x : y) <= wave_reach * unit &&
                (upright ? y : x) <= door_half_width * unit;

        if(side == wave_side && ! _left_door)
        {
            _left_door = ! near;
        }
        else if(near)
        {
            wave_side = side;
            countdown = countdown_frames;
            _count_down();
            return;
        }
    }
}

void World::_count_down()
{
    if(countdown % 60 == 0)
    {
        events |= event_menu;
    }

    if(! --countdown)
    {
        _start_wave();
    }
}

void World::_start_wave()
{
    waiting = false;
    _wave_timer = spawn_interval;
    events |= event_door_opens;

    for(int i = 0; i < layout().obstacle_count; ++i)
    {
        _planned[i] = obstacles[i].footprint;
        obstacles[i].loose = false;

        if(was_moved(obstacles[i], layout().obstacles[i]))
        {
            _plan_step = 0;
        }
    }
}

// Works out the walk map anew around what was moved, a row in each frame, as the whole would cost several at once
void World::_step_plan()
{
    if(_plan_step == plan_steps)
    {
        return;
    }

    const int row = _plan_step % rows;
    const bool places = _plan_step < rows;
    const int count = layout().obstacle_count;

    for(int column = 0; column < columns; ++column)
    {
        const int cell = row * columns + column;
        const Rect area = surroundings(cell);
        // A new place cuts the ways, so it is worked out only where the cells to the right and below follow
        const Rect middle = walker_at(cell, 0, 0);
        const Rect touched = places ? Rect{ middle.x - 4, middle.y - 4, middle.w + 8, middle.h + 8 } : area;
        bool changed = false;

        for(int i = 0; i < count && ! changed; ++i)
        {
            const Rect& first = layout().obstacles[i].footprint;
            const bool moved = _planned[i].x != first.x || _planned[i].y != first.y;
            changed = moved && (overlaps(touched, first) || overlaps(touched, _planned[i]));
        }

        if(! changed)
        {
            continue;
        }

        Close close;

        for(int i = 0; i < count; ++i)
        {
            close.add(_planned[i], area);
        }

        if(places)
        {
            _plan[cell] = walk_cell(close, cell);
            continue;
        }

        if(column)
        {
            link(_plan, cell, cell - 1, way_left, way_right, close);
        }

        if(row)
        {
            link(_plan, cell, cell - columns, way_up, way_down, close);
        }
    }

    if(++_plan_step == plan_steps)
    {
        _player_field.goal = -1;

        for(Field& field : _staff_fields)
        {
            field.goal = -1;
        }
    }
}

const Cell* World::_map(bool first) const
{
    return first ? walk_maps.cells[floor.rooms[room].layout] : _plan;
}

void World::_step_wave()
{
    _wave_timer -= _wave_timer > 0;

    if(! wave_left || waiting || _wave_timer || _plan_step < plan_steps)
    {
        return;
    }

    _wave_timer = spawn_interval;
    --wave_left;
    const Vec inner = inside_door(wave_side);
    const Vec out = outwards(wave_side);
    const EnemyKind kind = wave_left == _costly ? _costly_kind : EnemyKind(_random.draw(2));
    _spawn(kind, { inner.x + out.x * 24 * unit, inner.y + out.y * 24 * unit },
           _carriers & (1u << wave_left) ? _colour : EnemyColour::none);

    if(! wave_left)
    {
        events |= event_door_closes;
    }
}

void World::_spawn(EnemyKind kind, const Vec& position, EnemyColour colour)
{
    for(Enemy& enemy : enemies)
    {
        if(enemy.state == EnemyState::none)
        {
            enemy = Enemy();
            enemy.kind = kind;
            enemy.colour = colour;
            enemy.state = boss.state == BossState::none ? EnemyState::entering : EnemyState::chasing;
            enemy.position = position;
            enemy.hit_points = kind == EnemyKind::slimelet ? slimelet_hit_points :
                               kind == EnemyKind::ratling ? ratling_hit_points :
                               kind == EnemyKind::spiderling ? spiderling_hit_points : enemy_hit_points(level);
            enemy.reload = interval_of(enemy.kind);
            enemy.voice = _pause(kind);
            return;
        }
    }
}

// The standing staff nearest to a place, -1 for none
int World::_nearest_staff(const Vec& position) const
{
    int nearest = -1;

    for(int i = 0; i < max_staffs; ++i)
    {
        if(staffs[i].standing && (nearest < 0 || distance_squared(position, staffs[i].position) <
                                                 distance_squared(position, staffs[nearest].position)))
        {
            nearest = i;
        }
    }

    return nearest;
}

// Which staff is nearer than the player, -1 for none
int World::_target_of(const Vec& position) const
{
    const int staff = _nearest_staff(position);
    const bool nearer = staff >= 0 &&
            distance_squared(position, staffs[staff].position) < distance_squared(position, player.position);
    return nearer ? staff : -1;
}

Vec World::_goal_of(const Vec& position) const
{
    const int staff = _target_of(position);
    return staff >= 0 ? staffs[staff].position : player.position;
}

void World::_step_enemy(int index)
{
    Enemy& enemy = enemies[index];

    if(enemy.flash)
    {
        --enemy.flash;
    }

    if(enemy.attack)
    {
        --enemy.attack;
    }

    if(fights(enemy) && hurts(enemy.burning, burn_beat))
    {
        _hurt_enemy(enemy, {}, burn_damage);
    }

    if(fights(enemy) && hurts(enemy.poisoned, poison_beat))
    {
        _hurt_enemy(enemy, {}, poison_damage);
    }

    switch(enemy.state)
    {
    case EnemyState::entering:
    {
        const Vec out = outwards(wave_side);
        const Vec inner = inside_door(wave_side);
        const int speed = speed_of(enemy);
        enemy.position.x -= out.x * speed;
        enemy.position.y -= out.y * speed;
        enemy.facing = facing_of({ -out.x, -out.y }, enemy.facing);

        if((enemy.position.x - inner.x) * out.x + (enemy.position.y - inner.y) * out.y <= 0)
        {
            enemy.position = inner;
            enemy.state = EnemyState::chasing;
        }
        break;
    }

    case EnemyState::chasing:
        _chase(index);

        if((enemy.kind == EnemyKind::mage || enemy.kind == EnemyKind::spider || enemy.kind == EnemyKind::alchemist ||
            (enemy.kind == EnemyKind::thrower && ! _bone_flies())) && --enemy.reload <= 0)
        {
            _cast(enemy);
        }
        break;

    case EnemyState::dying:
        // The search for the reward's place and a black one's ring are too much for one frame
        if(--enemy.timer <= 0 && ! _reward_wait && ! (events & event_item_drops))
        {
            enemy.state = EnemyState::none;

            if(enemy.colour == EnemyColour::blue)
            {
                _stand_up(enemy);
            }
            else if(enemy.colour == EnemyColour::black)
            {
                const int turn = _random.draw(full_turn);

                for(int i = 0; i < black_shots; ++i)
                {
                    _shoot_enemy(enemy.position, turned({ mage_shot_speed, 0 }, turn + i * full_turn / black_shots), boss_shot_range,
                                 1, false, false, true);
                }
            }
        }
        return;

    default:
        return;
    }

    if(--enemy.voice <= 0)
    {
        enemy.voice = _pause(enemy.kind);
        events |= voices[int(enemy.kind)].idle;
    }

    _break_obstacles(enemy);

    const Rect reach = body_at(enemy.position, enemy_half_width + 1, enemy_half_height + 1);
    inflict(enemy.poisoned, _catches_egg(reach), egg_poison_frames);

    if(_touch(reach, damage_of(enemy), enemy.colour == EnemyColour::green, enemy.colour == EnemyColour::black))
    {
        enemy.attack = attack_frames;
    }
}

// What stands loose breaks at its touch, in the door everything, and all that was moved where no other way is left
void World::_break_obstacles(const Enemy& enemy)
{
    const Rect body = body_at(enemy.position, enemy_walk_half_width + 1, enemy_walk_half_height + 1);

    for(int i = 0; i < layout().obstacle_count; ++i)
    {
        Standing& obstacle = obstacles[i];

        if(obstacle.movable && ! obstacle.broken && overlaps(body, obstacle.footprint) &&
                (obstacle.loose || enemy.state == EnemyState::entering ||
                 (enemy.breaks && was_moved(obstacle, layout().obstacles[i]))))
        {
            obstacle.broken = true;
            obstacle.breaking = breaking_frames;
            obstacle.footprint = { -1000, -1000, 0, 0 };
            events |= event_obstacle_breaks;
        }
    }
}

// The one that comes after a blue enemy, on its spot
void World::_stand_up(Enemy& enemy)
{
    const Rect body = body_at(enemy.position, enemy_walk_half_width, enemy_walk_half_height);
    enemy.state = inside(body, playfield) ? EnemyState::chasing : EnemyState::entering;
    enemy.colour = _random.draw(100) < blue_again ? EnemyColour::blue : EnemyColour::none;
    enemy.hit_points = enemy_hit_points(level);
    enemy.knockback = 0;
    enemy.burning = enemy.poisoned = {};
    enemy.reload = interval_of(enemy.kind);
    enemy.way = {};
}

bool World::_bone_flies() const
{
    return std::any_of(enemy_shots, enemy_shots + max_enemy_shots, [](const EnemyShot& shot) { return shot.alive && shot.bone; });
}

void World::_cast(Enemy& enemy)
{
    const Vec goal = _goal_of(enemy.position);
    const bool spits = enemy.kind == EnemyKind::spider;
    const Vec velocity = towards(enemy.position, goal, spits ? boss_shot_speed : mage_shot_speed);

    if(spits && distance_squared(enemy.position, goal) > small_spider_reach * small_spider_reach)
    {
        return;
    }

    enemy.reload = interval_of(enemy.kind) - mage_jitter + _random.draw(2 * mage_jitter + 1);

    if(! velocity.x && ! velocity.y)
    {
        return;
    }

    enemy.attack = attack_frames;
    enemy.facing = velocity.x < 0 ? Side::left : Side::right;

    if(spits)
    {
        const Vec ahead = towards(enemy.position, goal, 12 * unit);
        const Vec head = { enemy.position.x + ahead.x, enemy.position.y + ahead.y };
        _spray(head, velocity, small_spider_shots, small_spider_range, damage_of(enemy), true, false);
    }
    else if(enemy.kind == EnemyKind::alchemist)
    {
        _throw_cauldron(enemy.position, goal, damage_of(enemy));
    }
    else if(enemy.kind == EnemyKind::thrower)
    {
        EnemyShot bone = { true, false, enemy.position, {}, bone_frames, bone_frames, damage_of(enemy) };
        bone.velocity = turned(towards(enemy.position, goal, bone_speed), _random.draw(2) ? full_turn / 6 : -full_turn / 6);
        bone.poisons = enemy.colour == EnemyColour::green;
        bone.slows = enemy.colour == EnemyColour::black;
        bone.bone = true;
        _add(bone);
    }
    else
    {
        _shoot_enemy(enemy.position, velocity, mage_shot_range, damage_of(enemy), enemy.colour == EnemyColour::green,
                     false, enemy.colour == EnemyColour::black);
    }
}

bool World::_touches_player(const Rect& body) const
{
    return overlaps(body, body_at(player.position, player_half_width, player_half_height));
}

// Whether a body gets poisoned at the player with the rotten egg
bool World::_catches_egg(const Rect& body) const
{
    return items & bit(Item::rotten_egg) && _touches_player(body);
}

// Hurts the player and the standing staffs a body touches
bool World::_touch(const Rect& body, int damage, bool poisons, bool slows)
{
    const bool player_hit = ! player.invulnerable && _touches_player(body);
    bool hit = player_hit;

    if(player_hit)
    {
        const Vec middle = { (body.x + body.w / 2) * unit, (body.y + body.h / 2) * unit };
        _hurt_player(damage, towards(middle, player.position, player_knockback_speed), poisons, false, slows);
    }

    for(Staff& staff : staffs)
    {
        if(staff.standing && ! staff.invulnerable &&
                overlaps(body, body_at(staff.position, staff_half_width, staff_half_height)))
        {
            hit = true;
            _hurt_staff(staff, damage);
        }
    }

    return hit;
}

void World::_hurt_player(int damage, const Vec& push, bool poisons, bool burns, bool slows)
{
    if(player.invulnerable || player.dead || invincible)
    {
        return;
    }

    player.half_hearts -= damage;
    player.invulnerable = invulnerable_frames;
    player.hurt = hurt_frames;
    events |= event_player_hurt;
    inflict(player.poisoned, poisons, _poison_frames());
    inflict(player.burning, burns, shot_burn_frames);
    player.slowed = slows ? slow_frames : player.slowed;

    if(push.x || push.y)
    {
        player.knockback = player_knockback_frames;
        player.knockback_direction = push;
    }

    if(player.half_hearts <= 0)
    {
        player.half_hearts = 0;
        player.dead = 1;
        bag.left = 0;

        for(Shot& shot : shots)
        {
            shot.alive = false;
        }
    }
}

// On the player
int World::_poison_frames() const
{
    return items & bit(Item::ham) ? poison_frames / 2 : poison_frames;
}

void World::_step_status()
{
    const auto step = [&](Status& status, int beat)
    {
        // A beat that is due waits for the end of the invulnerability
        if(! (player.invulnerable && status.beat == beat - 1) && hurts(status, beat))
        {
            _hurt_player(1, {});
        }
    };

    step(player.burning, burn_beat);
    step(player.poisoned, poison_beat);
}

void World::_hurt_staff(Staff& staff, int damage)
{
    staff.half_hearts -= damage;
    staff.invulnerable = invulnerable_frames;

    if(staff.half_hearts > 0)
    {
        events |= event_staff_hit;
        return;
    }

    staff.standing = false;
    events |= event_staff_breaks;

    if(! --staffs_owned)
    {
        recharge = recharge_frames;
        events |= event_staffs_gone;
    }
}

void World::_chase(int index)
{
    Enemy& enemy = enemies[index];

    if(enemy.knockback)
    {
        --enemy.knockback;
        _slide(enemy.position, enemy.knockback_direction, enemy_walk_half_width, enemy_walk_half_height);
        return;
    }

    const int staff = _target_of(enemy.position);
    const Vec goal = staff >= 0 ? staffs[staff].position : player.position;

    if(enemy.kind == EnemyKind::spider)
    {
        const int distance = distance_squared(enemy.position, goal);
        enemy.stands = distance <= small_spider_reach * small_spider_reach;

        if(enemy.stands)
        {
            enemy.breaks = false;
            const Vec ahead = towards(enemy.position, goal, speed_of(enemy));

            if(! enemy.attack)
            {
                turn(enemy, ahead);
            }

            if(distance < small_spider_retreat * small_spider_retreat)
            {
                enemy.stands = false;
                _slide(enemy.position, { -ahead.x, -ahead.y }, enemy_walk_half_width, enemy_walk_half_height);
            }
            return;
        }
    }

    const Rect body = body_at(enemy.position, enemy_half_width, enemy_half_height);
    const auto near = [&](const Enemy& other)
    {
        return &other != &enemy && fights(other) && absolute(enemy.position.x - other.position.x) < 10 * unit &&
                absolute(enemy.position.y - other.position.y) < 7 * unit;
    };

    if(overlaps(body, body_at(goal, staff_half_width, staff_half_height)))
    {
        // Two enemies on one spot drift apart
        for(int i = 0; i < index; ++i)
        {
            const Vec& other = enemies[i].position;

            if(near(enemies[i]))
            {
                _slide(enemy.position, { enemy.position.x < other.x ? -enemy_speed / 2 : enemy_speed / 2,
                                         enemy.position.y < other.y ? -enemy_speed / 2 : enemy_speed / 2 },
                       enemy_walk_half_width, enemy_walk_half_height);
                break;
            }
        }
        return;
    }

    Field& field = staff >= 0 ? _staff_fields[staff] : _player_field;

    const auto next_of = [&](int from)
    {
        int best = from;
        const auto look = [&](bool exists, int to)
        {
            if(exists && field.distance[to] < field.distance[best])
            {
                best = to;
            }
        };
        const int ways = _map(field.first)[from].ways;
        look(ways & way_left, from - 1);
        look(ways & way_right, from + 1);
        look(ways & way_up, from - columns);
        look(ways & way_down, from + columns);
        return best;
    };
    const auto place_of = [&](int cell) { return point_of(_map(field.first), cell); };
    const bool decides = (_frame + index) % 8 == 0 || (! enemy.way.x && ! enemy.way.y);

    if(enemy.detour)
    {
        --enemy.detour;
    }

    if(decides)
    {
        const bool direct = ! enemy.detour && _reaches(enemy.position, goal);

        // Off the straight way: stay on the way round for a while, or it turns back and forth between the two
        if(enemy.direct && ! direct)
        {
            enemy.detour = detour_frames / 2;
        }

        enemy.direct = direct;
        enemy.way = goal;
    }

    if(! enemy.direct)
    {
        _update_field(field, goal, staff >= 0);
    }

    const int here = cell_of(enemy.position);
    const int from = open_cell(_map(field.first), enemy.position);
    const int next = from == here ? next_of(from) : from;
    // In a spot no cell leads to, such as where a crate stood at first, the last step goes straight at the goal
    const bool last = ! enemy.direct && from == field.root && ! field.touches;
    enemy.breaks = last || (! enemy.direct && field.first);

    // Cut off since the distances were worked out: they are due again
    if(! enemy.direct && ! field.first && field.distance[from] == unreachable)
    {
        field.goal = -1;
    }

    // On the way round it heads for the farthest place it can walk straight to
    if(decides && ! enemy.direct)
    {
        int cell = next;
        enemy.way = place_of(cell);

        for(int i = 0; i < look_ahead && ! enemy.detour; ++i)
        {
            cell = next_of(next_of(cell));

            if(! _reaches(enemy.position, place_of(cell)))
            {
                break;
            }

            enemy.way = place_of(cell);
        }
    }
    else if(! enemy.direct && (enemy.detour || distance_squared(enemy.position, enemy.way) < 2))
    {
        enemy.way = place_of(next);
    }

    const Vec target = enemy.direct || last ? goal : enemy.way;
    Vec movement = towards(enemy.position, target, speed_of(enemy));

    // A distance that rounds to nothing is walked too, or it would stand there for good
    if(! movement.x && ! movement.y)
    {
        movement = { target.x - enemy.position.x, target.y - enemy.position.y };
    }

    // Close behind another one it falls back, or the two would hold each other up
    for(int i = 0; i < max_enemies; ++i)
    {
        const Enemy& other = enemies[i];

        if(near(other))
        {
            const int dx = (other.position.x - enemy.position.x) / 16;
            const int dy = (other.position.y - enemy.position.y) / 16;
            const int ahead = dx * movement.x + dy * movement.y;
            const int beside = absolute(dx * movement.y - dy * movement.x);

            if(ahead > beside || (! ahead && ! beside && i < index))
            {
                movement = { movement.x / 2, movement.y / 2 };
                break;
            }
        }
    }

    const Vec before = enemy.position;
    turn(enemy, movement);
    _slide(enemy.position, movement, enemy_walk_half_width, enemy_walk_half_height);

    const bool leads = absolute(movement.x) >= absolute(movement.y);

    if(leads ? enemy.position.x != before.x : enemy.position.y != before.y)
    {
        return;
    }

    // Caught on a corner: the slow axis creeps or rounds to zero, so close it at full speed
    const int speed = speed_of(enemy);
    enemy.position = before;
    _slide(enemy.position, { leads ? 0 : limited(target.x - before.x, -speed, speed),
                             leads ? limited(target.y - before.y, -speed, speed) : 0 },
           enemy_walk_half_width, enemy_walk_half_height);

    // Still caught: take the way round cell by cell for a while
    if(enemy.position.x == before.x && enemy.position.y == before.y)
    {
        enemy.direct = false;
        enemy.detour = detour_frames;
    }
}

// Distances to a goal, redone when it changes cells, one field per frame. Where the plan leaves no way to touch it,
// they count as if every crate stood in its first place.
void World::_update_field(Field& field, const Vec& goal, bool staff)
{
    if((goal.x == field.seen.x && goal.y == field.seen.y && field.goal >= 0) || (_field_updated && field.goal >= 0))
    {
        return;
    }

    const int half_width = staff ? staff_half_width : player_half_width;
    const int half_height = staff ? staff_half_height : player_half_height;
    int goal_cell = touching_cell(_plan, goal, half_width, half_height);
    int first_cell = goal_cell;
    bool first = false;

    if(goal_cell < 0)
    {
        first_cell = touching_cell(_map(true), goal, half_width, half_height);
        first = first_cell >= 0;
        goal_cell = first ? first_cell : open_cell(_plan, goal);
    }

    field.seen = goal;
    field.touches = first_cell >= 0;

    if(goal_cell == field.goal && (field.first || ! first))
    {
        return;
    }

    _field_updated = true;
    field.goal = goal_cell;
    _search(field, goal_cell, first);

    for(const Enemy& enemy : enemies)
    {
        if(! first && enemy.state == EnemyState::chasing && field.distance[open_cell(_plan, enemy.position)] == unreachable)
        {
            first_cell = touching_cell(_map(true), goal, half_width, half_height);
            field.touches = first_cell >= 0;
            _search(field, first_cell < 0 ? open_cell(_map(true), goal) : first_cell, true);
            return;
        }
    }
}

// Breadth-first from the goal's cell
void World::_search(Field& field, int goal_cell, bool first)
{
    const Cell* map = _map(first);
    field.first = first;
    field.root = goal_cell;

    for(unsigned char& distance : field.distance)
    {
        distance = unreachable;
    }

    static short queue[cells];
    int head = 0;
    int tail = 0;
    queue[tail++] = static_cast<short>(goal_cell);
    field.distance[goal_cell] = 0;

    while(head < tail)
    {
        const int from = queue[head++];
        const int ways = map[from].ways;
        const int distance = limited(field.distance[from] + 1, 0, unreachable - 1);
        const auto visit = [&](bool way, int to)
        {
            if(way && field.distance[to] == unreachable)
            {
                field.distance[to] = static_cast<unsigned char>(distance);
                queue[tail++] = static_cast<short>(to);
            }
        };
        visit(ways & way_left, from - 1);
        visit(ways & way_right, from + 1);
        visit(ways & way_up, from - columns);
        visit(ways & way_down, from + columns);
    }
}

// Whether an enemy's body fits along the straight line
bool World::_reaches(const Vec& from, const Vec& to) const
{
    Vec position = from;
    const Vec stride = towards(from, to, 8 * unit);
    const Rect goal = body_at(to, staff_half_width, staff_half_height);

    for(int i = 0; i < 40; ++i)
    {
        const Rect body = body_at(position, enemy_walk_half_width, enemy_walk_half_height);

        if(overlaps(body, goal))
        {
            return true;
        }

        if(! is_free(body))
        {
            return false;
        }

        position.x += stride.x;
        position.y += stride.y;
    }

    return false;
}

void World::_step_boss()
{
    if(boss.flash)
    {
        --boss.flash;
    }

    if(_boss_on_floor() && hurts(boss.burning, burn_beat))
    {
        _hurt_boss(burn_damage);
    }

    if(_boss_on_floor() && hurts(boss.poisoned, poison_beat))
    {
        _hurt_boss(poison_damage);
    }

    if(boss.state == BossState::dying)
    {
        if(--boss.timer <= 0)
        {
            boss.state = BossState::none;
        }
        return;
    }

    if(boss.state != BossState::fighting)
    {
        return;
    }

    const BossRules& rules = boss_rules[int(boss.kind)];
    const Vec goal = _goal_of(boss.position);
    boss.faces_left = goal.x < boss.position.x;

    if(--boss.idle <= 0)
    {
        boss.idle = _pause(EnemyKind::slimelet);
        events |= event_boss_idle;
    }

    --boss.clock;

    if(boss.attacking)
    {
        const bool leaps = boss.attack == BossAttack::leap;
        const int left = --boss.attacking;

        if(leaps && left < leap_frames - leap_windup && left >= leap_land + leap_fall + leap_warn)
        {
            _slide(boss.position, towards(boss.position, goal, leap_speed), boss_half_width, boss_half_height);
        }

        if(left == (leaps ? leap_land : boss_attack_frames - boss_attack_hit))
        {
            _boss_attack();
        }
    }
    else if(boss.rest)
    {
        --boss.rest;
    }
    else
    {
        if(! overlaps(body_at(boss.position, boss_half_width, boss_half_height),
                      body_at(goal, staff_half_width, staff_half_height)))
        {
            _slide(boss.position, towards(boss.position, goal, rules.speed), boss_half_width, boss_half_height);
        }

        if(boss.clock <= 0)
        {
            boss.attack = rules.attacks[_random.draw(rules.attack_count - (helpers() >= rules.helpers_alive))];
            const bool leaps = boss.attack == BossAttack::leap;
            boss.attacking = leaps ? leap_frames : boss_attack_frames;
            boss.rest = boss.kind == BossKind::spider ? spider_rest : 0;
            // All but the slime walk a whole way after they stood
            boss.clock = _boss_pause() + (boss.kind == BossKind::slime ? 0 : boss.attacking + boss.rest);
        }
    }

    if(! boss.height())
    {
        const Rect reach = body_at(boss.position, boss_half_width + 1, boss_half_height + 1);
        inflict(boss.poisoned, _catches_egg(reach), egg_poison_frames);
        _touch(reach, 1);
    }
}

int Boss::height() const
{
    if(! attacking || attack != BossAttack::leap)
    {
        return 0;
    }

    const int rises = (leap_frames - leap_windup - attacking) * 12;
    const int falls = (attacking - leap_land) * leap_height / leap_fall;
    return limited(rises < falls ? rises : falls, 0, leap_height);
}

bool World::_boss_on_floor() const
{
    return boss.state == BossState::fighting && ! boss.height();
}

void World::_boss_attack()
{
    const BossRules& rules = boss_rules[int(boss.kind)];
    const Vec goal = _goal_of(boss.position);
    Vec aim = towards(boss.position, goal, boss_shot_speed);

    if(! aim.x && ! aim.y)
    {
        aim = { 0, boss_shot_speed };
    }

    switch(boss.attack)
    {
    case BossAttack::burst:
        _spray(boss.position, aim, 6 + _random.draw(3), boss_shot_range, 1,
               boss.kind == BossKind::spider, boss.kind == BossKind::troll);
        break;

    case BossAttack::ring:
    case BossAttack::leap:
        for(int i = 0; i < ring_shots; ++i)
        {
            const Vec velocity = turned(aim, i * full_turn / ring_shots);
            _shoot_enemy(boss.position, { velocity.x * 3 / 4, velocity.y * 3 / 4 }, boss_shot_range,
                         1, false, boss.kind == BossKind::troll, boss.kind == BossKind::spider);
        }
        break;

    case BossAttack::globs:
        for(int i = 0; i < rules.thrown; ++i)
        {
            const Vec spread = { (_random.draw(2 * glob_spread + 1) - glob_spread) * unit,
                                 (_random.draw(2 * glob_spread + 1) - glob_spread) * unit };
            _throw_glob(boss.position,
                        { limited(goal.x + spread.x, (playfield.x + 8) * unit, (playfield.x + playfield.w - 8) * unit),
                          limited(goal.y + spread.y, (playfield.y + 8) * unit, (playfield.y + playfield.h - 8) * unit) });
        }
        break;

    case BossAttack::cauldron:
        _throw_cauldron(boss.position, goal, 1);
        break;

    case BossAttack::falls:
        for(int i = 0; i < fall_count; ++i)
        {
            Vec spot;

            do
            {
                spot = { (near_x + _random.draw(far_x - near_x + 1)) * unit, (near_y + _random.draw(far_y - near_y + 1)) * unit };
            }
            while(distance_squared(spot, player.position) < fall_distance * fall_distance);

            _add({ true, false, spot, {}, fall_frames + i * fall_interval, 0, 0, true });
        }
        break;

    default:
    {
        constexpr Vec spots[] = { { -28, 0 }, { 28, 0 }, { 0, 20 } };
        const int count = rules.fewest_helpers + _random.draw(rules.most_helpers - rules.fewest_helpers + 1);

        for(int i = 0; i < count && helpers() < rules.helpers_alive; ++i)
        {
            const Vec spot = { limited(boss.position.x + spots[i].x * unit, near_x * unit, far_x * unit),
                               limited(boss.position.y + spots[i].y * unit, near_y * unit, far_y * unit) };
            _spawn(rules.helper, spot);
        }
        return;
    }
    }

    events |= event_boss_shot;
}

void World::_shoot_enemy(const Vec& from, const Vec& velocity, int range, int damage, bool poisons, bool burns, bool slows)
{
    const int frames = range / square_root(velocity.x * velocity.x + velocity.y * velocity.y);
    _add({ true, false, from, velocity, frames, frames, damage, false, 0, poisons, burns, false, slows });
}

void World::_spray(const Vec& from, const Vec& aim, int count, int range, int damage, bool poisons, bool burns)
{
    constexpr int cone = full_turn * 50 / 360;

    for(int i = 0; i < count; ++i)
    {
        const int angle = (2 * i + 1) * cone / (2 * count) - cone / 2 + _random.draw(35) - 17;
        const int percent = 80 + _random.draw(41);
        const Vec velocity = turned(aim, angle);
        _shoot_enemy(from, { velocity.x * percent / 100, velocity.y * percent / 100 }, range, damage, poisons, burns);
    }
}

void World::_throw_glob(const Vec& from, const Vec& to)
{
    const int needed = square_root(distance_squared(from, to)) * unit / glob_speed;
    const int frames = needed < glob_min_frames ? glob_min_frames : needed;
    _add({ true, true, from, { (to.x - from.x) / frames, (to.y - from.y) / frames }, frames, frames });
}

void World::_throw_cauldron(const Vec& from, const Vec& to, int damage)
{
    const int needed = square_root(distance_squared(from, to)) * unit / cauldron_speed;
    const int frames = needed < glob_min_frames ? glob_min_frames : needed;
    _add({ true, true, from, { (to.x - from.x) / frames, (to.y - from.y) / frames }, frames, frames, damage, false, 0, false, true, true });
}

void World::_add(const EnemyShot& added)
{
    for(EnemyShot& shot : enemy_shots)
    {
        if(! shot.alive)
        {
            shot = added;
            return;
        }
    }
}

bool World::_sets_off(const EnemyShot& pile)
{
    const Rect bones = body_at(pile.position, 9, 8);
    bool hit = boss.kind == BossKind::rat || pile.left < -pile_stay_frames || distance_squared(pile.position, player.position) < pile_reach * pile_reach;

    for(Shot& shot : shots)
    {
        if(! hit && shot.alive && overlaps(orb_at(shot.position), bones))
        {
            hit = true;
            shot.alive = stats.pierces || shot.effect == Step::pierces;
        }
    }

    return hit;
}

// Sets on fire whoever stands in the lantern's circle
void World::_shine()
{
    const auto lit = [&](const Vec& position)
    {
        return distance_squared(position, player.position) <= lantern_radius * lantern_radius;
    };

    for(Enemy& enemy : enemies)
    {
        inflict(enemy.burning, fights(enemy) && lit(enemy.position), lantern_linger);
    }

    inflict(boss.burning, _boss_on_floor() && lit(boss.position), lantern_linger);
}

Vec World::orbiting() const
{
    const int angle = orbit * full_turn / orbit_frames;
    return { player.position.x + sine(angle + full_turn / 4) * orbit_radius,
             player.position.y - orbit_middle * unit + sine(angle) * orbit_radius };
}

bool World::_can_reach(int target) const
{
    return target == max_enemies ? _boss_on_floor() : target >= 0 && fights(enemies[target]);
}

// It picks somebody by chance and stays at them, else it keeps near the player. The eye flies over everything
void World::_step_friend(Friend& self, int damage, bool flies)
{
    self.since_hit += self.since_hit < friend_hit_interval;

    if(! _can_reach(self.target))
    {
        self.target = -1;
        int count = 0;

        for(int i = 0; i <= max_enemies; ++i)
        {
            if(_can_reach(i) && ! _random.draw(++count))
            {
                self.target = i;
            }
        }
    }

    const bool fighting = self.target >= 0;
    const Vec& goal = ! fighting ? player.position : self.target == max_enemies ? boss.position : enemies[self.target].position;
    const Rect body = { self.position.x / unit - 5, self.position.y / unit - 7, 10, 8 };
    // It stays at the edge of whom it fights, so both can be seen
    self.moves = fighting ? ! overlaps(body, self.target == max_enemies ? hurtbox_of(boss) : hurtbox_of(enemies[self.target])) :
                            distance_squared(self.position, goal) > friend_distance * friend_distance;

    if(self.moves)
    {
        const Vec straight = towards(self.position, goal, fighting ? friend_speed : friend_calm_speed);
        self.facing = facing_of(straight, self.facing);

        if(flies)
        {
            self.position = { limited(self.position.x + straight.x, near_x * unit, far_x * unit),
                              limited(self.position.y + straight.y, near_y * unit, far_y * unit) };
        }
        else
        {
            const Vec before = self.position;
            _slide(self.position, self.aside ? turned(straight, self.leftwards ? full_turn / 4 : -full_turn / 4) : straight,
                   skunk_half_width, skunk_half_height);
            const int done = absolute(self.position.x - before.x) + absolute(self.position.y - before.y);
            self.aside -= self.aside > 0;

            // Something is in its way: along it for a while, the other way the next time
            if(done < friend_calm_speed / 2)
            {
                self.aside = skunk_aside_frames;
                self.leftwards = ! self.leftwards;
            }
        }
    }

    if(! fighting || self.since_hit < friend_hit_interval)
    {
        return;
    }

    for(Enemy& enemy : enemies)
    {
        if(hits(body, enemy))
        {
            self.since_hit = 0;
            _hurt_enemy(enemy, towards(self.position, enemy.position, knockback_speed), damage);
            return;
        }
    }

    if(_boss_on_floor() && overlaps(body, hurtbox_of(boss)))
    {
        self.since_hit = 0;
        _hurt_boss(damage);
    }
}

void World::_step_enemy_shots()
{
    const Rect hurtbox = { player.position.x / unit - 5, player.position.y / unit - 16, 10, 19 };
    const bool guarded = items & bit(Item::eye) && ! eye_flies;
    orbit = orbit + 1 < orbit_frames ? orbit + 1 : 0;
    const Rect guard = guarded ? body_at(orbiting(), 4, 4) : Rect();

    for(EnemyShot& shot : enemy_shots)
    {
        if(! shot.alive)
        {
            continue;
        }

        if(shot.warded)
        {
            shot.alive = --shot.warded;
            continue;
        }

        if(shot.bone)
        {
            shot.velocity = steered(shot.position, shot.velocity, _goal_of(shot.position), bone_speed, bone_slope);
        }

        shot.position.x += shot.velocity.x;
        shot.position.y += shot.velocity.y;
        --shot.left;

        if(shot.glob || shot.falls)
        {
            if(shot.left <= 0 && (shot.glob || _sets_off(shot)))
            {
                shot.alive = false;
                // The first of its shots may take its place
                const EnemyShot landed = shot;
                events |= landed.cauldron ? event_cauldron_breaks : event_glob_lands;
                const int turn = _random.draw(full_turn);

                for(int i = 0; i < glob_drops; ++i)
                {
                    // Those of a cauldron fly unevenly, as in the original
                    const int aside = landed.cauldron ? _random.draw(87) - 43 : 0;
                    const int pace = landed.cauldron ? 70 + _random.draw(61) : 100;
                    const int reach = landed.cauldron ? 60 + _random.draw(71) : 100;
                    _shoot_enemy(landed.position, turned({ boss_shot_speed * pace / 100, 0 }, turn + i * full_turn / glob_drops + aside),
                                 glob_drop_range * reach / 100,
                                 landed.cauldron ? landed.damage : 1, boss.kind == BossKind::rat, landed.cauldron,
                                 boss.kind == BossKind::spider);
                }
            }
            continue;
        }

        if(shot.left <= 0 || _stops_shot(shot.position))
        {
            shot.alive = false;
            continue;
        }

        const Rect orb = orb_at(shot.position);

        if(guarded && overlaps(orb, guard))
        {
            shot.warded = ward_frames;
            continue;
        }

        for(Staff& staff : staffs)
        {
            const Rect box = { staff.position.x / unit - 4, staff.position.y / unit - 24, 8, 26 };

            if(shot.alive && staff.standing && overlaps(orb, box))
            {
                shot.alive = false;

                if(! staff.invulnerable)
                {
                    _hurt_staff(staff, shot.damage);
                }
            }
        }

        if(shot.alive && ! player.invulnerable && overlaps(orb, hurtbox))
        {
            if(stats.wards && ! _random.draw(ward_chance))
            {
                shot.warded = ward_frames;
                continue;
            }

            shot.alive = false;
            _hurt_player(shot.damage, towards({}, shot.velocity, player_knockback_speed), shot.poisons, shot.burns, shot.slows);
        }
    }
}

void World::_step_pickups()
{
    const Rect body = body_at(player.position, player_half_width, player_half_height);

    for(Pickup& pickup : floor.rooms[room].loot)
    {
        if(pickup.kind == PickupKind::none || player.dead || ! overlaps(body_at(pickup.position, 6, 5), body))
        {
            continue;
        }

        int healed = 0;

        switch(pickup.kind)
        {
        case PickupKind::key:
            ++keys;
            break;

        case PickupKind::crystal:
            if(staffs_owned == max_staffs)
            {
                continue;
            }

            // During the recharge its own staff comes on top of the one coming back
            staffs_owned += recharge ? 2 : 1;
            recharge = 0;
            break;

        case PickupKind::item:
        {
            const int most = stats.half_hearts;
            items |= bit(pickup.item);
            found = pickup.item;
            found_kind = PickupKind::item;
            found_left = found_frames;
            box_waits |= pickup.item == Item::game_box;
            keys += pickup.item == Item::key_ring ? ring_keys : 0;
            juice_rooms = pickup.item == Item::goblin_juice ? juice_length : juice_rooms;
            _unpacking = pickup.item == Item::package ? 1 + _random.draw(package_most) : _unpacking;
            stats = stats_of(items, books, juice_rooms);
            player.half_hearts += stats.half_hearts - most;
            player.poisoned = stats.half_hearts > most ? Status() : player.poisoned;
            inflict(player.poisoned, pickup.item == Item::rotten_egg, _poison_frames());
            break;
        }

        case PickupKind::speed_book:
        case PickupKind::range_book:
        case PickupKind::damage_book:
        case PickupKind::rate_book:
        case PickupKind::herbs:
        case PickupKind::glass_ball:
        case PickupKind::cross:
            if(carried != PickupKind::none)
            {
                continue;
            }

            carried = found_kind = pickup.kind;
            found_left = found_frames;
            break;

        default:
            if(player.half_hearts >= stats.half_hearts)
            {
                continue;
            }

            healed = pickup.kind == PickupKind::heart ? 2 : 1;
            player.half_hearts = limited(player.half_hearts + healed, 0, stats.half_hearts);
            player.poisoned = {};
            break;
        }

        pickup.kind = PickupKind::none;
        events |= healed ? event_heal : event_pickup;
    }

    // One per frame, as looking for a free place is costly
    if(_unpacking)
    {
        --_unpacking;
        const int drawn = _random.draw(100);
        _drop(drawn < package_key ? PickupKind::key : drawn < package_half_heart ? PickupKind::half_heart :
              drawn < package_heart ? PickupKind::heart : PickupKind::crystal, player.position.x / unit, player.position.y / unit);
    }
}

void World::_step_chest()
{
    Chest& chest = floor.rooms[room].chest;

    if((chest != Chest::closed && chest != Chest::locked) || player.dead)
    {
        return;
    }

    const Rect& box = layout().obstacles[layout().chest].footprint;
    const bool locked = chest == Chest::locked;

    const Vec size = _player_size();

    if(! overlaps(body_at(player.position, size.x + chest_reach, size.y + chest_reach), box) || (locked && ! keys))
    {
        return;
    }

    keys -= locked;
    chest = locked ? Chest::locked_open : Chest::open;
    events |= locked ? event_chest_opens | event_unlock : event_chest_opens;

    if(! locked && _random.draw(100) < chest_empty)
    {
        return;
    }

    const bool use = _random.draw(100) < chest_use;
    const int count = locked && ! use ? 1 + _random.draw(2) : 1;

    for(int i = 0; i < count; ++i)
    {
        const int kind = _random.draw(100);
        _drop(use ? _draw_use() : kind < chest_key ? PickupKind::key : kind < chest_half_heart ? PickupKind::half_heart :
              PickupKind::heart, box.x + box.w / 2, box.y + box.h + 8);
    }
}

// Each thing lying in the room becomes another of its kind
void World::_reroll()
{
    for(Pickup& pickup : floor.rooms[room].loot)
    {
        const int kind = int(pickup.kind);

        if(pickup.kind == PickupKind::none)
        {
            continue;
        }

        if(pickup.kind == PickupKind::item)
        {
            _put_item(pickup);
            continue;
        }

        const int first = int(is_use(pickup.kind) ? PickupKind::speed_book : PickupKind::half_heart);
        const int count = is_use(pickup.kind) ? use_count : int(PickupKind::item) - first;
        pickup.kind = PickupKind(first + (kind - first + 1 + _random.draw(count - 1)) % count);
    }
}

void World::_use()
{
    switch(carried)
    {
    case PickupKind::herbs:
        player.half_hearts = stats.half_hearts;
        player.poisoned = {};
        light = light_frames;
        events |= event_heal;
        break;

    case PickupKind::glass_ball:
        _reroll();
        events |= event_item_drops;
        break;

    case PickupKind::cross:
        for(Enemy& enemy : enemies)
        {
            ignite(enemy.burning, fights(enemy));
        }

        ignite(boss.burning, boss.state == BossState::fighting);
        events |= event_pickup;
        break;

    case PickupKind::speed_book:
        ++books.speed;
        events |= event_pickup;
        break;

    case PickupKind::range_book:
        ++books.range;
        events |= event_pickup;
        break;

    case PickupKind::damage_book:
        ++books.damage;
        events |= event_pickup;
        break;

    case PickupKind::rate_book:
        ++books.rate;
        events |= event_pickup;
        break;

    default:
        return;
    }

    stats = stats_of(items, books, juice_rooms);
    carried = PickupKind::none;
}

void World::_step_doors()
{
    if(player.dead)
    {
        return;
    }

    const int x = player.position.x / unit;
    const int y = player.position.y / unit;
    const Vec size = _player_size();

    for(int i = 0; i < 4; ++i)
    {
        const Vec out = outwards(Side(i));
        Rect body = body_at(player.position, size.x, size.y);
        body.x += 2 * out.x;
        body.y += 2 * out.y;

        if(keys && calm() && door(Side(i)) == DoorState::locked && ! inside(body, playfield) && overlaps(body, corridor(Side(i))))
        {
            --keys;
            floor.rooms[floor.rooms[room].next[i]].locked = false;
            events |= event_unlock;
        }
    }

    Side side;

    if(x < leave_margin)
    {
        side = Side::left;
    }
    else if(x > 2 * door_x - leave_margin)
    {
        side = Side::right;
    }
    else if(y < leave_margin)
    {
        side = Side::up;
    }
    else if(y > 2 * door_y - leave_margin)
    {
        side = Side::down;
    }
    else
    {
        return;
    }

    if(door(side) == DoorState::exit)
    {
        _to_courtyard = level == level_count - 1;
        climbs = ! _to_courtyard;
        _next_room = room;
        _next_side = opposite(side);
        _transition = 2 * fade_frames;
        return;
    }

    _to_well = _leads_to_well(side);
    _next_room = floor.rooms[room].next[int(side)];
    _next_side = opposite(side);
    _transition = 2 * fade_frames;
}

// The player only walks here. Once all is white, the figure of the ending stands still and shoots for a moment
void World::_step_outside(Input input)
{
    ++outside;

    if(white() == courtyard_fade && ! finished)
    {
        finished = true;
        player.position = { door_x * unit, ending_y * unit };
        player.facing = Side::down;
        _order_size = 0;
        staffs_owned = std::max(staffs_owned, 1);
        player.since_shot = stats.fire_interval;
    }

    input = finished ? Input() : input;
    input.shoot = finished && outside < courtyard_stay + courtyard_fade + ending_shoot_frames;
    _step_player(input);
    _step_shots();
}

bool Game::ending_asks() const
{
    return screen == Screen::ending && world.outside > courtyard_stay + courtyard_fade + ending_choice_frames;
}

int Game::story_picture() const
{
    return std::min(_story / story_picture_frames, story_fall);
}

int Game::story_shown() const
{
    return _story - story_picture() * story_picture_frames;
}

int Game::story_fade() const
{
    const bool falls = story_picture() == story_fall;
    const int left = (falls ? story_fall_frames : story_picture_frames) - 1 - story_shown();
    const int clear = falls ? left * story_fade_frames / story_dusk_frames : left;
    return std::max(0, story_fade_frames - std::min(story_shown(), clear));
}

int Game::story_shake() const
{
    const int left = story_shake_start + story_shake_frames - story_shown();
    return story_picture() == story_break && left <= story_shake_frames ? std::max(0, left) : 0;
}

void Game::_open_box()
{
    world.box_waits = false;
    screen = Screen::box;
    box = BoxGame();
    box.debug = debug_menu;
    box_shown = -box_dissolve_frames;
}

void Game::step(const Input& input)
{
    ++_clock;
    events = 0;

    const bool start = input.start && ! _last.start;
    box_found |= bool(world.items & bit(Item::game_box));
    const int first_choice = box_found ? choice_box : choice_reset;
    const bool confirm = start || (input.staff && ! _last.staff);

    switch(screen)
    {
    case Screen::playing:
        if(start && ! world.in_courtyard)
        {
            screen = Screen::paused;
            choice = first_choice;
            events = event_menu;
            break;
        }

        world.step(input);
        events = world.events;

        if(world.finished)
        {
            screen = Screen::ending;
        }
        else if(world.box_waits && ! world.found_left && world.calm() && ! world.fade() && ! world.player.dead)
        {
            _open_box();
        }
        break;

    case Screen::box:
        ++box_shown;

        if(box_shown == box_slide_in_frames)
        {
            events = event_box_on;
        }
        else if(box_shown > box_open_frames)
        {
            events = box.step(input, _last, _clock);
        }

        if(box.state == BoxState::left)
        {
            world.release_buttons();
            screen = Screen::playing;
        }
        break;

    case Screen::paused:
    {
        if(licence_page >= 0)
        {
            const bool next = (input.right && ! _last.right) || (input.down && ! _last.down);
            const bool previous = (input.left && ! _last.left) || (input.up && ! _last.up);
            const bool closes = confirm || (input.shoot && ! _last.shoot);
            const int page = closes ? -1 : std::clamp(licence_page + next - previous, 0, licence_page_count - 1);
            events = page == licence_page ? 0 : unsigned(event_menu);
            licence_page = page;
            break;
        }

        if((input.up && ! _last.up) || (input.down && ! _last.down))
        {
            const bool in_debug = choice >= choice_boss;
            const bool asks = choice >= choice_no;
            const int first = in_debug ? choice_boss : asks ? choice_no : first_choice;
            const int last = in_debug ? choice_back : asks ? choice_yes : debug_menu ? choice_debug : choice_licences;
            choice = input.up ? (choice == first ? last : choice - 1) : choice == last ? first : choice + 1;
            events = event_menu;
        }

        if((choice == choice_floor || choice == choice_item) && ((input.left && ! _last.left) || (input.right && ! _last.right)))
        {
            int& chosen = choice == choice_floor ? chosen_level : chosen_item;
            const int count = choice == choice_floor ? level_count : find_count;
            chosen = (chosen + (input.left ? count - 1 : 1)) % count;
            events = event_menu;
        }

        const bool back = input.shoot && ! _last.shoot;
        const bool resumes = start || back;

        if(choice >= choice_boss && (back || (choice == choice_back && confirm && ! start)))
        {
            choice = choice_debug;
            events = event_menu;
            break;
        }

        if((choice == choice_no && confirm && ! start) || ((choice == choice_no || choice == choice_yes) && back))
        {
            choice = choice_restart;
            events = event_menu;
            break;
        }

        if(! confirm && ! back)
        {
            break;
        }

        events = event_menu;

        if(! resumes && choice == choice_box)
        {
            _open_box();
            break;
        }

        if(! resumes && choice == choice_restart)
        {
            choice = choice_no;
            break;
        }

        if(! resumes && choice == choice_language)
        {
            english = ! english;
            break;
        }

        if(! resumes && choice == choice_licences)
        {
            licence_page = 0;
            break;
        }

        if(! resumes && choice == choice_debug)
        {
            choice = choice_boss;
            chosen_level = world.level;
            break;
        }

        if(! resumes && choice == choice_invincible)
        {
            world.invincible = ! world.invincible;
            break;
        }

        if(! resumes && choice == choice_reset)
        {
            world.reset_room();
        }
        else if(! resumes && choice == choice_yes)
        {
            world.start_in_well(_clock);
        }
        else if(! resumes && choice >= choice_boss)
        {
            if(choice == choice_boss)
            {
                world.go_to_boss();
            }
            else if(choice == choice_kill)
            {
                world.kill_all();
            }
            else if(choice == choice_floor)
            {
                world.go_to_floor(chosen_level);
            }
            else
            {
                world.lay_down(finds_by_name[chosen_item]);
            }

            events |= world.events;
        }

        world.release_buttons();
        screen = Screen::playing;
        break;
    }

    case Screen::ending:
        world.step(Input());
        events = world.events;

        if(confirm && ending_asks())
        {
            screen = Screen::title;
            events = event_menu;
        }
        break;

    default:
        _idle = input.any || screen == Screen::story ? 0 : _idle + 1;

        if(start || _story == story_fall * story_picture_frames + story_fall_frames - 1)
        {
            world.start_in_well(_clock, ! start);
            screen = Screen::playing;
            _story = 0;
            events = start ? unsigned(event_menu) : 0;
        }
        else if(screen == Screen::story)
        {
            ++_story;
        }
        else if(_idle == title_idle_frames)
        {
            screen = Screen::story;
        }
        break;
    }

    _last = input;
}

}
