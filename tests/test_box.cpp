#include "support.h"

// --- The game on the box

static unsigned long long play(BoxGame& box, int frames, const char* keys = "", unsigned seed = 1)
{
    static Input last;
    unsigned long long events = 0;
    for(int i = 0; i < frames; ++i)
    {
        const Input input = pad(keys);
        events |= box.step(input, last, seed);
        last = input;
    }
    return events;
}

static BoxGame started(unsigned seed = 1)
{
    BoxGame box;
    play(box, 1);
    play(box, 1, "s", seed);
    play(box, box_ready_frames);
    CHECK(box.state == BoxState::playing);
    return box;
}

static void clear(BoxGame& box)
{
    for(Skeleton& skeleton : box.skeletons) skeleton.hits = 0;
}

// The first room without its skeletons but one, which stands so many cells ahead of the player on a free way
static bool face_skeleton(BoxGame& box, int ahead)
{
    clear(box);
    for(int row = 1; row < box_rows; row += 2)
    {
        for(int column = 1; column + ahead < box_columns - 1; ++column)
        {
            bool free = true;
            for(int i = 0; i <= ahead; ++i) free = free && ! box.wall(column + i, row);
            if(! free) continue;
            box.player = Walker();
            box.player.column = column;
            box.player.row = row;
            box.skeletons[0] = Skeleton();
            box.skeletons[0].column = column + ahead;
            box.skeletons[0].row = row;
            box.skeletons[0].hits = box_skeleton_hits;
            return true;
        }
    }
    return false;
}

// Kills the last skeleton with the sword
static unsigned long long win(BoxGame& box)
{
    clear(box);
    unsigned long long events = play(box, box_strike_frames);
    CHECK(face_skeleton(box, 1));
    box.skeletons[0].hits = 1;
    events |= play(box, 1);
    events |= play(box, 1, "a");
    CHECK(! box.skeletons_left());
    return events;
}

static bool door_open(const BoxGame& box)
{
    return ! box.wall(box_columns - 1, box_door_row);
}

static void leave(BoxGame& box)
{
    win(box);
    play(box, box_strike_frames);
    box.player = Walker();
    box.player.column = box_columns - 2;
    box.player.row = box_door_row;
    for(int i = 0; i < 2 * box_cell && box.state == BoxState::playing; ++i) play(box, 1, "r");
}

static void test_every_place_of_every_room_can_be_reached()
{
    for(unsigned seed = 1; seed <= 200; ++seed)
    {
        const BoxGame box = started(seed);
        bool seen[box_rows][box_columns] = {};
        int queue[box_rows * box_columns];
        int head = 0;
        int tail = 0;
        queue[tail++] = box_door_row * box_columns + 1;
        seen[box_door_row][1] = true;
        while(head < tail)
        {
            const int cell = queue[head++];
            for(Side side : sides)
            {
                const int column = cell % box_columns + outwards(side).x;
                const int row = cell / box_columns + outwards(side).y;
                if(box.wall(column, row) || seen[row][column]) continue;
                CHECK(column > 0 && column < box_columns - 1 && row > 0 && row < box_rows - 1);
                seen[row][column] = true;
                queue[tail++] = row * box_columns + column;
            }
        }
        for(int row = 0; row < box_rows; ++row)
        {
            for(int column = 0; column < box_columns; ++column) CHECK(seen[row][column] == ! box.wall(column, row));
        }
        CHECK(seen[box_door_row][box_columns - 2]);
    }
}

static void test_a_room_has_no_dead_ends()
{
    const BoxGame box = started();
    for(int row = 1; row < box_rows; row += 2)
    {
        for(int column = 1; column < box_columns; column += 2)
        {
            int exits = 0;
            for(Side side : sides) exits += ! box.wall(column + outwards(side).x, row + outwards(side).y);
            CHECK(exits >= 2);
        }
    }
}

static void test_the_player_stops_at_walls()
{
    BoxGame box = started();
    clear(box);
    play(box, 100, "l");
    CHECK(box.player.x() == box_cell && box.player.y() == box_door_row * box_cell);
    CHECK(box.player.facing == Side::left);
}

static void test_the_player_turns_back_between_two_cells()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 2));
    clear(box);
    const int from = box.player.x();
    play(box, 5, "r");
    const int there = box.player.x();
    CHECK(there > from && there < from + box_cell);
    play(box, 2, "l");
    CHECK(box.player.x() < there && box.player.facing == Side::left);
}

static void test_the_player_stops_as_soon_as_the_button_is_let_go()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 2));
    clear(box);
    for(int i = 0; i < 6; ++i)
    {
        play(box, 2, "r");
        const int there = box.player.x();
        play(box, 20);
        CHECK(box.player.x() == there);
    }
}

// Pressed a little before or after a gap, between two cells
static void test_the_player_turns_into_the_nearest_gap()
{
    int tried = 0;
    for(unsigned seed = 1; seed <= 20; ++seed)
    {
        BoxGame box = started(seed);
        clear(box);
        for(int column = 3; column < box_columns - 3; column += 2)
        {
            if(box.wall(column - 1, 3) || box.wall(column + 1, 3) || box.wall(column, 2)) continue;
            for(int from : { column - 1, column })
            {
                box.player = Walker();
                box.player.column = from;
                box.player.row = 3;
                box.player.step = from == column ? 3 : 5;
                play(box, 8, "u");
                CHECK(box.player.x() == column * box_cell && box.player.y() < 3 * box_cell);
                ++tried;
            }
        }
    }
    CHECK(tried);
}

