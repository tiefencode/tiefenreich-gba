#include "box_game.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>

namespace game
{

namespace
{
    constexpr int reach = box_cell - 2;            // two figures closer than that touch
    constexpr int opened_walls = 8;                // for more than one way, beside those at dead ends

    [[nodiscard]] bool touch(int x, int y, const Walker& other)
    {
        return std::abs(x - other.x()) < reach && std::abs(y - other.y()) < reach;
    }

    [[nodiscard]] bool touch(int x, int y, const BoxBoss& boss)
    {
        constexpr int middle = (box_boss_size - box_cell) / 2;
        constexpr int far = (box_boss_size + box_cell) / 2 - 2;
        return std::abs(x - boss.x - middle) < far && std::abs(y - boss.y - middle) < far;
    }

    void go(Walker& walker)
    {
        if(++walker.step == box_cell)
        {
            walker.column += outwards(walker.facing).x;
            walker.row += outwards(walker.facing).y;
            walker.step = 0;
        }
    }

    void turn_back(Walker& walker)
    {
        walker.column += outwards(walker.facing).x;
        walker.row += outwards(walker.facing).y;
        walker.step = box_cell - walker.step;
        walker.facing = opposite(walker.facing);
    }
}

unsigned long long BoxGame::step(const Input& input, const Input& last, unsigned seed)
{
    const bool start = input.start && ! last.start;
    const bool confirm = input.staff && ! last.staff;
    _events = 0;
    _want(input, last);
    ++clock;

    switch(state)
    {
    case BoxState::title:
        if(start || confirm)
        {
            _random = Random(seed);
            hearts = box_hearts;
            rooms = 0;
            hurt = 0;
            std::fill(std::begin(ups), std::end(ups), 0);
            _enter();
            _change(BoxState::playing);
            _events = event_box_menu;
        }
        break;

    case BoxState::playing:
        if(start)
        {
            choice = box_resume;
            _change(BoxState::menu);
            _events = event_box_menu;
            break;
        }

        if(ready)
        {
            --ready;
            break;
        }

        _step_player(input, last);

        if(state == BoxState::playing)
        {
            for(Skeleton& skeleton : skeletons)
            {
                if(skeleton.hits)
                {
                    _step_skeleton(skeleton);
                }
            }

            if(boss.hits)
            {
                _step_boss();
                _step_bone();
            }
        }

        if(! hearts)
        {
            strike = 0;
            std::fill(std::begin(shots), std::end(shots), BoxShot());
            _change(BoxState::dying);
        }
        break;

    case BoxState::dying:
        if(clock == box_still_frames)
        {
            _events = event_box_over;
        }
        else if(clock == box_still_frames + box_turns * box_turn_frames + box_lie_frames)
        {
            _change(BoxState::over);
        }
        break;

    case BoxState::sliding:
        if(clock == box_slide_frames)
        {
            const bool last_room = rooms == box_boss_room;
            hurt = last_room ? 0 : hurt;
            _change(last_room ? BoxState::won : BoxState::playing);
            _events = last_room ? event_box_won : event_box_door;
        }
        break;

    case BoxState::menu:
        if((input.up && ! last.up) || (input.down && ! last.down))
        {
            const int choices = debug ? 3 : 2;
            choice = (choice + (input.up ? choices - 1 : 1)) % choices;
            _events = event_box_menu;
        }
        else if(start || confirm || (input.shoot && ! last.shoot))
        {
            _change(! confirm || choice == box_resume ? BoxState::playing : choice == box_quit ? BoxState::left : BoxState::debug);
            choice = 0;
            _events = event_box_menu;
        }
        break;

    case BoxState::debug:
        _step_debug(input, last);
        break;

    // The player walks down and then to the one in the middle
    case BoxState::won:
        _way += box_player_speed;

        if(_way >= 60)
        {
            _way -= 60;
            player.facing = player.row < box_meeting_row ? Side::down : Side::right;
            go(player);

            if(player.column == box_meeting_column)
            {
                _change(BoxState::met);
            }
        }
        break;

    case BoxState::met:
    case BoxState::over:
        if((start || confirm) && clock > box_over_frames)
        {
            _change(BoxState::title);
            _events = event_box_menu;
        }
        break;

    default:
        break;
    }

    return _events;
}

int BoxGame::skeletons_left() const
{
    return std::count_if(std::begin(skeletons), std::end(skeletons), [](const Skeleton& skeleton) { return skeleton.hits > 0; });
}

int BoxGame::shots_left() const
{
    return std::count_if(std::begin(shots), std::end(shots), [](const BoxShot& shot) { return shot.flies; });
}

int BoxGame::turns() const
{
    return state == BoxState::dying ? std::clamp((clock - box_still_frames) / box_turn_frames, 0, box_turns) : 0;
}

void BoxGame::_change(BoxState next)
{
    state = next;
    clock = 0;
}

// The way to the end without playing there
void BoxGame::_step_debug(const Input& input, const Input& last)
{
    if((input.up && ! last.up) || (input.down && ! last.down))
    {
        choice = (choice + (input.up ? box_back : 1)) % (box_back + 1);
        _events = event_box_menu;
    }
    else if((input.shoot && ! last.shoot) || (input.staff && ! last.staff && choice == box_back))
    {
        _change(BoxState::menu);
        choice = box_debug;
        _events = event_box_menu;
    }
    else if(input.staff && ! last.staff)
    {
        _change(BoxState::playing);
        _events = event_box_menu;

        if(choice == box_to_boss)
        {
            rooms = box_boss_room - 1;
            _enter();
        }
        else if(skeletons_left() || boss.hits)
        {
            std::fill(std::begin(skeletons), std::end(skeletons), Skeleton());
            boss.hits = 0;
            _win();
        }
    }
}

void BoxGame::_enter()
{
    player = Walker();
    player.column = 1;
    player.row = box_door_row;
    strike = _shot_wait = 0;
    std::fill(std::begin(shots), std::end(shots), BoxShot());
    heart_lies = false;
    ready = box_ready_frames;
    _build();
    _aim = -1;
    _measure();

    const bool maze = rooms < box_boss_room - 1;
    const int hits = _hits();
    const int count = maze ? std::min(box_first_skeletons + rooms / box_rooms_per_skeleton, box_most_skeletons) : 0;
    boss = BoxBoss();
    boss.hits = rooms == box_boss_room - 1 ? box_boss_hits : 0;
    boss.x = (box_columns - 2) * box_cell - box_boss_size;
    boss.y = box_door_row * box_cell - box_cell / 2;
    up_lies = false;

    for(int i = 0; i < box_most_skeletons; ++i)
    {
        Skeleton& skeleton = skeletons[i];
        skeleton = Skeleton();

        while(i < count && ! skeleton.hits)
        {
            skeleton.column = 1 + 2 * _random.draw(box_columns / 2);
            skeleton.row = 1 + 2 * _random.draw(box_rows / 2);
            const bool taken = std::any_of(skeletons, skeletons + i, [&](const Skeleton& other)
                                           { return other.column == skeleton.column && other.row == skeleton.row; });
            skeleton.hits = ! taken && _cells[skeleton.row * box_columns + skeleton.column] >= box_skeleton_distance ? hits : 0;
        }
    }

    if(maze && rooms && rooms % box_rooms_per_skeleton == 0)
    {
        _lay_up();
    }
}

int BoxGame::_hits() const
{
    return box_skeleton_hits + rooms / box_rooms_per_hit;
}

// One of those the player can still use, at a place away from the entrance
void BoxGame::_lay_up()
{
    BoxStat wanted[box_stats];
    int count = 0;

    for(int i = 0; i < box_stats; ++i)
    {
        if(ups[i] < box_most_ups)
        {
            wanted[count++] = BoxStat(i);
        }
    }

    up_lies = count;

    if(up_lies)
    {
        up = wanted[_random.draw(count)];

        do
        {
            up_column = 1 + 2 * _random.draw(box_columns / 2);
            up_row = 1 + 2 * _random.draw(box_rows / 2);
        }
        while(_cells[up_row * box_columns + up_column] < box_skeleton_distance);
    }
}

// Every other cell is a place; a walk through all of them opens the walls between, then some more go. The last rooms are empty
void BoxGame::_build()
{
    constexpr int ways[] = { -box_columns, 1, box_columns, -1 };
    std::fill(std::begin(_cells), std::end(_cells), wall_cell);

    if(rooms >= box_boss_room - 1)
    {
        for(int row = 1; row < box_rows - 1; ++row)
        {
            std::fill_n(_cells + row * box_columns + 1, box_columns - 2, 0);
        }

        return;
    }

    const auto inside = [](int cell, int way)
    {
        const int column = cell % box_columns + (way == 1 ? 2 : way == -1 ? -2 : 0);
        const int row = cell / box_columns + (way == box_columns ? 2 : way == -box_columns ? -2 : 0);
        return column > 0 && column < box_columns && row > 0 && row < box_rows;
    };

    unsigned char path[(box_columns / 2) * (box_rows / 2)];
    int length = 1;
    path[0] = box_door_row * box_columns + 1;
    _cells[path[0]] = 0;

    while(length)
    {
        const int cell = path[length - 1];
        const int first = _random.draw(4);
        bool goes = false;

        for(int i = 0; i < 4 && ! goes; ++i)
        {
            const int way = ways[(first + i) % 4];

            if(inside(cell, way) && _cells[cell + 2 * way] == wall_cell)
            {
                _cells[cell + way] = _cells[cell + 2 * way] = 0;
                path[length++] = cell + 2 * way;
                goes = true;
            }
        }

        length -= ! goes;
    }

    const auto open_one = [&](int cell)
    {
        const int first = _random.draw(4);

        for(int i = 0; i < 4; ++i)
        {
            const int way = ways[(first + i) % 4];

            if(inside(cell, way) && _cells[cell + way] == wall_cell)
            {
                _cells[cell + way] = 0;
                return;
            }
        }
    };

    for(int row = 1; row < box_rows; row += 2)
    {
        for(int column = 1; column < box_columns; column += 2)
        {
            const int cell = row * box_columns + column;
            const int exits = std::count_if(std::begin(ways), std::end(ways), [&](int way) { return _cells[cell + way] != wall_cell; });

            if(exits == 1)
            {
                open_one(cell);
            }
        }
    }

    for(int i = 0; i < opened_walls; ++i)
    {
        open_one((1 + 2 * _random.draw(box_rows / 2)) * box_columns + 1 + 2 * _random.draw(box_columns / 2));
    }
}

// The way of every cell to the one the player is nearest to, unless it is still the same
void BoxGame::_measure()
{
    const bool nearer = player.step >= box_cell / 2;
    const int aim = (player.row + nearer * outwards(player.facing).y) * box_columns + player.column + nearer * outwards(player.facing).x;

    if(aim == _aim)
    {
        return;
    }

    _aim = aim;
    unsigned char queue[box_columns * box_rows];
    int head = 0;
    int tail = 0;

    for(unsigned char& cell : _cells)
    {
        cell = cell == wall_cell ? wall_cell : wall_cell - 1;
    }

    const auto reached = [&](int cell, int distance)
    {
        if(_cells[cell] == wall_cell - 1)
        {
            _cells[cell] = distance;
            queue[tail++] = cell;
        }
    };

    reached(aim, 0);

    while(head < tail)
    {
        const int cell = queue[head++];
        const int column = cell % box_columns;

        for(int next : { cell - box_columns, cell + box_columns, cell - (column > 0), cell + (column < box_columns - 1) })
        {
            reached(next, _cells[cell] + 1);
        }
    }
}

bool BoxGame::_free(const Walker& walker, Side side) const
{
    return ! wall(walker.column + outwards(side).x, walker.row + outwards(side).y);
}

// Of the directions held the one pressed last
void BoxGame::_want(const Input& input, const Input& last)
{
    const bool held[] = { input.up, input.right, input.down, input.left };
    const bool before[] = { last.up, last.right, last.down, last.left };

    for(int i = 0; i < 4; ++i)
    {
        if(held[i] && (! before[i] || ! held[int(_wanted)]))
        {
            _wanted = Side(i);
        }
    }
}

// Between two cells: to a gap in the direction wanted, the nearer one first, else along the way
bool BoxGame::_goes_on(const bool (&held)[4])
{
    const Side ahead = player.facing;
    const Side back = opposite(ahead);

    if(! held[int(_wanted)] || _wanted == ahead)
    {
        return held[int(ahead)];
    }

    Walker next = player;
    next.column += outwards(ahead).x;
    next.row += outwards(ahead).y;
    const bool passed = _wanted != back && _free(player, _wanted) && player.step < box_cell / 2;
    const bool gap_ahead = _wanted != back && _free(next, _wanted);

    if(! passed && (gap_ahead || held[int(ahead)]) && _wanted != back)
    {
        return true;
    }

    if(passed || _wanted == back || held[int(back)] || _free(player, _wanted))
    {
        turn_back(player);
        return true;
    }

    return false;
}

// In a cell: in the direction wanted, along a wall there in another one held
bool BoxGame::_sets_out(const bool (&held)[4])
{
    if(! held[int(_wanted)])
    {
        return false;
    }

    if(! _free(player, _wanted))
    {
        for(int i = 0; i < 4; ++i)
        {
            const Side side = Side((int(player.facing) + i) % 4);

            if(held[int(side)] && side != opposite(_wanted) && _free(player, side))
            {
                player.facing = side;
                return true;
            }
        }
    }

    player.facing = _wanted;
    return _free(player, _wanted);
}

void BoxGame::_step_player(const Input& input, const Input& last)
{
    hurt -= hurt > 0;
    strike -= strike > 0;
    _shot_wait -= _shot_wait > 0;

    const bool held[] = { input.up, input.right, input.down, input.left };

    if(! strike)
    {
        const bool goes = player.step ? _goes_on(held) : _sets_out(held);

        // The first pixel comes at once
        const int speed = box_player_speed + ups_of(BoxStat::speed) * box_up_speed;
        _way = goes ? _way + speed : 60 - speed;

        if(_way >= 60)
        {
            _way -= 60;
            go(player);

            if(player.column == box_columns - 1)
            {
                ++rooms;
                _enter();
                _change(BoxState::sliding);
                return;
            }
        }

        _measure();
    }

    if(up_lies && touch(up_column * box_cell, up_row * box_cell, player))
    {
        up_lies = false;
        ++ups[int(up)];
        hearts += up == BoxStat::health;
        _events |= event_box_up;
    }

    if(heart_lies && touch(heart_column * box_cell, heart_row * box_cell, player))
    {
        heart_lies = false;
        hearts += hearts < most_hearts();
        _events |= event_box_heal;
    }

    if(input.staff && ! last.staff && ! strike)
    {
        strike = box_strike_frames;
        _events |= event_box_strike;
    }

    if(input.shoot && ! _shot_wait)
    {
        BoxShot& shot = *std::find_if(std::begin(shots), std::end(shots) - 1, [](const BoxShot& other) { return ! other.flies; });
        shot = { true, player.facing, short(player.x()), short(player.y()) };
        _shot_wait = box_shot_interval - ups_of(BoxStat::rate) * box_up_shot;
        _events |= event_box_shot;
    }

    if(strike)
    {
        const Vec ahead = outwards(player.facing);

        for(Skeleton& skeleton : skeletons)
        {
            // From the figure itself to the tip, as one that touches it is no farther
            if(skeleton.hits && ! skeleton.pushed && (touch(player.x() + ahead.x * box_cell, player.y() + ahead.y * box_cell, skeleton) ||
                                                      touch(player.x() + ahead.x * box_cell / 2, player.y() + ahead.y * box_cell / 2, skeleton)))
            {
                _hit(skeleton, player.facing);
            }
        }

        if(boss.hits && touch(player.x() + ahead.x * box_cell, player.y() + ahead.y * box_cell, boss))
        {
            _hit_boss();
        }
    }

    for(BoxShot& shot : shots)
    {
        if(! shot.flies)
        {
            continue;
        }

        shot.x += outwards(shot.side).x * box_shot_speed;
        shot.y += outwards(shot.side).y * box_shot_speed;
        shot.flies = ! wall((shot.x + box_cell / 2) / box_cell, (shot.y + box_cell / 2) / box_cell);

        for(Skeleton& skeleton : skeletons)
        {
            if(shot.flies && skeleton.hits && touch(shot.x, shot.y, skeleton))
            {
                _hit(skeleton, shot.side);
                shot.flies = false;
            }
        }

        if(shot.flies && boss.hits && touch(shot.x, shot.y, boss))
        {
            _hit_boss();
            shot.flies = false;
        }
    }
}

void BoxGame::_hit(Skeleton& skeleton, Side side)
{
    skeleton.hits = std::max(skeleton.hits - 1 - ups_of(BoxStat::damage), 0);
    skeleton.pushed = box_push_frames;
    skeleton.push = side;
    _events |= skeleton.hits ? event_box_hit : event_box_dies;

    if(! skeletons_left() && ! boss.hits)
    {
        _win();
    }
}

void BoxGame::_hit_boss()
{
    if(boss.shielded)
    {
        return;
    }

    boss.hits = std::max(boss.hits - 1 - ups_of(BoxStat::damage), 0);
    boss.shielded = box_strike_frames;
    _events |= boss.hits ? event_box_hit : event_box_dies;

    if(boss.hits && boss.hits <= box_boss_hits / 2 && ! boss.called)
    {
        // At the far wall, in its two corners
        boss.called = true;

        for(int i = 0; i < box_boss_helpers; ++i)
        {
            skeletons[i] = Skeleton();
            skeletons[i].column = player.column > box_columns / 2 ? 1 : box_columns - 2;
            skeletons[i].row = i ? box_rows - 2 : 1;
            skeletons[i].hits = _hits();
        }
    }

    if(! skeletons_left() && ! boss.hits)
    {
        _win();
    }
}

// The door opens, and by chance a heart lies near the middle
void BoxGame::_win()
{
    _cells[box_door_row * box_columns + box_columns - 1] = 0;
    _events |= event_box_door;
    heart_lies = _random.draw(100) < box_heart_chance;

    do
    {
        heart_column = box_columns / 2 - 2 + 2 * _random.draw(3);
        heart_row = box_rows / 2 - 1 + 2 * _random.draw(2);
    }
    while(up_lies && heart_column == up_column && heart_row == up_row);
}

// Whether another one stands in or walks into the next cell
bool BoxGame::_awaited(const Skeleton& skeleton, Side side) const
{
    const int column = skeleton.column + outwards(side).x;
    const int row = skeleton.row + outwards(side).y;

    return std::any_of(std::begin(skeletons), std::end(skeletons), [&](const Skeleton& other)
    {
        const Vec way = outwards(other.facing);
        const bool stands = other.column == column && other.row == row;
        const bool comes = other.step && other.column + way.x == column && other.row + way.y == row;
        return &other != &skeleton && other.hits && (stands || comes);
    });
}

void BoxGame::_step_skeleton(Skeleton& skeleton)
{
    if(skeleton.pushed)
    {
        --skeleton.pushed;

        if(skeleton.pushed >= box_push_frames - box_push_way)
        {
            if(skeleton.step && skeleton.facing == opposite(skeleton.push))
            {
                turn_back(skeleton);
            }

            if(skeleton.step ? skeleton.facing == skeleton.push : _free(skeleton, skeleton.push))
            {
                skeleton.facing = skeleton.push;
                go(skeleton);
            }
        }
    }
    else if(clock % box_skeleton_pace == 0 && hurt <= box_hurt_frames - box_stun_frames)
    {
        if(! skeleton.step)
        {
            const int here = skeleton.row * box_columns + skeleton.column;

            for(int i = 0; i < 4; ++i)
            {
                const Side side = Side(i);
                const Vec way = outwards(side);

                if(_cells[here + way.y * box_columns + way.x] < _cells[here] && ! _awaited(skeleton, side))
                {
                    skeleton.facing = side;
                    go(skeleton);
                    break;
                }
            }
        }
        else
        {
            go(skeleton);
        }
    }

    if(touch(player.x(), player.y(), skeleton))
    {
        _hurt();
    }
}

void BoxGame::_hurt()
{
    if(! hurt && hearts)
    {
        --hearts;
        hurt = box_hurt_frames;
        _events |= event_box_hurt;
    }
}

// Thrown to where the player stands, straight on until the wall
void BoxGame::_step_bone()
{
    if(! boss.bone_flies)
    {
        boss.bone_wait -= boss.mood == BossMood::walks && boss.bone_wait > 0;

        if(boss.mood == BossMood::walks && ! boss.bone_wait)
        {
            const int x = boss.x + (box_boss_size - box_cell) / 2;
            const int y = boss.y + (box_boss_size - box_cell) / 2;
            const int across = std::abs(player.x() - x);
            const int down = std::abs(player.y() - y);
            // Near enough to the length without a root
            const int length = std::max(std::max(across, down) + std::min(across, down) * 3 / 8, 1);
            boss.bone_x = x * box_bone_unit;
            boss.bone_y = y * box_bone_unit;
            boss.bone_way_x = (player.x() - x) * box_bone_unit * box_bone_speed / 60 / length;
            boss.bone_way_y = (player.y() - y) * box_bone_unit * box_bone_speed / 60 / length;
            boss.bone_flies = true;
            boss.bone_wait = box_bone_interval;
            _events |= event_box_shot;
        }

        return;
    }

    boss.bone_wait -= boss.bone_wait > 0;
    boss.bone_x += boss.bone_way_x;
    boss.bone_y += boss.bone_way_y;
    const int x = boss.bone_x / box_bone_unit;
    const int y = boss.bone_y / box_bone_unit;

    if(wall((x + box_cell / 2) / box_cell, (y + box_cell / 2) / box_cell))
    {
        boss.bone_flies = false;
    }
    else if(touch(x, y, player))
    {
        boss.bone_flies = false;
        _hurt();
    }
}

void BoxGame::_step_boss()
{
    const int left = player.x() + box_cell / 2 - boss.x - box_boss_size / 2;
    const int down = player.y() + box_cell / 2 - boss.y - box_boss_size / 2;
    boss.shielded -= boss.shielded > 0;
    ++boss.clock;

    const auto change = [&](BossMood mood)
    {
        boss.mood = mood;
        boss.clock = 0;
    };

    switch(boss.mood)
    {
    case BossMood::walks:
        if(boss.clock % box_boss_pace == 0 && hurt <= box_hurt_frames - box_stun_frames)
        {
            boss.x += (left > 0) - (left < 0);
            boss.y += (down > 0) - (down < 0);
        }

        if(boss.clock == box_boss_walk_frames)
        {
            boss.charge = std::abs(left) > std::abs(down) ? (left > 0 ? Side::right : Side::left) : down > 0 ? Side::down : Side::up;
            change(BossMood::warns);
        }
        break;

    case BossMood::warns:
        if(boss.clock == box_boss_warn_frames)
        {
            change(BossMood::charges);
        }
        break;

    case BossMood::charges:
        boss.x += outwards(boss.charge).x * box_boss_charge_speed;
        boss.y += outwards(boss.charge).y * box_boss_charge_speed;
        break;

    default:
        if(boss.clock == box_boss_daze_frames)
        {
            change(BossMood::walks);
        }
        break;
    }

    const int x = std::clamp<int>(boss.x, box_cell, (box_columns - 1) * box_cell - box_boss_size);
    const int y = std::clamp<int>(boss.y, box_cell, (box_rows - 1) * box_cell - box_boss_size);

    if(boss.mood == BossMood::charges && (boss.x != x || boss.y != y))
    {
        change(BossMood::dazed);
        _events |= event_box_hit;
    }

    boss.x = x;
    boss.y = y;

    if(touch(player.x(), player.y(), boss))
    {
        _hurt();
    }
}

}
