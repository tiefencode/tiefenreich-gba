#include "world.h"

namespace game
{

namespace
{
    constexpr int near_edge = 28;
    constexpr int far_edge = 292;
    constexpr int door_y = 90;
    constexpr int muzzle_distance = 14;
    constexpr int muzzle_lift = 6;
    constexpr int shot_half = 2;
    constexpr int diagonal = 181;                  // unit / sqrt(2)
    constexpr unsigned char unreachable = 255;

    [[nodiscard]] int absolute(int value)
    {
        return value < 0 ? -value : value;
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

    [[nodiscard]] int limited(int value, int limit)
    {
        return value > limit ? limit : (value < -limit ? -limit : value);
    }

    [[nodiscard]] bool inside(const Rect& body, const Rect& area)
    {
        return body.x >= area.x && body.y >= area.y && body.x + body.w <= area.x + area.w &&
                body.y + body.h <= area.y + area.h;
    }

    void slide(Vec& position, const Vec& movement, int half_width, int half_height)
    {
        Vec moved = { position.x + movement.x, position.y };

        if(is_free(body_at(moved, half_width, half_height)))
        {
            position = moved;
        }

        moved = { position.x, position.y + movement.y };

        if(is_free(body_at(moved, half_width, half_height)))
        {
            position = moved;
        }
    }

    [[nodiscard]] bool stops_shot(const Vec& position)
    {
        const Rect body = body_at(position, shot_half, shot_half);

        if(! inside(body, playfield))
        {
            return true;
        }

        for(const Obstacle& obstacle : obstacles)
        {
            if(! obstacle.shoot_over && overlaps(body, obstacle.footprint))
            {
                return true;
            }
        }

        return false;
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

bool is_free(const Rect& body)
{
    if(! inside(body, playfield))
    {
        return false;
    }

    for(const Obstacle& obstacle : obstacles)
    {
        if(overlaps(body, obstacle.footprint))
        {
            return false;
        }
    }

    return true;
}

World::World()
{
    player.position = { 160 * unit, 98 * unit };
    zombie.timer = respawn_frames;

    for(int row = 0; row < rows; ++row)
    {
        for(int column = 0; column < columns; ++column)
        {
            const Vec centre = { (playfield.x + column * cell + cell / 2) * unit,
                                 (playfield.y + row * cell + cell / 2) * unit };
            _blocked[row * columns + column] = ! is_free(body_at(centre, zombie_half_width, zombie_half_height));
        }
    }
}

void World::step(const Input& input)
{
    ++_frame;

    // Directions are tracked while dead too, so a held key acts at once after the restart
    _track_direction(Facing::left, input.left);
    _track_direction(Facing::right, input.right);
    _track_direction(Facing::up, input.up);
    _track_direction(Facing::down, input.down);

    if(player.dead)
    {
        ++player.dead;

        if(player.dead > death_frames)
        {
            const int total_kills = kills;
            *this = World();
            kills = total_kills;
        }

        return;
    }

    _step_player(input);
    _step_shots();
    _step_zombie();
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

void World::_step_player(const Input& input)
{
    if(_order_size)
    {
        player.facing = Facing(_order[_order_size - 1]);
    }

    if(input.shoot)
    {
        if(! _shoot_held)
        {
            _locked = player.facing;
        }

        player.facing = _locked;
    }

    _shoot_held = input.shoot;

    const int x = int(input.right) - int(input.left);
    const int y = int(input.down) - int(input.up);
    const int speed = x && y ? player_speed * diagonal / unit : player_speed;
    slide(player.position, { x * speed, y * speed }, player_half_width, player_half_height);
    player.walking = x || y;
    player.shooting = input.shoot;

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

    if(input.shoot && player.since_shot >= fire_interval)
    {
        _fire();
    }
}

void World::_fire()
{
    for(Shot& shot : shots)
    {
        if(shot.alive)
        {
            continue;
        }

        const Vec direction = facing_vector(player.facing);
        Vec position = { player.position.x, player.position.y - muzzle_lift * unit };

        // Close to an obstacle the shot starts in front of it instead of behind it
        for(int i = 0; i < muzzle_distance; ++i)
        {
            const Vec next = { position.x + direction.x * unit, position.y + direction.y * unit };

            if(stops_shot(next))
            {
                break;
            }

            position = next;
        }

        shot.alive = true;
        shot.position = position;
        shot.direction = direction;
        shot.travelled = 0;
        player.since_shot = 0;
        return;
    }
}

void World::_step_shots()
{
    for(Shot& shot : shots)
    {
        if(! shot.alive)
        {
            continue;
        }

        shot.position.x += shot.direction.x * shot_speed;
        shot.position.y += shot.direction.y * shot_speed;
        shot.travelled += shot_speed;

        if(shot.travelled >= shot_range || stops_shot(shot.position))
        {
            shot.alive = false;
            continue;
        }

        if(zombie.state != ZombieState::entering && zombie.state != ZombieState::chasing)
        {
            continue;
        }

        const Rect hurtbox = { zombie.position.x / unit - 8, zombie.position.y / unit - 20, 16, 23 };

        if(! overlaps(body_at(shot.position, shot_half, shot_half), hurtbox))
        {
            continue;
        }

        shot.alive = false;
        zombie.hit_points -= shot_damage;
        zombie.flash = flash_frames;
        zombie.knockback = knockback_frames;
        zombie.knockback_direction = shot.direction;

        if(zombie.hit_points <= 0)
        {
            zombie.state = ZombieState::dying;
            zombie.timer = dying_frames;
            ++kills;
        }
    }
}

void World::_step_zombie()
{
    if(zombie.flash)
    {
        --zombie.flash;
    }

    if(zombie.attack)
    {
        --zombie.attack;
    }

    switch(zombie.state)
    {
    default:
        if(--zombie.timer <= 0)
        {
            zombie = Zombie();
            zombie.state = ZombieState::entering;
            zombie.position = { (_enter_left ? 4 : 316) * unit, door_y * unit };
            zombie.facing = _enter_left ? Facing::right : Facing::left;
            _enter_left = ! _enter_left;
        }
        return;

    case ZombieState::entering:
        zombie.position.x += zombie.facing == Facing::right ? zombie_speed : -zombie_speed;

        if(zombie.position.x >= near_edge * unit && zombie.position.x <= far_edge * unit)
        {
            zombie.state = ZombieState::chasing;
            _field_cell = -1;
        }
        break;

    case ZombieState::chasing:
        _chase();
        break;

    case ZombieState::dying:
        if(--zombie.timer <= 0)
        {
            zombie.state = ZombieState::away;
            zombie.timer = respawn_frames;
        }
        return;
    }

    const Rect body = body_at(zombie.position, zombie_half_width + 1, zombie_half_height + 1);

    if(overlaps(body, body_at(player.position, player_half_width, player_half_height)) && ! player.invulnerable)
    {
        --player.half_hearts;
        player.invulnerable = invulnerable_frames;
        player.hurt = hurt_frames;
        zombie.attack = 3 * 60 / 8;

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
}

void World::_chase()
{
    if(zombie.knockback)
    {
        --zombie.knockback;
        slide(zombie.position, { zombie.knockback_direction.x * knockback_speed,
                                 zombie.knockback_direction.y * knockback_speed },
              zombie_half_width, zombie_half_height);
        return;
    }

    const Rect body = body_at(zombie.position, zombie_half_width, zombie_half_height);

    if(overlaps(body, body_at(player.position, player_half_width, player_half_height)))
    {
        return;
    }

    if(_frame % 8 == 0)
    {
        _direct = _sees_player();
    }

    Vec target = player.position;

    if(! _direct)
    {
        _update_field();

        const int from = _cell_of(zombie.position);
        const int column = from % columns;
        const int row = from / columns;
        int best = from;

        if(column > 0 && _distance[from - 1] < _distance[best])
        {
            best = from - 1;
        }

        if(column < columns - 1 && _distance[from + 1] < _distance[best])
        {
            best = from + 1;
        }

        if(row > 0 && _distance[from - columns] < _distance[best])
        {
            best = from - columns;
        }

        if(row < rows - 1 && _distance[from + columns] < _distance[best])
        {
            best = from + columns;
        }

        if(best != from && best != _field_cell)
        {
            target = { (playfield.x + best % columns * cell + cell / 2) * unit,
                       (playfield.y + best / columns * cell + cell / 2) * unit };
        }
    }

    const Vec movement = towards(zombie.position, target, zombie_speed);
    zombie.facing = facing_of(movement, zombie.facing);

    const Vec before = zombie.position;
    slide(zombie.position, movement, zombie_half_width, zombie_half_height);

    // Caught on a corner by less than a pixel: the slow axis rounds to zero, so close it at full speed
    if(zombie.position.x == before.x && zombie.position.y == before.y)
    {
        slide(zombie.position, { limited(target.x - before.x, zombie_speed), limited(target.y - before.y, zombie_speed) },
              zombie_half_width, zombie_half_height);
    }
}

int World::_cell_of(const Vec& position)
{
    const int column = (position.x / unit - playfield.x) / cell;
    const int row = (position.y / unit - playfield.y) / cell;
    return row * columns + column;
}

// Breadth-first distances from the player's cell, redone only when the player changes cells
void World::_update_field()
{
    const int player_cell = _cell_of(player.position);

    if(player_cell == _field_cell)
    {
        return;
    }

    _field_cell = player_cell;

    for(unsigned char& distance : _distance)
    {
        distance = unreachable;
    }

    static short queue[columns * rows];
    int head = 0;
    int tail = 0;
    queue[tail++] = static_cast<short>(player_cell);
    _distance[player_cell] = 0;

    while(head < tail)
    {
        const int from = queue[head++];
        const int column = from % columns;
        const auto next_distance = static_cast<unsigned char>(_distance[from] + 1);
        const auto visit = [&](int to)
        {
            if(! _blocked[to] && _distance[to] == unreachable)
            {
                _distance[to] = next_distance;
                queue[tail++] = static_cast<short>(to);
            }
        };

        if(column > 0)
        {
            visit(from - 1);
        }

        if(column < columns - 1)
        {
            visit(from + 1);
        }

        if(from >= columns)
        {
            visit(from - columns);
        }

        if(from < columns * (rows - 1))
        {
            visit(from + columns);
        }
    }
}

// Whether the zombie's body fits along the straight line to the player
bool World::_sees_player() const
{
    Vec position = zombie.position;
    const Vec stride = towards(position, player.position, 4 * unit);
    const Rect goal = body_at(player.position, player_half_width, player_half_height);

    for(int i = 0; i < 80; ++i)
    {
        const Rect body = body_at(position, zombie_half_width, zombie_half_height);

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

}