static BoxGame at_boss(int x = 80, int y = 40);

// In an empty room, with nobody in it
static BoxGame in_the_open()
{
    BoxGame box = at_boss();
    box.boss.hits = 0;
    box.player = Walker();
    box.player.column = 4;
    box.player.row = 7;
    play(box, 1);
    return box;
}

static void test_of_two_directions_the_one_pressed_last_counts()
{
    for(const char* pair : { "ru", "ur" })
    {
        BoxGame box = in_the_open();
        const char first[] = { pair[0], 0 };
        play(box, 12, first);
        play(box, box_cell * 2, pair);
        const int x = box.player.x();
        const int y = box.player.y();
        play(box, 20, pair);
        const bool up = pair[1] == 'u';
        CHECK(up ? box.player.x() == x && box.player.y() < y - box_cell : box.player.y() == y && box.player.x() > x + box_cell);
        CHECK(box.player.facing == (up ? Side::up : Side::right));
        // Let go, the other one counts again
        play(box, 30, first);
        CHECK(box.player.facing == (up ? Side::right : Side::up));
    }
}

static void test_of_two_opposite_directions_the_one_pressed_last_counts()
{
    BoxGame box = in_the_open();
    play(box, 12, "r");
    const int from = box.player.x();
    play(box, 40, "rl");
    CHECK(box.player.x() < from - 2 * box_cell && box.player.facing == Side::left);
}

static void test_the_player_goes_on_along_a_wall_and_turns_at_the_next_gap()
{
    int tried = 0;
    for(unsigned seed = 1; seed <= 30; ++seed)
    {
        BoxGame box = started(seed);
        clear(box);
        box.up_lies = false;
        for(int column = 3; column < box_columns - 4; column += 2)
        {
            if(! box.wall(column, 4) || box.wall(column + 1, 5) || box.wall(column + 2, 4)) continue;
            box.player = Walker();
            box.player.column = column;
            box.player.row = 5;
            play(box, 1);
            play(box, 1, "r");
            for(int i = 0; i < 60 && box.player.y() == 5 * box_cell; ++i) play(box, 1, "ru");
            CHECK(box.player.x() == (column + 2) * box_cell && box.player.facing == Side::up);
            ++tried;
        }
    }
    CHECK(tried);
}

static void test_skeletons_find_the_player()
{
    for(unsigned seed = 1; seed <= 50; ++seed)
    {
        BoxGame box = started(seed);
        CHECK(box.skeletons_left() == box_first_skeletons);
        CHECK(play(box, box_columns * box_rows * box_cell * box_skeleton_pace) & event_box_hurt);
    }
}

static void test_skeletons_reach_a_player_between_two_cells()
{
    for(int step = 1; step < box_cell; ++step)
    {
        for(Side side : { Side::right, Side::left })
        {
            BoxGame box = started();
            CHECK(face_skeleton(box, 4));
            const int column = box.player.column;
            box.player.facing = side;
            box.player.column = side == Side::right ? column : column + 1;
            for(int i = 0; i < 2 * box_cell && box.player.step != step; ++i) play(box, 1, side == Side::right ? "r" : "l");
            CHECK(play(box, 8 * box_cell * box_skeleton_pace) & event_box_hurt);
        }
    }
}

static void test_a_touch_costs_one_heart_and_shields_for_a_while()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 1));
    play(box, 2 * box_cell * box_skeleton_pace);
    CHECK(box.hearts == box_hearts - 1);
    play(box, box_hurt_frames / 2);
    CHECK(box.hearts == box_hearts - 1);
    play(box, box_hurt_frames);
    CHECK(box.hearts == box_hearts - 2);
}

static void test_the_third_touch_ends_it_and_a_button_leads_to_the_title()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 1));
    for(int i = 0; i < 4 * box_hurt_frames && box.state == BoxState::playing; ++i) play(box, 1);
    CHECK(box.state == BoxState::dying && ! box.hearts && ! box.turns());
    // It stands still, then turns with the sound, whatever is pressed, and lies in the end
    CHECK(! (play(box, box_still_frames - 1, "ras") & event_box_over));
    CHECK(play(box, 1) & event_box_over);
    play(box, box_turn_frames);
    CHECK(box.turns() == 1);
    play(box, box_turns * box_turn_frames);
    CHECK(box.state == BoxState::dying && box.turns() == box_turns);
    play(box, box_lie_frames);
    CHECK(box.state == BoxState::over);
    play(box, box_over_frames);
    play(box, 1, "a");
    CHECK(box.state == BoxState::title);
    play(box, 1);
    play(box, 1, "a");
    CHECK(box.state == BoxState::playing && box.hearts == box_hearts && ! box.rooms);
}

