#include "world.h"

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
    constexpr int door_half_width = 9;
    constexpr int door_reach = 14;                 // how far a door's corridor overlaps the playfield
    constexpr int leave_margin = 12;
    constexpr int muzzle_distance = 14;
    constexpr int staff_offset = 6;
    constexpr int staff_lift = 15;
    constexpr int shot_half = 2;
    constexpr int diagonal = 181;                  // unit / sqrt(2)
    constexpr int glob_speed = 384;
    constexpr int glob_min_frames = 30;
    constexpr int glob_spread = 30;
    constexpr int glob_drops = 6;
    constexpr int glob_drop_range = 40 * unit;
    constexpr int full_turn = 1024;
    constexpr int idle_min_frames = 120;
    constexpr int hop_ramp = 8;                    // px before and behind an obstacle in which a shot rises and sinks
    constexpr int idle_max_frames = 240;
    constexpr int far_away = 1 << 30;
    constexpr unsigned char unreachable = 255;
    constexpr int gap_distance = 128;              // from here on a distance leads out of a gap, never into it

    constexpr signed char floor_grid[3][4] = {
        { 4, 3, 6, -1 },
        { 1, 0, 2, 7 },
        { -1, 5, -1, -1 },
    };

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

    [[nodiscard]] bool inside(const Rect& body, const Rect& area)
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
        switch(side)
        {
        case Side::up:
            return { door_x * unit, near_y * unit };
        case Side::down:
            return { door_x * unit, far_y * unit };
        case Side::left:
            return { near_x * unit, door_y * unit };
        default:
            return { far_x * unit, door_y * unit };
        }
    }

    [[nodiscard]] Vec outwards(Side side)
    {
        switch(side)
        {
        case Side::up:
            return { 0, -1 };
        case Side::down:
            return { 0, 1 };
        case Side::left:
            return { -1, 0 };
        default:
            return { 1, 0 };
        }
    }

    [[nodiscard]] Facing facing_of(const Vec& movement, Facing current)
    {
        if(! movement.x && ! movement.y)
        {
            return current;
        }

        if(absolute(movement.x) >= absolute(movement.y))
        {
            return movement.x < 0 ? Facing::left : Facing::right;
        }

        return movement.y < 0 ? Facing::up : Facing::down;
    }

    // Where an orb is seen, which decides whom it hits
    [[nodiscard]] Rect orb_at(const Vec& ground)
    {
        Rect body = body_at(ground, shot_half, shot_half);
        body.y -= shot_height;
        return body;
    }

    [[nodiscard]] int cell_of(const Vec& position)
    {
        const int column = limited((position.x / unit - playfield.x) / 8, 0, playfield.w / 8 - 1);
        const int row = limited((position.y / unit - playfield.y) / 8, 0, playfield.h / 8 - 1);
        return row * (playfield.w / 8) + column;
    }

    [[nodiscard]] Vec centre_of(int cell)
    {
        return { (playfield.x + cell % (playfield.w / 8) * 8 + 4) * unit,
                 (playfield.y + cell / (playfield.w / 8) * 8 + 4) * unit };
    }

    enum class CellKind : unsigned char { blocked, narrow, wide };

    // Where in a cell an enemy stands best: with the room it needs, or only just
    struct Cell
    {
        CellKind kind;
        signed char x;
        signed char y;
        bool right;                                // whether the way to the next cell is free
        bool down;
    };

    constexpr int map_columns = playfield.w / 8;
    constexpr int map_rows = playfield.h / 8;

    struct WalkMaps
    {
        Cell cells[room_count][map_columns * map_rows];
    };

    constexpr bool fits(const RoomLayout& layout, const Rect& body)
    {
        if(body.x < playfield.x || body.x + body.w > playfield.x + playfield.w || body.y < playfield.y ||
                body.y + body.h > playfield.y + playfield.h)
        {
            return false;
        }

        for(int i = 0; i < layout.obstacle_count; ++i)
        {
            const Rect& box = layout.obstacles[i].footprint;

            if(body.x < box.x + box.w && box.x < body.x + body.w && body.y < box.y + box.h && box.y < body.y + body.h)
            {
                return false;
            }
        }

        return true;
    }

    constexpr bool fits(const RoomLayout& layout, int x, int y, int half_width, int half_height)
    {
        return fits(layout, { x - half_width, y - half_height, 2 * half_width, 2 * half_height });
    }

    // Whether a body gets from one place to another, first along one axis and then along the other
    constexpr bool connects(const RoomLayout& layout, const Rect& from, const Rect& to)
    {
        const int x = from.x < to.x ? from.x : to.x;
        const int y = from.y < to.y ? from.y : to.y;
        const int w = from.w + (from.x < to.x ? to.x - from.x : from.x - to.x);
        const int h = from.h + (from.y < to.y ? to.y - from.y : from.y - to.y);
        return (fits(layout, { x, from.y, w, from.h }) && fits(layout, { to.x, y, to.w, h })) ||
                (fits(layout, { from.x, y, from.w, h }) && fits(layout, { x, to.y, w, to.h }));
    }

    constexpr Cell walk_cell(const RoomLayout& layout, int column, int row)
    {
        const int x = playfield.x + column * 8 + 4;
        const int y = playfield.y + row * 8 + 4;

        for(CellKind kind : { CellKind::wide, CellKind::narrow })
        {
            const int half_width = kind == CellKind::wide ? enemy_walk_half_width : enemy_half_width;
            const int half_height = kind == CellKind::wide ? enemy_walk_half_height : enemy_half_height;

            for(int offset = 0; offset <= 4; ++offset)
            {
                for(int side : { -offset, offset })
                {
                    if(side < 4 && fits(layout, x + side, y, half_width, half_height))
                    {
                        return { kind, static_cast<signed char>(side), 0, false, false };
                    }

                    if(side < 4 && fits(layout, x, y + side, half_width, half_height))
                    {
                        return { kind, 0, static_cast<signed char>(side), false, false };
                    }
                }
            }
        }

        return { CellKind::blocked, 0, 0, false, false };
    }

    constexpr bool neighbours_connect(const RoomLayout& layout, const Cell* cells, int from, int to)
    {
        if(cells[from].kind == CellKind::blocked || cells[to].kind == CellKind::blocked)
        {
            return false;
        }

        const bool wide = cells[from].kind == CellKind::wide && cells[to].kind == CellKind::wide;
        const int half_width = wide ? enemy_walk_half_width : enemy_half_width;
        const int half_height = wide ? enemy_walk_half_height : enemy_half_height;
        const auto body = [&](int cell) -> Rect
        {
            return { playfield.x + cell % map_columns * 8 + 4 + cells[cell].x - half_width,
                     playfield.y + cell / map_columns * 8 + 4 + cells[cell].y - half_height, 2 * half_width, 2 * half_height };
        };
        return connects(layout, body(from), body(to));
    }

    constexpr WalkMaps make_walk_maps()
    {
        WalkMaps result = {};

        for(int room = 0; room < room_count; ++room)
        {
            for(int row = 0; row < map_rows; ++row)
            {
                for(int column = 0; column < map_columns; ++column)
                {
                    result.cells[room][row * map_columns + column] = walk_cell(room_layouts[room], column, row);
                }
            }

            Cell* cells = result.cells[room];

            for(int i = 0; i < map_columns * map_rows; ++i)
            {
                cells[i].right = i % map_columns < map_columns - 1 &&
                        neighbours_connect(room_layouts[room], cells, i, i + 1);
                cells[i].down = i < map_columns * (map_rows - 1) &&
                        neighbours_connect(room_layouts[room], cells, i, i + map_columns);
            }
        }

        return result;
    }

    constexpr WalkMaps walk_maps = make_walk_maps();

    constexpr int way_left = 1;
    constexpr int way_right = 2;
    constexpr int way_up = 4;
    constexpr int way_down = 8;
    constexpr int way_anywhere = way_left | way_right | way_up | way_down;
    constexpr int way_narrow = 16;
    constexpr int way_wide = 32;

    // Where to go from a cell and what kind it is; 0 for a blocked one
    [[nodiscard]] unsigned char ways_of(const Cell* map, int cell)
    {
        const int column = cell % map_columns;

        if(map[cell].kind == CellKind::blocked)
        {
            return 0;
        }

        return static_cast<unsigned char>(
                (map[cell].kind == CellKind::wide ? way_wide : way_narrow) |
                (column > 0 && map[cell - 1].right ? way_left : 0) | (map[cell].right ? way_right : 0) |
                (cell >= map_columns && map[cell - map_columns].down ? way_up : 0) | (map[cell].down ? way_down : 0));
    }

    [[nodiscard]] Vec point_of(int room, int cell)
    {
        const Cell& place = walk_maps.cells[room][cell];
        const Vec centre = centre_of(cell);
        return { centre.x + place.x * unit, centre.y + place.y * unit };
    }

    [[nodiscard]] bool fights(const Enemy& enemy)
    {
        return enemy.state == EnemyState::entering || enemy.state == EnemyState::chasing;
    }

    [[nodiscard]] Rect hurtbox_of(const Enemy& enemy)
    {
        const int height = enemy.kind == EnemyKind::zombie ? 20 : 10;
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

int neighbour(int room, Side side)
{
    for(int row = 0; row < 3; ++row)
    {
        for(int column = 0; column < 4; ++column)
        {
            if(floor_grid[row][column] == room)
            {
                const Vec step = outwards(side);
                const int x = column + step.x;
                const int y = row + step.y;
                return x < 0 || x > 3 || y < 0 || y > 2 ? -1 : floor_grid[y][x];
            }
        }
    }

    return -1;
}

Side opposite(Side side)
{
    return Side((int(side) + 2) % 4);
}

Vec facing_vector(Facing facing)
{
    switch(facing)
    {
    case Facing::up:
        return { 0, -1 };
    case Facing::left:
        return { -1, 0 };
    case Facing::right:
        return { 1, 0 };
    default:
        return { 0, 1 };
    }
}

Rect body_at(const Vec& position, int half_width, int half_height)
{
    return { position.x / unit - half_width, position.y / unit - half_height, half_width * 2, half_height * 2 };
}

bool overlaps(const Rect& a, const Rect& b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

World::World(unsigned seed)
{
    for(bool& held : _held)
    {
        held = false;
    }

    _order_size = 0;
    _shoot_held = false;
    _staff_held = false;
    _locked = Facing::down;
    start(seed);
}

void World::start(unsigned seed)
{
    _random = seed ? seed : 1;
    _frame = 0;
    _transition = 0;
    _staff_used = false;
    events = 0;
    has_key = false;
    boss_unlocked = false;
    finished = false;

    for(int i = 0; i < room_count; ++i)
    {
        cleared[i] = ! room_layouts[i].enemies && i != boss_room;
        pickups[i] = Pickup();
    }

    player = Player();
    player.half_hearts = player_half_hearts;
    player.since_shot = fire_interval;
    player.since_swing = swing_interval;
    staff = Staff();
    staff.half_hearts = staff_half_hearts;
    enter(start_room, Side::down);
    player.position = { 160 * unit, 98 * unit };
    player.facing = Facing::down;
}

void World::enter(int new_room, Side side)
{
    room = new_room;
    player.position = inside_door(side);
    wave_left = 0;
    wave_side = side;
    _wave_timer = spawn_interval;
    boss = Boss();

    if(staff.state == StaffState::standing)
    {
        staff.state = StaffState::held;
        events |= event_pickup;
    }

    for(Enemy& enemy : enemies)
    {
        enemy = Enemy();
    }

    for(Shot& shot : shots)
    {
        shot = Shot();
    }

    for(EnemyShot& shot : enemy_shots)
    {
        shot = EnemyShot();
    }

    for(int i = 0; i < cells; ++i)
    {
        _ways[i] = ways_of(walk_maps.cells[room], i);
    }

    _player_field.goal = -1;
    _staff_field.goal = -1;

    if(cleared[room])
    {
        return;
    }

    if(room == boss_room)
    {
        boss.state = BossState::fighting;
        boss.position = { 160 * unit, 86 * unit };
        boss.hit_points = boss_hit_points;
        boss.clock = boss_attack_interval;
        boss.idle = idle_max_frames;
        events |= event_boss_appears;
    }
    else
    {
        Side candidates[4];
        int count = 0;

        for(int i = 0; i < 4; ++i)
        {
            const bool locked = room == boss_door_room && Side(i) == Side::right && ! boss_unlocked;

            if(Side(i) != side && neighbour(room, Side(i)) >= 0 && ! locked)
            {
                candidates[count++] = Side(i);
            }
        }

        wave_left = room_layouts[room].enemies;
        wave_side = count ? candidates[_draw(count)] : side;
    }

    events |= event_door_closes;
}

bool World::combat() const
{
    if(wave_left || boss.state == BossState::fighting)
    {
        return true;
    }

    for(const Enemy& enemy : enemies)
    {
        if(fights(enemy))
        {
            return true;
        }
    }

    return false;
}

DoorState World::door(Side side) const
{
    if(room == boss_room && side == Side::up)
    {
        return combat() ? DoorState::closed : DoorState::exit;
    }

    if(neighbour(room, side) < 0)
    {
        return DoorState::none;
    }

    if(combat())
    {
        return DoorState::closed;
    }

    return room == boss_door_room && side == Side::right && ! boss_unlocked ? DoorState::locked : DoorState::open;
}

bool World::is_free(const Rect& body) const
{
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

    const RoomLayout& layout = room_layouts[room];

    for(int i = 0; i < layout.obstacle_count; ++i)
    {
        if(overlaps(body, layout.obstacles[i].footprint))
        {
            return false;
        }
    }

    return true;
}

int World::slimelets() const
{
    int count = 0;

    for(const Enemy& enemy : enemies)
    {
        count += enemy.kind == EnemyKind::slimelet && fights(enemy);
    }

    return count;
}

int World::hop(const Vec& ground, const Vec& velocity) const
{
    const RoomLayout& layout = room_layouts[room];
    const int x = ground.x / unit;
    const int y = ground.y / unit;
    const bool upright = absolute(velocity.y) > absolute(velocity.x);
    int result = 0;

    for(int i = 0; i < layout.obstacle_count; ++i)
    {
        const Obstacle& obstacle = layout.obstacles[i];
        const Rect& box = obstacle.footprint;
        const int bottom = box.y + box.h;
        const int beside = x < box.x ? box.x - x : (x > box.x + box.w ? x - box.x - box.w : 0);
        const int below = y > bottom ? y - bottom : 0;

        if(! obstacle.shoot_over || beside >= hop_ramp || below >= hop_ramp || (below && ! upright))
        {
            continue;
        }

        const int needed = y - below - orb_height - (bottom - obstacle.height) + 3;
        const int away = beside > below ? beside : below;
        const int height = needed * (hop_ramp - away) / hop_ramp;
        result = height > result ? height : result;
    }

    return result;
}

int World::fade() const
{
    return _transition > fade_frames ? 2 * fade_frames - _transition + 1 : _transition;
}

int World::_draw(int count)
{
    _random ^= _random << 13;
    _random ^= _random >> 17;
    _random ^= _random << 5;
    return int((_random >> 8) % unsigned(count));
}

void World::step(const Input& input)
{
    ++_frame;
    events = 0;
    _field_updated = false;

    // Directions are tracked at all times, so a held key acts at once after a pause in control
    _track_direction(Facing::left, input.left);
    _track_direction(Facing::right, input.right);
    _track_direction(Facing::up, input.up);
    _track_direction(Facing::down, input.down);

    if(_transition)
    {
        _step_transition();
        return;
    }

    if(player.dead)
    {
        ++player.dead;

        if(player.dead > death_frames)
        {
            start(_random);
        }

        return;
    }

    _step_player(input);
    _step_staff(input);
    _step_wave();

    for(int i = 0; i < max_enemies; ++i)
    {
        _step_enemy(i);
    }

    _step_boss();
    _step_shots();
    _step_enemy_shots();
    _step_pickup();
    _step_doors();
}

void World::release_staff_button()
{
    _staff_used = true;
}

void World::_step_transition()
{
    --_transition;

    if(_transition == fade_frames)
    {
        enter(_next_room, _next_side);
    }
}

void World::_track_direction(Facing direction, bool held)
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

void World::_step_player(const Input& input)
{
    const bool armed = staff.state == StaffState::held;
    const bool shooting = input.shoot;

    if(_order_size)
    {
        player.facing = Facing(_order[_order_size - 1]);
    }

    if(shooting)
    {
        if(! _shoot_held)
        {
            _locked = player.facing;
        }

        player.facing = _locked;
    }

    _shoot_held = shooting;

    const int x = int(input.right) - int(input.left);
    const int y = int(input.down) - int(input.up);
    const int speed = x && y ? player_speed * diagonal / unit : player_speed;
    _slide(player.position, { x * speed, y * speed }, player_half_width, player_half_height);
    player.walking = x || y;
    player.shooting = shooting;

    if(player.invulnerable)
    {
        --player.invulnerable;
    }

    if(player.hurt)
    {
        --player.hurt;
    }

    if(player.since_shot < fire_interval)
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

    if(shooting && armed && player.since_shot >= fire_interval)
    {
        const Vec direction = facing_vector(player.facing);
        Vec position = player.position;

        // Close to an obstacle or enemy the shot starts there instead of behind it
        for(int i = 0; i < muzzle_distance; ++i)
        {
            const Vec next = { position.x + direction.x * unit, position.y + direction.y * unit };
            bool stopped = _stops_shot(next);

            for(const Enemy& enemy : enemies)
            {
                stopped |= hits(orb_at(position), enemy);
            }

            if(stopped)
            {
                break;
            }

            position = next;
        }

        _shoot(position, { direction.x * shot_speed, direction.y * shot_speed }, 0);
        player.since_shot = 0;
    }
}

void World::_step_staff(const Input& input)
{
    const bool pressed = input.staff && ! _staff_held;
    _staff_held = input.staff;

    if(! input.staff)
    {
        _staff_used = false;
    }

    switch(staff.state)
    {
    case StaffState::held:
        if(pressed && ! _staff_used)
        {
            staff.position = { player.position.x, player.position.y + staff_offset * unit };

            if(! is_free(body_at(staff.position, staff_half_width, staff_half_height)))
            {
                staff.position = player.position;
            }

            staff.state = StaffState::standing;
            staff.half_hearts = staff_half_hearts;
            staff.invulnerable = 0;
            staff.since_shot = 0;
            staff.take = 0;
            _staff_used = true;
            _staff_field.goal = -1;
            events |= event_staff_set;
        }
        break;

    case StaffState::standing:
    {
        if(staff.invulnerable)
        {
            --staff.invulnerable;
        }

        const bool near = distance_squared(player.position, staff.position) <= take_distance * take_distance;

        if(input.staff && ! _staff_used && near)
        {
            ++staff.take;

            if(staff.take >= take_frames)
            {
                staff.state = StaffState::held;
                staff.take = 0;
                _staff_used = true;
                events |= event_pickup;
                return;
            }
        }
        else
        {
            staff.take = 0;
        }

        if(staff.since_shot < fire_interval)
        {
            ++staff.since_shot;
        }

        Vec target;

        if(staff.since_shot >= fire_interval && _nearest_enemy(staff.position, target))
        {
            _shoot(staff.position, towards(staff.position, target, shot_speed), staff_lift);
            staff.since_shot = 0;
        }
        break;
    }

    default:
        if(--staff.recharge <= 0)
        {
            staff.state = StaffState::held;
            staff.half_hearts = staff_half_hearts;
            events |= event_staff_charged;
        }
        break;
    }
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

    if(boss.state == BossState::fighting && distance_squared(from, boss.position) < nearest)
    {
        nearest = 0;
        position = boss.position;
    }

    return nearest < far_away;
}

void World::_shoot(const Vec& from, const Vec& velocity, int lift)
{
    for(Shot& shot : shots)
    {
        if(! shot.alive)
        {
            shot = { true, from, velocity, 0, lift };
            events |= event_shot;
            return;
        }
    }
}

bool World::_stops_shot(const Vec& position) const
{
    return ! inside(body_at(position, shot_half, shot_half), playfield) || _in_the_way(position);
}

// Whether an obstacle too high to shoot over stands there
bool World::_in_the_way(const Vec& position) const
{
    const Rect body = body_at(position, shot_half, shot_half);
    const RoomLayout& layout = room_layouts[room];

    for(int i = 0; i < layout.obstacle_count; ++i)
    {
        if(! layout.obstacles[i].shoot_over && overlaps(body, layout.obstacles[i].footprint))
        {
            return true;
        }
    }

    return false;
}

void World::_step_shots()
{
    for(Shot& shot : shots)
    {
        if(! shot.alive)
        {
            continue;
        }

        shot.position.x += shot.velocity.x;
        shot.position.y += shot.velocity.y;
        shot.travelled += shot_speed;

        if(shot.lift)
        {
            --shot.lift;
        }

        if(shot.travelled >= shot_range || _stops_shot(shot.position))
        {
            shot.alive = false;
            events |= event_impact;
            continue;
        }

        const Rect orb = orb_at(shot.position);

        for(Enemy& enemy : enemies)
        {
            if(! hits(orb, enemy))
            {
                continue;
            }

            shot.alive = false;
            events |= event_impact;
            _hurt_enemy(enemy, { shot.velocity.x * knockback_speed / shot_speed,
                                 shot.velocity.y * knockback_speed / shot_speed });
            break;
        }

        if(shot.alive && boss.state == BossState::fighting && overlaps(orb, hurtbox_of(boss)))
        {
            shot.alive = false;
            events |= event_impact;
            _hurt_boss();
        }
    }
}

void World::_hurt_enemy(Enemy& enemy, const Vec& push)
{
    enemy.hit_points -= shot_damage;
    enemy.flash = flash_frames;
    enemy.knockback = knockback_frames;
    enemy.knockback_direction = push;

    if(enemy.hit_points > 0)
    {
        events |= event_enemy_hurt;
        return;
    }

    enemy.state = EnemyState::dying;
    enemy.timer = dying_frames;
    events |= enemy.kind == EnemyKind::zombie ? event_enemy_dies : event_slimelet_dies;
    _check_cleared();
}

void World::_hurt_boss()
{
    boss.hit_points -= shot_damage;
    boss.flash = flash_frames;

    if(boss.hit_points > 0)
    {
        events |= event_enemy_hurt;
        return;
    }

    boss.hit_points = 0;
    boss.state = BossState::dying;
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

    for(EnemyShot& shot : enemy_shots)
    {
        shot.alive = false;
    }

    _check_cleared();
}

void World::_swing()
{
    player.since_swing = 0;
    events |= event_swing;
    const Vec direction = facing_vector(player.facing);

    for(Enemy& enemy : enemies)
    {
        if(fights(enemy) && _strikes(hurtbox_of(enemy)))
        {
            const Vec push = { direction.x * knockback_speed * sword_throw, direction.y * knockback_speed * sword_throw };
            _hurt_enemy(enemy, push);
        }
    }

    if(boss.state == BossState::fighting && _strikes(hurtbox_of(boss)))
    {
        _hurt_boss();
    }
}

// Whether a point of the box lies in the quarter circle before the player, with nothing in between
bool World::_strikes(const Rect& hurtbox) const
{
    const Vec direction = facing_vector(player.facing);
    const int x = player.position.x / unit;
    const int y = player.position.y / unit;

    for(int row = hurtbox.y; row <= hurtbox.y + hurtbox.h; row += 2)
    {
        for(int column = hurtbox.x; column <= hurtbox.x + hurtbox.w; column += 2)
        {
            const int dx = column - x;
            const int dy = row - (y - shot_height);
            const int ahead = dx * direction.x + dy * direction.y;
            const int aside = absolute(dx * direction.y) + absolute(dy * direction.x);

            if(ahead < aside || dx * dx + dy * dy > sword_reach * sword_reach)
            {
                continue;
            }

            bool free = true;

            for(int step = 1; step <= 4 && free; ++step)
            {
                free = ! _in_the_way({ (x + dx * step / 4) * unit, (y + dy * step / 4) * unit });
            }

            if(free)
            {
                return true;
            }
        }
    }

    return false;
}

void World::_check_cleared()
{
    if(cleared[room] || combat())
    {
        return;
    }

    cleared[room] = true;
    events |= event_door_opens;

    if(room == boss_room)
    {
        events |= event_exit_appears;
        return;
    }

    PickupKind kind = PickupKind::key;

    if(room != key_room)
    {
        const int drawn = _draw(100);
        kind = drawn < 40 ? PickupKind::none : (drawn < 75 ? PickupKind::half_heart : PickupKind::heart);
    }

    if(kind == PickupKind::none)
    {
        return;
    }

    // The free place nearest to the middle the player can walk to
    _update_field(_player_field, player.position);
    int nearest = far_away;
    int place = cell_of(player.position);

    for(int row = 0, i = 0; row < rows; ++row)
    {
        for(int column = 0; column < columns; ++column, ++i)
        {
            const int x = playfield.x + column * 8 + 4 - door_x;
            const int y = playfield.y + row * 8 + 4 - door_y;
            const int distance = x * x + y * y;

            if(distance < nearest && (_ways[i] & way_wide) && _player_field.distance[i] != unreachable)
            {
                nearest = distance;
                place = i;
            }
        }
    }

    pickups[room] = { kind, centre_of(place) };
    events |= event_item_drops;
}

void World::_step_wave()
{
    if(! wave_left || --_wave_timer > 0)
    {
        return;
    }

    _wave_timer = spawn_interval;
    --wave_left;
    const Vec inner = inside_door(wave_side);
    const Vec out = outwards(wave_side);
    _spawn(EnemyKind::zombie, { inner.x + out.x * 24 * unit, inner.y + out.y * 24 * unit }, EnemyState::entering,
           wave_side);

    if(! wave_left)
    {
        events |= event_door_closes;
    }
}

void World::_spawn(EnemyKind kind, const Vec& position, EnemyState state, Side side)
{
    for(Enemy& enemy : enemies)
    {
        if(enemy.state == EnemyState::none)
        {
            enemy = Enemy();
            enemy.kind = kind;
            enemy.state = state;
            enemy.position = position;
            enemy.entered = side;
            enemy.hit_points = kind == EnemyKind::zombie ? zombie_hit_points : slimelet_hit_points;
            enemy.voice = idle_min_frames + _draw(idle_max_frames - idle_min_frames + 1);
            return;
        }
    }
}

bool World::_staff_is_nearer(const Vec& position) const
{
    return staff.state == StaffState::standing &&
            distance_squared(position, staff.position) < distance_squared(position, player.position);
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

    switch(enemy.state)
    {
    case EnemyState::entering:
    {
        const Vec out = outwards(enemy.entered);
        const Vec inner = inside_door(enemy.entered);
        enemy.position.x -= out.x * enemy_speed;
        enemy.position.y -= out.y * enemy_speed;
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
        break;

    case EnemyState::dying:
        if(--enemy.timer <= 0)
        {
            enemy.state = EnemyState::none;
        }
        return;

    default:
        return;
    }

    if(--enemy.voice <= 0)
    {
        const bool zombie = enemy.kind == EnemyKind::zombie;
        const int pause = idle_min_frames + _draw(idle_max_frames - idle_min_frames + 1);
        enemy.voice = zombie ? 2 * pause : pause;
        events |= zombie ? event_enemy_idle : event_slimelet_idle;
    }

    const Rect touch = body_at(enemy.position, enemy_half_width + 1, enemy_half_height + 1);

    if(! player.invulnerable && overlaps(touch, body_at(player.position, player_half_width, player_half_height)))
    {
        enemy.attack = attack_frames;
        _hurt_player();
    }

    if(staff.state == StaffState::standing && ! staff.invulnerable &&
            overlaps(touch, body_at(staff.position, staff_half_width, staff_half_height)))
    {
        enemy.attack = attack_frames;
        _hurt_staff();
    }
}

void World::_hurt_player()
{
    if(player.invulnerable || player.dead)
    {
        return;
    }

    --player.half_hearts;
    player.invulnerable = invulnerable_frames;
    player.hurt = hurt_frames;
    events |= event_player_hurt;

    if(player.half_hearts <= 0)
    {
        player.half_hearts = 0;
        player.dead = 1;

        for(Shot& shot : shots)
        {
            shot.alive = false;
        }
    }
}

void World::_hurt_staff()
{
    --staff.half_hearts;
    staff.invulnerable = invulnerable_frames;

    if(staff.half_hearts > 0)
    {
        events |= event_staff_hit;
        return;
    }

    staff.state = StaffState::broken;
    staff.recharge = recharge_frames;
    staff.take = 0;
    events |= event_staff_breaks;
}

// Enemies keep more room than their body needs, unless they stand in a gap already or squeeze in on purpose
void World::_walk(Enemy& enemy, const Vec& movement, bool squeeze) const
{
    if(squeeze || ! is_free(body_at(enemy.position, enemy_walk_half_width, enemy_walk_half_height)))
    {
        _slide(enemy.position, movement, enemy_half_width, enemy_half_height);
    }
    else
    {
        _slide(enemy.position, movement, enemy_walk_half_width, enemy_walk_half_height);
    }
}

void World::_chase(int index)
{
    Enemy& enemy = enemies[index];

    if(enemy.knockback)
    {
        --enemy.knockback;
        _walk(enemy, enemy.knockback_direction, false);
        return;
    }

    // Two enemies on one spot drift apart
    for(int i = 0; i < index; ++i)
    {
        const Enemy& other = enemies[i];

        if(fights(other) && absolute(enemy.position.x - other.position.x) < 10 * unit &&
                absolute(enemy.position.y - other.position.y) < 7 * unit)
        {
            const Vec push = { enemy.position.x < other.position.x ? -enemy_speed / 2 : enemy_speed / 2,
                               enemy.position.y < other.position.y ? -enemy_speed / 2 : enemy_speed / 2 };
            _walk(enemy, push, false);
            break;
        }
    }

    const bool at_staff = _staff_is_nearer(enemy.position);
    const Vec goal = at_staff ? staff.position : player.position;
    const Rect body = body_at(enemy.position, enemy_half_width, enemy_half_height);

    if(overlaps(body, body_at(goal, staff_half_width, staff_half_height)))
    {
        return;
    }

    if((_frame + index) % 8 == 0)
    {
        enemy.direct = _reaches(enemy.position, goal);
    }

    Vec target = goal;
    bool squeeze = ! (_ways[cell_of(goal)] & way_wide);

    if(! enemy.direct)
    {
        Field& field = at_staff ? _staff_field : _player_field;
        _update_field(field, goal);

        const int from = cell_of(enemy.position);
        const int column = from % columns;
        int best = from;
        const auto look = [&](bool exists, int to)
        {
            if(exists && field.distance[to] < field.distance[best])
            {
                best = to;
            }
        };

        const int ways = _ways[from] ? _ways[from] : way_anywhere;
        look(column > 0 && (ways & way_left), from - 1);
        look(column < columns - 1 && (ways & way_right), from + 1);
        look(from >= columns && (ways & way_up), from - columns);
        look(from < columns * (rows - 1) && (ways & way_down), from + columns);

        if(best != from && best != field.goal)
        {
            target = point_of(room, best);
            squeeze = ! (_ways[best] & way_wide);
        }
    }

    const Vec movement = towards(enemy.position, target, enemy_speed);
    const Vec before = enemy.position;
    enemy.facing = facing_of(movement, enemy.facing);
    _walk(enemy, movement, squeeze);

    // Caught on a corner by less than a pixel: the slow axis rounds to zero, so close it at full speed
    if(enemy.position.x == before.x && enemy.position.y == before.y)
    {
        _walk(enemy, { limited(target.x - before.x, -enemy_speed, enemy_speed),
                       limited(target.y - before.y, -enemy_speed, enemy_speed) }, squeeze);
    }
}

// Breadth-first distances from the goal's cell, redone when the goal changes cells, one field per frame
void World::_update_field(Field& field, const Vec& goal)
{
    const int goal_cell = cell_of(goal);

    if(goal_cell == field.goal || (_field_updated && field.goal >= 0))
    {
        return;
    }

    _field_updated = true;
    field.goal = goal_cell;

    for(unsigned char& distance : field.distance)
    {
        distance = unreachable;
    }

    static short queue[cells];
    static short gap_queue[2 * cells];
    int head = 0;
    int tail = 0;
    int gaps = 0;
    queue[tail++] = static_cast<short>(goal_cell);
    field.distance[goal_cell] = 0;

    // First from the goal: out of a gap it may lie in, but into no other
    while(head < tail)
    {
        const int from = queue[head++];
        const int ways = _ways[from] ? _ways[from] : way_anywhere;
        const int distance = limited(field.distance[from] + 1, 0, gap_distance - 1);
        const int column = from % columns;
        const bool wide = ways & way_wide;
        bool at_gap = false;
        const auto visit = [&](int to)
        {
            if(field.distance[to] == unreachable && _ways[to])
            {
                if(wide && ! (_ways[to] & way_wide))
                {
                    at_gap = true;
                    return;
                }

                field.distance[to] = static_cast<unsigned char>(distance);
                queue[tail++] = static_cast<short>(to);
            }
        };

        if((ways & way_left) && column > 0)
        {
            visit(from - 1);
        }

        if((ways & way_right) && column < columns - 1)
        {
            visit(from + 1);
        }

        if((ways & way_up) && from >= columns)
        {
            visit(from - columns);
        }

        if((ways & way_down) && from < columns * (rows - 1))
        {
            visit(from + columns);
        }

        if(at_gap)
        {
            gap_queue[gaps++] = static_cast<short>(from);
        }
    }

    // Then into the gaps, for enemies to get out
    for(head = 0; head < gaps; ++head)
    {
        const int from = gap_queue[head];
        const int ways = _ways[from];
        const int distance = limited(field.distance[from] + 1, gap_distance, unreachable - 1);
        const auto visit = [&](int way, int to)
        {
            if((ways & way) && field.distance[to] == unreachable)
            {
                field.distance[to] = static_cast<unsigned char>(distance);
                gap_queue[gaps++] = static_cast<short>(to);
            }
        };
        visit(way_left, from - 1);
        visit(way_right, from + 1);
        visit(way_up, from - columns);
        visit(way_down, from + columns);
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

    const bool at_staff = _staff_is_nearer(boss.position);
    const Vec goal = at_staff ? staff.position : player.position;
    boss.faces_left = goal.x < boss.position.x;

    if(--boss.idle <= 0)
    {
        boss.idle = idle_min_frames + _draw(idle_max_frames - idle_min_frames + 1);
        events |= event_boss_idle;
    }

    --boss.clock;

    if(boss.attacking)
    {
        --boss.attacking;

        if(boss.attacking == boss_attack_frames - boss_attack_hit)
        {
            _boss_attack();
        }
    }
    else
    {
        if(! overlaps(body_at(boss.position, boss_half_width, boss_half_height),
                      body_at(goal, staff_half_width, staff_half_height)))
        {
            _slide(boss.position, towards(boss.position, goal, boss_speed), boss_half_width, boss_half_height);
        }

        if(boss.clock <= 0)
        {
            boss.clock = boss_attack_interval;
            boss.attacking = boss_attack_frames;
            boss.attack = BossAttack(_draw(slimelets() < max_slimelets ? 4 : 3));
        }
    }

    const Rect touch = body_at(boss.position, boss_half_width + 1, boss_half_height + 1);

    if(overlaps(touch, body_at(player.position, player_half_width, player_half_height)))
    {
        _hurt_player();
    }

    if(staff.state == StaffState::standing && ! staff.invulnerable &&
            overlaps(touch, body_at(staff.position, staff_half_width, staff_half_height)))
    {
        _hurt_staff();
    }
}

void World::_boss_attack()
{
    const Vec goal = _staff_is_nearer(boss.position) ? staff.position : player.position;
    Vec aim = towards(boss.position, goal, boss_shot_speed);

    if(! aim.x && ! aim.y)
    {
        aim = { 0, boss_shot_speed };
    }

    switch(boss.attack)
    {
    case BossAttack::burst:
    {
        constexpr int cone = full_turn * 50 / 360;
        const int count = 6 + _draw(3);

        for(int i = 0; i < count; ++i)
        {
            const int angle = (2 * i + 1) * cone / (2 * count) - cone / 2 + _draw(35) - 17;
            const int percent = 80 + _draw(41);
            const Vec velocity = turned(aim, angle);
            _shoot_enemy(boss.position, { velocity.x * percent / 100, velocity.y * percent / 100 }, boss_shot_range);
        }
        break;
    }

    case BossAttack::ring:
        for(int i = 0; i < 16; ++i)
        {
            const Vec velocity = turned(aim, i * full_turn / 16);
            _shoot_enemy(boss.position, { velocity.x * 3 / 4, velocity.y * 3 / 4 }, boss_shot_range);
        }
        break;

    case BossAttack::globs:
        for(int i = 0; i < boss_glob_count; ++i)
        {
            const Vec spread = { (_draw(2 * glob_spread + 1) - glob_spread) * unit,
                                 (_draw(2 * glob_spread + 1) - glob_spread) * unit };
            _throw_glob(boss.position,
                        { limited(goal.x + spread.x, (playfield.x + 8) * unit, (playfield.x + playfield.w - 8) * unit),
                          limited(goal.y + spread.y, (playfield.y + 8) * unit, (playfield.y + playfield.h - 8) * unit) });
        }
        break;

    default:
    {
        constexpr Vec spots[] = { { -28, 0 }, { 28, 0 }, { 0, 20 } };
        const int count = 1 + _draw(3);

        for(int i = 0; i < count && slimelets() < max_slimelets; ++i)
        {
            const Vec spot = { limited(boss.position.x + spots[i].x * unit, near_x * unit, far_x * unit),
                               limited(boss.position.y + spots[i].y * unit, near_y * unit, far_y * unit) };
            _spawn(EnemyKind::slimelet, spot, EnemyState::chasing, Side::up);
        }
        return;
    }
    }

    events |= event_boss_shot;
}

void World::_shoot_enemy(const Vec& from, const Vec& velocity, int range)
{
    const int speed = square_root(velocity.x * velocity.x + velocity.y * velocity.y);

    for(EnemyShot& shot : enemy_shots)
    {
        if(! shot.alive && speed)
        {
            const int frames = range / speed;
            shot = { true, false, from, velocity, frames, frames };
            return;
        }
    }
}

void World::_throw_glob(const Vec& from, const Vec& to)
{
    const int distance = square_root(distance_squared(from, to)) * unit;
    const int needed = distance / glob_speed;
    const int frames = needed < glob_min_frames ? glob_min_frames : needed;

    for(EnemyShot& shot : enemy_shots)
    {
        if(! shot.alive)
        {
            shot = { true, true, from, { (to.x - from.x) / frames, (to.y - from.y) / frames }, frames, frames };
            return;
        }
    }
}

void World::_step_enemy_shots()
{
    const Rect hurtbox = { player.position.x / unit - 5, player.position.y / unit - 16, 10, 19 };
    const Rect staff_box = { staff.position.x / unit - 4, staff.position.y / unit - 24, 8, 26 };

    for(EnemyShot& shot : enemy_shots)
    {
        if(! shot.alive)
        {
            continue;
        }

        shot.position.x += shot.velocity.x;
        shot.position.y += shot.velocity.y;
        --shot.left;

        if(shot.glob)
        {
            if(shot.left <= 0)
            {
                shot.alive = false;
                events |= event_glob_lands;
                const int turn = _draw(full_turn);

                for(int i = 0; i < glob_drops; ++i)
                {
                    _shoot_enemy(shot.position, turned({ boss_shot_speed, 0 }, turn + i * full_turn / glob_drops),
                                 glob_drop_range);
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

        if(staff.state == StaffState::standing && overlaps(orb, staff_box))
        {
            shot.alive = false;

            if(! staff.invulnerable)
            {
                _hurt_staff();
            }
        }
        else if(! player.invulnerable && overlaps(orb, hurtbox))
        {
            shot.alive = false;
            _hurt_player();
        }
    }
}

void World::_step_pickup()
{
    Pickup& pickup = pickups[room];

    if(pickup.kind == PickupKind::none || player.dead ||
            ! overlaps(body_at(pickup.position, 6, 5), body_at(player.position, player_half_width, player_half_height)))
    {
        return;
    }

    if(pickup.kind == PickupKind::key)
    {
        has_key = true;
        events |= event_pickup;
    }
    else
    {
        if(player.half_hearts >= player_half_hearts)
        {
            return;
        }

        const int healed = player.half_hearts + (pickup.kind == PickupKind::heart ? 2 : 1);
        player.half_hearts = healed > player_half_hearts ? player_half_hearts : healed;
        events |= event_heal;
    }

    pickup.kind = PickupKind::none;
}

void World::_step_doors()
{
    if(player.dead)
    {
        return;
    }

    const int x = player.position.x / unit;
    const int y = player.position.y / unit;

    if(has_key && door(Side::right) == DoorState::locked && absolute(y - door_y) < door_half_width &&
            x + player_half_width >= playfield.x + playfield.w - 2)
    {
        has_key = false;
        boss_unlocked = true;
        events |= event_unlock;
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
        finished = true;
        return;
    }

    _next_room = neighbour(room, side);
    _next_side = opposite(side);
    _transition = 2 * fade_frames;
}

void Game::step(const Input& input)
{
    ++_clock;
    events = 0;

    const bool start = input.start && ! _last.start;
    const bool confirm = start || (input.staff && ! _last.staff);

    switch(screen)
    {
    case Screen::playing:
        if(start)
        {
            screen = Screen::paused;
            choice = 0;
            events = event_menu;
            break;
        }

        world.step(input);
        events = world.events;

        if(world.finished)
        {
            screen = Screen::ending;
        }
        break;

    case Screen::paused:
        if((input.up && ! _last.up) || (input.down && ! _last.down))
        {
            choice = 1 - choice;
            events = event_menu;
        }

        if(start || (confirm && ! choice))
        {
            world.release_staff_button();
            screen = Screen::playing;
            events = event_menu;
        }
        else if(confirm)
        {
            screen = Screen::title;
            events = event_menu;
        }
        break;

    case Screen::ending:
        if(start)
        {
            screen = Screen::title;
            events = event_menu;
        }
        break;

    default:
        if(start)
        {
            world.start(_clock);
            screen = Screen::playing;
            events = event_menu;
        }
        break;
    }

    _last = input;
}

}
