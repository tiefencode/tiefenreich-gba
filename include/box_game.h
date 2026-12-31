#pragma once

#include "floor.h"
#include "input.h"

// The small game on the enchanted game box. Lengths are pixels of its picture, times are frames at 60 fps.

namespace game
{

constexpr int box_cell = 8;
constexpr int box_columns = 15;                    // of a room with its walls, odd as the maze needs it
constexpr int box_rows = 13;
constexpr int box_door_row = 5;
constexpr int box_hearts = 3;                      // as a game begins
constexpr int box_first_skeletons = 2;
constexpr int box_most_skeletons = 8;
constexpr int box_rooms_per_skeleton = 3;          // until one more waits in each, and an up lies in the first of them
constexpr int box_boss_room = 22;                  // the one after it is the last
constexpr int box_skeleton_hits = 3;               // in the first rooms
constexpr int box_rooms_per_hit = 15;              // until each bears one more
constexpr int box_skeleton_distance = 6;           // in cells of its way to the player as a room begins, also of an up
constexpr int box_player_speed = 38;               // in pixels per second, at most 60
constexpr int box_skeleton_pace = 2;               // frames per pixel
constexpr int box_strike_frames = 8;
constexpr int box_shot_interval = 60;
constexpr int box_shot_speed = 2;
constexpr int box_most_shots = 3;                  // in flight at the fastest rate, as a room is no wider
constexpr int box_push_frames = 8;                 // without another hit, as long as a strike lasts
constexpr int box_push_way = 4;                    // a pixel in each of the first frames
constexpr int box_hurt_frames = 120;               // without another hit
constexpr int box_stun_frames = 20;                // of them the skeletons stand still, so the player gets away
constexpr int box_ready_frames = 120;              // nothing moves as a room begins
constexpr int box_slide_frames = 40;               // from one room to the next
constexpr int box_still_frames = 30;               // of the dead player before it turns
constexpr int box_turn_frames = 8;                 // of a quarter turn
constexpr int box_turns = 13;                      // quarters, so it lies in the end
constexpr int box_lie_frames = 50;
constexpr int box_heart_chance = 50;               // in percent, of a heart as a room is won
constexpr int box_boss_hits = 20;
constexpr int box_boss_size = 16;
constexpr int box_boss_pace = 5;                   // frames per pixel while it walks
constexpr int box_boss_walk_frames = 180;
constexpr int box_boss_warn_frames = 60;           // it stands and blinks before it charges
constexpr int box_boss_charge_speed = 1;
constexpr int box_boss_daze_frames = 90;           // at the wall
constexpr int box_bone_interval = 120;             // while it walks, one bone at a time
constexpr int box_bone_speed = 30;                 // in pixels per second
constexpr int box_boss_helpers = 2;                // called once, at half its hits
constexpr int box_meeting_column = 6;              // where the player walks to in the last room
constexpr int box_meeting_row = 9;
constexpr int box_stats = 4;
constexpr int box_most_ups = 5;                    // of each stat
constexpr int box_up_speed = 4;                    // what one up brings
constexpr int box_up_shot = 8;
constexpr int box_over_frames = 60;                // before a button leads back to the title

// Beside those of game::Event
enum BoxEvent : unsigned long long
{
    event_box_on = 1ull << 39,
    event_box_strike = 1ull << 40,
    event_box_shot = 1ull << 41,
    event_box_hit = 1ull << 42,
    event_box_hurt = 1ull << 43,
    event_box_door = 1ull << 44,
    event_box_over = 1ull << 45,
    event_box_menu = 1ull << 46,
    event_box_up = 1ull << 47,
    event_box_heal = 1ull << 48,
    event_box_dies = 1ull << 49,
    event_box_won = 1ull << 50
};

enum class BoxState : unsigned char { title, playing, sliding, menu, debug, dying, over, won, met, left };
enum BoxChoice { box_resume, box_quit, box_debug, box_to_boss = 0, box_kill_all, box_back };

enum class BoxStat : unsigned char { damage, rate, speed, health };

// Walks from cell to cell
struct Walker
{
    signed char column = 0;
    signed char row = 0;
    signed char step = 0;                          // pixels on the way to the next cell
    Side facing = Side::right;