static void test_the_sword_hits_ahead_and_pushes_back()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 2));
    box.skeletons[0].column -= 1;
    const int before = box.skeletons[0].x();
    CHECK(play(box, 1, "a") & event_box_hit);
    CHECK(box.skeletons[0].hits == box_skeleton_hits - 1);
    play(box, box_push_frames);
    CHECK(box.skeletons[0].x() > before && box.hearts == box_hearts);
}

static void test_the_sword_does_not_hit_behind()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 1));
    box.player.facing = Side::left;
    CHECK(! (play(box, 1, "a") & event_box_hit));
}

static void test_a_shot_flies_until_it_hits()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 4));
    CHECK(play(box, 1, "b") & event_box_shot);
    CHECK(play(box, 4 * box_cell / box_shot_speed) & event_box_hit);
    CHECK(! box.shots_left() && box.skeletons[0].hits == box_skeleton_hits - 1);
}

static void test_no_shot_vanishes_as_the_next_one_comes()
{
    BoxGame box = at_boss(8, 80);
    box.boss.mood = BossMood::dazed;
    box.boss.clock = -1000;
    box.ups[int(BoxStat::rate)] = box_most_ups;
    int shot = 0;
    int ended = 0;
    int before = 0;
    for(int i = 0; i < 300; ++i)
    {
        const bool fires = play(box, 1, "b") & event_box_shot;
        shot += fires;
        ended += before + fires - box.shots_left();
        before = box.shots_left();
        for(const BoxShot& other : box.shots) CHECK(! other.flies || other.x < (box_columns - 1) * box_cell);
        CHECK(shot < 4 || before >= 2);
    }
    CHECK(shot > 10 && ended == shot - before);
}

static void test_a_shot_ends_at_a_wall()
{
    BoxGame box = started();
    clear(box);
    play(box, 1, "l");
    play(box, box_columns * box_cell / box_shot_speed, "b");
    CHECK(! box.shots_left());
}

// Pressed again and again, and the events of a kind counted
static int count(BoxGame& box, const char* keys, unsigned long long event)
{
    int events = 0;
    for(int i = 0; i < 4 * box_shot_interval; ++i) events += (play(box, 1, i % 2 ? "" : keys) & event) != 0;
    return events;
}

static void test_a_held_button_strikes_once_but_shoots_on()
{
    BoxGame box = started();
    clear(box);
    CHECK(play(box, 1, "a") & event_box_strike);
    CHECK(! (play(box, 3 * box_strike_frames, "a") & event_box_strike));
    play(box, 1);
    CHECK(play(box, 1, "a") & event_box_strike);
    CHECK(play(box, 1, "b") & event_box_shot);
    CHECK(play(box, box_shot_interval, "b") & event_box_shot);
}

static void test_the_sword_strikes_again_as_soon_as_a_strike_is_over()
{
    BoxGame box = started();
    clear(box);
    play(box, 1, "a");
    play(box, box_strike_frames - 1);
    CHECK(play(box, 1, "a") & event_box_strike);
}

static void test_a_room_begins_with_a_pause()
{
    BoxGame box = started();
    leave(box);
    play(box, box_slide_frames);
    const BoxGame before = box;
    CHECK(! play(box, box_ready_frames - 1, "rab"));
    CHECK(box.player.x() == before.player.x() && box.skeletons[0].x() == before.skeletons[0].x() && box.skeletons[0].y() == before.skeletons[0].y());
    play(box, 5, "r");
    CHECK(! box.ready && (box.player.x() > before.player.x() || box.wall(2, box_door_row)));
    CHECK(box.skeletons[0].x() != before.skeletons[0].x() || box.skeletons[0].y() != before.skeletons[0].y());
}

static void test_a_push_moves_a_skeleton_by_its_way()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 4));
    box.skeletons[0].column -= 3;
    const int before = box.skeletons[0].x();
    play(box, 1, "a");
    play(box, box_push_frames);
    CHECK(box.skeletons[0].x() > before && box.skeletons[0].x() <= before + box_push_way);
}

static void test_the_player_gets_away_after_a_touch()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 5));
    box.skeletons[0].column -= 5;
    CHECK(play(box, 1) & event_box_hurt);
    play(box, box_stun_frames - 1, "r");
    CHECK(box.player.x() - box.skeletons[0].x() > box_cell);
    CHECK(box.hearts == box_hearts - 1 && box.hurt);
}

static void test_a_dying_skeleton_sounds_different()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 1));
    unsigned long long events = play(box, 1, "a");
    CHECK((events & event_box_hit) && ! (events & event_box_dies));
    CHECK(win(box) & event_box_dies);
}

static void test_the_sword_strikes_more_often_than_the_shot_fires()
{
    BoxGame box = started();
    clear(box);
    CHECK(count(box, "b", event_box_shot) == 4);
    CHECK(count(box, "a", event_box_strike) >= 8);
}

static void test_the_door_opens_once_no_skeleton_lives()
{
    BoxGame box = started();
    CHECK(! door_open(box));
    CHECK(win(box) & event_box_door);
    CHECK(door_open(box));
}

static void test_the_next_room_begins_with_its_door_shut()
{
    BoxGame box = started();
    leave(box);
    CHECK(box.state == BoxState::sliding && box.rooms == 1);
    play(box, box_slide_frames + box_ready_frames);
    CHECK(box.state == BoxState::playing && ! door_open(box) && box.skeletons_left());
    CHECK(box.player.x() == box_cell && box.hearts == box_hearts);
}

static void test_the_rooms_go_on_and_fill_up()
{
    BoxGame box = started();
    for(int room = 1; room < box_boss_room; ++room)
    {
        CHECK(box.state == BoxState::playing && box.rooms == room - 1 && ! box.boss.hits);
        CHECK(box.skeletons_left() == box_first_skeletons + (room - 1) / box_rooms_per_skeleton);
        const bool more = room > 1 && (room - 1) % box_rooms_per_skeleton == 0;
        CHECK(box.up_lies == more);
        CHECK(! more || (! box.wall(box.up_column, box.up_row) && box.up_column + box.up_row > 2));
        leave(box);
        play(box, box_slide_frames + box_ready_frames);
    }
    CHECK(box.rooms == box_boss_room - 1 && ! box.skeletons_left() && ! box.up_lies && box.boss.hits == box_boss_hits);
}

// In the room of the boss, which stands with its corner there
static BoxGame at_boss(int x, int y)
{
    BoxGame box = started();
    box.rooms = box_boss_room - 2;
    leave(box);
    play(box, box_slide_frames + box_ready_frames);
    CHECK(box.boss.hits);
    box.boss = BoxBoss();
    box.boss.hits = box_boss_hits;
    box.boss.x = x;
    box.boss.y = y;
    return box;
}

static void test_the_boss_room_has_no_walls_inside_and_stays_shut()
{
    const BoxGame box = at_boss();
    for(int row = 1; row < box_rows - 1; ++row)
    {
        for(int column = 1; column < box_columns - 1; ++column) CHECK(! box.wall(column, row));
    }
    CHECK(! door_open(box));
}

static void test_the_boss_walks_to_the_player_and_costs_a_heart()
{
    BoxGame box = at_boss();
    unsigned long long events = 0;
    for(int i = 0; i < box_boss_walk_frames - 1; ++i) events |= play(box, 1);
    CHECK(box.boss.x < 80 && box.boss.mood == BossMood::walks);
    for(int i = 0; i < 1000 && box.hearts == box_hearts; ++i) events |= play(box, 1);
    CHECK(box.hearts == box_hearts - 1 && (events & event_box_hurt));
}

static void test_the_boss_warns_charges_to_the_wall_and_is_dazed()
{
    for(Side side : sides)
    {
        BoxGame box = at_boss(48, 40);
        box.player.column = 7 + 6 * outwards(side).x;
        box.player.row = 6 + 5 * outwards(side).y;
        box.boss.clock = box_boss_walk_frames - 1;
        play(box, 1);
        const int from_x = box.boss.x;
        const int from_y = box.boss.y;
        // It charges to where the player stood as the warning began
        box.player.column = 7 - 6 * outwards(side).x;
        box.player.row = 6 - 5 * outwards(side).y;
        play(box, box_boss_warn_frames - 1);
        CHECK(box.boss.mood == BossMood::warns && box.boss.x == from_x && box.boss.y == from_y);
        play(box, 1);
        CHECK(box.boss.mood == BossMood::charges && box.boss.charge == side);
        for(int i = 0; i < 200 && box.boss.mood == BossMood::charges; ++i) play(box, 1);
        CHECK(box.boss.mood == BossMood::dazed);
        const int x = box.boss.x;
        const int y = box.boss.y;
        CHECK(x == (side == Side::left ? box_cell : side == Side::right ? (box_columns - 1) * box_cell - box_boss_size : from_x));
        CHECK(y == (side == Side::up ? box_cell : side == Side::down ? (box_rows - 1) * box_cell - box_boss_size : from_y));
        play(box, box_boss_daze_frames - 1);
        CHECK(box.boss.x == x && box.boss.y == y);
        play(box, 1);
        CHECK(box.boss.mood == BossMood::walks);
    }
}

static void test_the_boss_throws_one_slow_bone_at_a_time_at_the_player()
{
    BoxGame box = at_boss(80, 80);
    int thrown = 0;
    bool flew = false;
    for(int i = 0; i < box_boss_walk_frames - 1 && box.hearts == box_hearts; ++i)
    {
        thrown += ! flew && box.boss.bone_flies;
        flew = box.boss.bone_flies;
        play(box, 1);
    }
    CHECK(thrown == 1);
    // Whoever stays is hit, and it is slower than the player
    for(int i = 0; i < 400 && box.hearts == box_hearts && box.boss.bone_flies; ++i) play(box, 1);
    CHECK(box.hearts == box_hearts - 1 && ! box.boss.bone_flies);
    CHECK(box_bone_speed < box_player_speed);
}