    [[nodiscard]] int x() const { return column * box_cell + outwards(facing).x * step; }
    [[nodiscard]] int y() const { return row * box_cell + outwards(facing).y * step; }
};

struct BoxShot
{
    bool flies = false;
    Side side = Side::right;
    short x = 0;
    short y = 0;
};

struct Skeleton : Walker
{
    signed char hits = 0;                          // it still bears, 0 for none
    signed char pushed = 0;                        // frames left
    Side push = Side::right;
};

enum class BossMood : unsigned char { walks, warns, charges, dazed };

constexpr int box_bone_unit = 256;

// The big skeleton. It goes pixel by pixel, as its room has no walls inside
struct BoxBoss
{
    signed char hits = 0;                          // it still bears, 0 for none
    signed char shielded = 0;                      // frames left after a hit
    bool called = false;
    BossMood mood = BossMood::walks;
    Side charge = Side::left;
    short x = 0;                                   // its upper left corner
    short y = 0;
    short clock = 0;                               // frames in this mood
    short bone_wait = box_bone_interval / 2;       // frames left
    bool bone_flies = false;
    short bone_x = 0;                              // in 1/box_bone_unit px, as its way
    short bone_y = 0;
    short bone_way_x = 0;                          // per frame
    short bone_way_y = 0;
};

class BoxGame
{
public:
    // Returns the sounds of the frame
    unsigned long long step(const Input& input, const Input& last, unsigned seed);

    [[nodiscard]] bool wall(int column, int row) const { return _cells[row * box_columns + column] == wall_cell; }
    [[nodiscard]] int skeletons_left() const;
    [[nodiscard]] int shots_left() const;
    [[nodiscard]] int ups_of(BoxStat stat) const { return ups[int(stat)]; }
    [[nodiscard]] int most_hearts() const { return box_hearts + ups_of(BoxStat::health); }
    [[nodiscard]] int turns() const;               // quarters the dead player has made

    BoxState state = BoxState::title;
    bool debug = false;                            // whether the menu offers it
    signed char choice = 0;                        // in the menu and in the debug menu, a BoxChoice
    signed char hearts = 0;
    signed char ups[box_stats] = {};               // found in this game, by BoxStat
    bool up_lies = false;                          // in this room
    BoxStat up = BoxStat::damage;
    signed char up_column = 0;
    signed char up_row = 0;
    bool heart_lies = false;                       // in the middle of the room won
    signed char heart_column = 0;
    signed char heart_row = 0;
    short rooms = 0;                               // done
    Walker player;
    short ready = 0;                               // frames left before the room begins
    short hurt = 0;                                // frames left
    signed char strike = 0;                        // frames left of it
    BoxShot shots[box_most_shots];
    Skeleton skeletons[box_most_skeletons];
    BoxBoss boss;
    int clock = 0;                                 // frames in this state

private:
    static constexpr int wall_cell = 255;

    Random _random = Random(1);
    short _aim = -1;                               // the cell the skeletons make for
    Side _wanted = Side::right;
    signed char _way = 0;                          // towards the next pixel, in 1/60
    signed char _shot_wait = 0;
    unsigned char _cells[box_columns * box_rows];  // walls, else how far the player is

    void _change(BoxState next);
    void _enter();
    void _build();
    void _lay_up();
    void _win();
    [[nodiscard]] int _hits() const;
    void _measure();
    void _want(const Input& input, const Input& last);
    [[nodiscard]] bool _goes_on(const bool (&held)[4]);
    [[nodiscard]] bool _sets_out(const bool (&held)[4]);
    void _step_player(const Input& input, const Input& last);
    void _step_skeleton(Skeleton& skeleton);
    void _step_boss();
    void _step_bone();
    void _hit_boss();
    void _hurt();
    void _step_debug(const Input& input, const Input& last);
    void _hit(Skeleton& skeleton, Side side);
    [[nodiscard]] bool _free(const Walker& walker, Side side) const;
    [[nodiscard]] bool _awaited(const Skeleton& skeleton, Side side) const;
    unsigned long long _events = 0;
};

}