static void test_a_bone_flies_past_a_player_who_moves_and_ends_at_the_wall()
{
    BoxGame box = at_boss(80, 36);
    for(int i = 0; i < box_bone_interval && ! box.boss.bone_flies; ++i) play(box, 1);
    CHECK(box.boss.bone_flies);
    box.boss.mood = BossMood::dazed;
    box.boss.clock = -1000;
    play(box, 30, "d");
    for(int i = 0; i < 400 && box.boss.bone_flies; ++i) play(box, 1);
    CHECK(! box.boss.bone_flies && box.hearts == box_hearts);
}

static void test_no_bone_is_thrown_but_while_the_boss_walks()
{
    BoxGame box = at_boss();
    box.boss.mood = BossMood::dazed;
    box.boss.clock = -1000;
    for(int i = 0; i < 2 * box_bone_interval; ++i)
    {
        play(box, 1);
        CHECK(! box.boss.bone_flies);
    }
}

static void test_a_strike_and_a_shot_hit_the_boss_once_each()
{
    BoxGame box = at_boss(18, 36);
    CHECK(play(box, 1, "a") & event_box_hit);
    play(box, box_strike_frames);
    CHECK(box.boss.hits == box_boss_hits - 1);
    box = at_boss(64, 36);
    play(box, 1, "b");
    play(box, 40);
    CHECK(box.boss.hits == box_boss_hits - 1 && ! box.shots_left());
}

static void test_the_boss_calls_two_skeletons_once_at_half_its_hits()
{
    BoxGame box = at_boss(18, 36);
    box.boss.hits = box_boss_hits / 2 + 1;
    play(box, 1, "a");
    CHECK(box.skeletons_left() == box_boss_helpers);
    for(const Skeleton& skeleton : box.skeletons) CHECK(! skeleton.hits || std::abs(skeleton.column - box.player.column) > 6);
    clear(box);
    play(box, box_strike_frames);
    box.boss.x = 18;
    box.boss.y = 36;
    play(box, 1, "a");
    CHECK(box.boss.hits < box_boss_hits / 2 && ! box.skeletons_left() && ! door_open(box));
}

static void test_the_door_opens_once_boss_and_helpers_are_dead()
{
    BoxGame box = at_boss(18, 36);
    box.boss.hits = 1;
    box.boss.called = true;
    box.skeletons[0].hits = 1;
    box.skeletons[0].column = 12;
    box.skeletons[0].row = 1;
    CHECK(play(box, 1, "a") & event_box_dies);
    CHECK(! box.boss.hits && ! door_open(box));
    box.skeletons[0].hits = 0;
    box = at_boss(18, 36);
    box.boss.hits = 1;
    CHECK(play(box, 1, "a") & event_box_door);
    CHECK(door_open(box));
}

static void test_the_last_room_plays_by_itself_and_leads_to_the_title()
{
    BoxGame box = at_boss();
    box.boss.hits = 0;
    box.boss.called = true;
    leave(box);
    box.hurt = box_hurt_frames;
    CHECK(play(box, box_slide_frames) & event_box_won);
    CHECK(box.state == BoxState::won && box.rooms == box_boss_room && ! box.hurt);
    int frames = 0;
    while(box.state == BoxState::won && ++frames < 1000) play(box, 1, frames % 2 ? "las" : "");
    CHECK(box.state == BoxState::met);
    CHECK(box.player.column == box_meeting_column && box.player.row == box_meeting_row && box.player.facing == Side::right);
    play(box, 10);
    play(box, 1, "a");
    CHECK(box.state == BoxState::met);
    play(box, box_over_frames);
    play(box, 1, "a");
    CHECK(box.state == BoxState::title);
}

static void test_the_debug_menu_leads_to_the_boss_and_kills_all()
{
    BoxGame box = started();
    box.debug = true;
    for(const char* keys : { "s", "", "u", "", "a", "" }) play(box, 1, keys);
    CHECK(box.state == BoxState::debug && box.choice == box_to_boss);
    play(box, 1, "a");
    CHECK(box.state == BoxState::playing && box.rooms == box_boss_room - 1 && box.boss.hits == box_boss_hits);
    play(box, box_ready_frames);
    for(const char* keys : { "", "s", "", "u", "", "a", "", "d", "" }) play(box, 1, keys);
    CHECK(box.choice == box_kill_all);
    CHECK(play(box, 1, "a") & event_box_door);
    CHECK(box.state == BoxState::playing && ! box.boss.hits && door_open(box));
    for(const char* keys : { "", "s", "", "u", "", "a", "", "b" }) play(box, 1, keys);
    CHECK(box.state == BoxState::menu && box.choice == box_debug);
}

static void test_game_over_waits_for_a_button_as_long_as_it_takes()
{
    BoxGame box = started();
    box.hearts = 0;
    play(box, 40000);
    CHECK(box.state == BoxState::over);
    play(box, 1, "a");
    CHECK(box.state == BoxState::title);
}

static void test_the_menu_has_no_debug_without_the_flag()
{
    BoxGame box = started();
    for(const char* keys : { "s", "", "u" }) play(box, 1, keys);
    CHECK(box.choice == box_quit);
    for(const char* keys : { "", "d" }) play(box, 1, keys);
    CHECK(box.choice == box_resume);
}

static void test_no_skeleton_begins_next_to_the_player()
{
    for(unsigned seed = 1; seed <= 200; ++seed)
    {
        const BoxGame box = started(seed);
        for(const Skeleton& skeleton : box.skeletons)
        {
            CHECK(! skeleton.hits || std::abs(skeleton.column - 1) + std::abs(skeleton.row - box_door_row) > 1);
        }
    }
}

// The same steps in two games, one of them with so many ups of a stat
static BoxGame with_ups(BoxStat stat, int ups)
{
    BoxGame box = started();
    clear(box);
    box.ups[int(stat)] = ups;
    return box;
}

static void test_every_kind_of_up_can_lie()
{
    int kinds = 0;
    for(unsigned seed = 1; seed <= 60; ++seed)
    {
        BoxGame box = started(seed);
        box.rooms = box_rooms_per_skeleton - 1;
        leave(box);
        CHECK(box.up_lies);
        kinds |= 1 << int(box.up);
    }
    CHECK(kinds == (1 << box_stats) - 1);
}

static void test_walking_onto_an_up_takes_it_once()
{
    BoxGame box = started();
    clear(box);
    box.hearts = 1;
    box.up_lies = true;
    box.up = BoxStat::health;
    box.up_column = box.player.column;
    box.up_row = box.player.row;
    CHECK(play(box, 1) & event_box_up);
    CHECK(! box.up_lies && box.ups_of(BoxStat::health) == 1 && box.most_hearts() == box_hearts + 1 && box.hearts == 2);
    CHECK(! (play(box, 10) & event_box_up));
}

static void test_every_other_room_won_leaves_a_heart_in_its_middle()
{
    constexpr int rooms = 400;
    BoxGame box = started();
    int hearts = 0;
    for(int i = 0; i < rooms; ++i)
    {
        CHECK(! box.heart_lies);
        box.rooms = 3 * (i % 3);
        win(box);
        if(box.heart_lies)
        {
            ++hearts;
            CHECK(! box.wall(box.heart_column, box.heart_row));
            CHECK(std::abs(box.heart_column - box_columns / 2) <= 2 && std::abs(box.heart_row - box_rows / 2) <= 2);
            CHECK(! box.up_lies || box.up_column != box.heart_column || box.up_row != box.heart_row);
        }
        leave(box);
        play(box, box_slide_frames + box_ready_frames);
        box.hearts = box_hearts;
    }
    CHECK(std::abs(hearts * 100 / rooms - box_heart_chance) < 10);
}

static void test_a_heart_is_always_taken_and_fills_at_most_all()
{
    BoxGame box = started();
    clear(box);
    box.up_lies = false;
    box.heart_column = box.player.column;
    box.heart_row = box.player.row;
    for(int hearts : { 1, box_hearts })
    {
        box.hearts = hearts;
        box.heart_lies = true;
        CHECK(play(box, 5) & event_box_heal);
        CHECK(! box.heart_lies && box.hearts == (hearts == 1 ? 2 : box_hearts));
    }
}

static void test_no_up_lies_once_all_are_found()
{
    BoxGame box = started();
    for(signed char& ups : box.ups) ups = box_most_ups;
    for(int i = 0; i < 100; ++i)
    {
        box.up_lies = false;
        box.ups[int(BoxStat::speed)] = box_most_ups - 1;
        box.rooms = box_rooms_per_skeleton - 1;
        leave(box);
        play(box, box_slide_frames + box_ready_frames);
        box.hearts = box_hearts;
        CHECK(box.up_lies && box.up == BoxStat::speed);
    }
    box.ups[int(BoxStat::speed)] = box_most_ups;
    for(int i = 0; i < 100; ++i)
    {
        box.rooms = box_rooms_per_skeleton - 1;
        leave(box);
        play(box, box_slide_frames + box_ready_frames);
        box.hearts = box_hearts;
        CHECK(! box.up_lies);
    }
}

static void test_damage_kills_with_fewer_hits()
{
    BoxGame box = started();
    CHECK(face_skeleton(box, 1));
    box.ups[int(BoxStat::damage)] = box_most_ups;
    play(box, 1, "a");
    CHECK(! box.skeletons_left() && door_open(box));
}

static void test_rate_shoots_more_often_and_leaves_the_sword()
{
    BoxGame slow = with_ups(BoxStat::rate, 0);
    BoxGame fast = with_ups(BoxStat::rate, box_most_ups);
    CHECK(count(fast, "b", event_box_shot) > count(slow, "b", event_box_shot));
    CHECK(count(fast, "a", event_box_strike) == count(slow, "a", event_box_strike));
}

static void test_speed_goes_farther_in_the_same_time()
{
    int before = 0;
    for(int ups = 0; ups <= box_most_ups; ++ups)
    {
        BoxGame box = started();
        CHECK(face_skeleton(box, 4));
        clear(box);
        box.ups[int(BoxStat::speed)] = ups;
        const int from = box.player.x();
        play(box, 30, "r");
        CHECK(box.player.x() - from > before);
        before = box.player.x() - from;
    }
    CHECK(box_player_speed + box_most_ups * box_up_speed <= 60);
}

static void test_a_new_game_begins_without_ups()
{
    BoxGame box = with_ups(BoxStat::rate, 3);
    box.hearts = 0;
    for(int i = 0; i < 1000 && box.state != BoxState::over; ++i) play(box, 1);
    CHECK(box.state == BoxState::over);
    play(box, box_over_frames);
    for(const char* keys : { "a", "", "a" }) play(box, 1, keys);
    CHECK(box.state == BoxState::playing && ! box.ups_of(BoxStat::rate) && box.hearts == box_hearts);
}

static void test_the_menu_holds_the_game_and_goes_on_or_leaves()
{
    BoxGame box = started();
    play(box, 1, "s");
    CHECK(box.state == BoxState::menu && box.choice == box_resume);
    const int before = box.skeletons[0].x() + box.skeletons[0].y();
    play(box, 100);
    CHECK(box.skeletons[0].x() + box.skeletons[0].y() == before);
    play(box, 1, "a");
    CHECK(box.state == BoxState::playing);
    play(box, 1, "s");
    play(box, 1, "d");
    play(box, 1, "a");
    CHECK(box.state == BoxState::left);
}

// --- The box in the run

static Game& with_box()
{
    static Game game;
    game = Game();
    run(game, 1, "s");
    game.world = arena();
    game.world.lay_down({ PickupKind::item, Item::game_box });
    for(const Pickup& pickup : game.world.floor.rooms[0].loot)
    {
        if(pickup.kind == PickupKind::item) game.world.player.position = pickup.position;
    }
    run(game, 2);
    CHECK(game.world.items & bit(Item::game_box));
    return game;
}

static void test_the_box_improves_everything_like_the_magic_kit()
{
    const Stats box = stats_of(bit(Item::game_box));
    const Stats kit = stats_of(bit(Item::box));
    CHECK(box.speed == kit.speed && box.damage == kit.damage && box.fire_interval == kit.fire_interval);
    CHECK(box.range == kit.range && box.half_hearts == kit.half_hearts && kit.speed > base.speed);
}

static void test_the_box_opens_once_after_its_text_and_leads_back()
{
    Game& game = with_box();
    run(game, found_frames - 5);
    CHECK(game.screen == Screen::playing);
    run(game, 10);
    CHECK(game.screen == Screen::box);
    const Vec before = game.world.player.position;
    // No button counts before its picture shows
    run(game, box_dissolve_frames + box_open_frames - 20, "s");
    CHECK(game.screen == Screen::box && game.box.state == BoxState::title);
    run(game, 40);
    for(const char* keys : { "s", "", "s", "", "d", "", "a" }) run(game, 1, keys);
    CHECK(game.screen == Screen::playing);
    CHECK(game.world.player.position.x == before.x && game.world.player.position.y == before.y);
    run(game, 2 * found_frames);
    CHECK(game.screen == Screen::playing);
}

static void test_the_box_waits_for_a_fight_and_a_fade()
{
    Game& game = with_box();
    World& world = game.world;
    put_zombie(world, at(280, 150)).hit_points = 100000;
    for(int i = 0; i < found_frames + 60; ++i)
    {
        world.player.half_hearts = 6;
        run(game, 1);
    }
    CHECK(game.screen == Screen::playing);
    world.enemies[0] = Enemy();
    world.reset_room();
    CHECK(world.fade());
    run(game, 2);
    CHECK(game.screen == Screen::playing);
    run(game, 3 * fade_frames);
    CHECK(game.screen == Screen::box);
}

static void test_the_box_opens_before_the_fight_of_a_room_begins()
{
    Game& game = with_box();
    game.world.wave_left = 3;
    game.world.waiting = true;
    CHECK(game.world.combat());
    run(game, found_frames + 10);
    CHECK(game.screen == Screen::box);
}

static void test_the_pause_opens_the_box_again_and_again()
{
    Game& game = with_box();
    game.world.box_waits = false;
    for(int i = 0; i < 2; ++i)
    {
        for(const char* keys : { "", "s", "" }) run(game, 1, keys);
        CHECK(game.screen == Screen::paused && game.choice == choice_box);
        run(game, 1, "a");
        CHECK(game.screen == Screen::box && game.box.state == BoxState::title && game.box_dissolved() == 0);
        // The picture before goes first, then the device comes
        run(game, box_dissolve_frames - 1);
        CHECK(game.box_dissolved() == box_dissolve_frames - 1 && game.box_shown < 0);
        run(game, 1);
        CHECK(! game.box_shown);
        run(game, box_open_frames + 20);
        for(const char* keys : { "s", "", "s", "", "d", "", "a" }) run(game, 1, keys);
        CHECK(game.screen == Screen::playing);
    }
    // Out of the pause it does not open once more by itself
    game.world.box_waits = true;
    for(const char* keys : { "", "s", "", "a" }) run(game, 1, keys);
    CHECK(game.screen == Screen::box && ! game.world.box_waits);
}

static void test_the_pause_keeps_the_box_after_a_death_and_a_restart()
{
    Game& game = with_box();
    game.world.box_waits = false;
    game.world.player.half_hearts = 0;
    game.world.player.dead = 1;
    for(int i = 0; i < 1000 && game.world.items; ++i) run(game, 1);
    CHECK(! game.world.items && ! game.world.player.dead && game.screen == Screen::playing);
    for(const char* keys : { "", "s", "" }) run(game, 1, keys);
    CHECK(game.screen == Screen::paused && game.choice == choice_box);
    game.choice = choice_yes;
    for(const char* keys : { "a", "", "s", "", "a" }) run(game, 1, keys);
    CHECK(game.screen == Screen::box && ! game.world.items);
}

static void test_the_pause_offers_no_box_without_the_item()
{
    Game& game = with_box();
    game.world.items = 0;
    game.box_found = false;
    game.world.box_waits = false;
    for(const char* keys : { "", "s", "" }) run(game, 1, keys);
    CHECK(game.choice == choice_reset);
    run(game, 1, "u");
    CHECK(game.choice == choice_debug);
    for(const char* keys : { "", "d" }) run(game, 1, keys);
    CHECK(game.choice == choice_reset);
}

static void test_the_box_offers_debug_as_the_pause_does()
{
    for(bool debug : { false, true })
    {
        Game& game = with_box();
        game.debug_menu = debug;
        run(game, found_frames + 10);
        CHECK(game.screen == Screen::box && game.box.debug == debug);
    }
}

static void test_a_new_run_owes_no_box()
{
    Game& game = with_box();
    CHECK(game.world.box_waits);
    game.world.start(1);
    CHECK(! game.world.box_waits);
}

int main()
{
    test_every_place_of_every_room_can_be_reached();
    test_a_room_has_no_dead_ends();
    test_the_player_stops_at_walls();
    test_the_player_turns_back_between_two_cells();
    test_the_player_stops_as_soon_as_the_button_is_let_go();
    test_the_player_turns_into_the_nearest_gap();
    test_of_two_directions_the_one_pressed_last_counts();
    test_of_two_opposite_directions_the_one_pressed_last_counts();
    test_the_player_goes_on_along_a_wall_and_turns_at_the_next_gap();
    test_skeletons_find_the_player();
    test_skeletons_reach_a_player_between_two_cells();
    test_a_touch_costs_one_heart_and_shields_for_a_while();
    test_the_third_touch_ends_it_and_a_button_leads_to_the_title();
    test_the_sword_hits_ahead_and_pushes_back();
    test_the_sword_does_not_hit_behind();
    test_a_shot_flies_until_it_hits();
    test_no_shot_vanishes_as_the_next_one_comes();
    test_a_shot_ends_at_a_wall();
    test_the_sword_strikes_more_often_than_the_shot_fires();
    test_the_door_opens_once_no_skeleton_lives();
    test_the_next_room_begins_with_its_door_shut();
    test_the_rooms_go_on_and_fill_up();
    test_no_skeleton_begins_next_to_the_player();
    test_every_kind_of_up_can_lie();
    test_the_boss_room_has_no_walls_inside_and_stays_shut();
    test_the_boss_walks_to_the_player_and_costs_a_heart();
    test_the_boss_warns_charges_to_the_wall_and_is_dazed();
    test_the_boss_throws_one_slow_bone_at_a_time_at_the_player();
    test_a_bone_flies_past_a_player_who_moves_and_ends_at_the_wall();
    test_no_bone_is_thrown_but_while_the_boss_walks();
    test_a_strike_and_a_shot_hit_the_boss_once_each();
    test_the_boss_calls_two_skeletons_once_at_half_its_hits();
    test_the_door_opens_once_boss_and_helpers_are_dead();
    test_the_last_room_plays_by_itself_and_leads_to_the_title();
    test_the_debug_menu_leads_to_the_boss_and_kills_all();
    test_the_menu_has_no_debug_without_the_flag();
    test_game_over_waits_for_a_button_as_long_as_it_takes();
    test_walking_onto_an_up_takes_it_once();
    test_every_other_room_won_leaves_a_heart_in_its_middle();
    test_a_heart_is_always_taken_and_fills_at_most_all();
    test_no_up_lies_once_all_are_found();
    test_damage_kills_with_fewer_hits();
    test_rate_shoots_more_often_and_leaves_the_sword();
    test_a_held_button_strikes_once_but_shoots_on();
    test_the_sword_strikes_again_as_soon_as_a_strike_is_over();
    test_a_room_begins_with_a_pause();
    test_a_push_moves_a_skeleton_by_its_way();
    test_the_player_gets_away_after_a_touch();
    test_a_dying_skeleton_sounds_different();
    test_speed_goes_farther_in_the_same_time();
    test_a_new_game_begins_without_ups();
    test_the_menu_holds_the_game_and_goes_on_or_leaves();
    test_the_box_improves_everything_like_the_magic_kit();
    test_the_box_opens_once_after_its_text_and_leads_back();
    test_the_box_waits_for_a_fight_and_a_fade();
    test_the_box_opens_before_the_fight_of_a_room_begins();
    test_the_pause_opens_the_box_again_and_again();
    test_the_pause_keeps_the_box_after_a_death_and_a_restart();
    test_the_pause_offers_no_box_without_the_item();
    test_the_box_offers_debug_as_the_pause_does();
    test_a_new_run_owes_no_box();
    return report();
}
