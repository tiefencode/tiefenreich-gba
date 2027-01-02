#pragma once

#include "box_game.h"
#include "floor.h"

// Game rules. Plain C++ without Butano, so the tests run on the host.
// Lengths are GBA pixels (half the original's), positions are in 1/256 px, times in frames at 60 fps.

// The functions that decide the load run as ARM code from the fast internal RAM
#ifdef __arm__
    #define GAME_FAST __attribute__((section(".iwram.game"), long_call, target("arm"), noinline))
#else
    #define GAME_FAST
#endif

namespace game
{

constexpr int unit = 256;

constexpr Rect playfield = { 20, 22, 280, 136 };

// Enemies find their way over cells of 8 x 8 px
constexpr int columns = playfield.w / 8;
constexpr int rows = playfield.h / 8;
constexpr int cells = columns * rows;

// Damage and hit points are counted in quarters of the original's
constexpr int shot_speed = 458;                    // 214.5 px/s in the original at the first fire rate
constexpr int fan_angle = 128;                     // between two shots, in 1/1024 turns
constexpr int harder_chance = 6;                   // one shot in so many
constexpr int harder_factor = 2;
constexpr int package_most = 3;                    // things in it
constexpr int juice_length = 10;                   // rooms
constexpr int wave_height = 8;                     // px to either side
constexpr int wave_length = 32;
constexpr int regrowth_frames = 3600;              // to half a heart
constexpr int ward_chance = 3;                     // one shot in so many
constexpr int orbit_frames = 240;                  // of the eye once around the player
constexpr int orbit_radius = 14;
constexpr int orbit_middle = 12;                   // above the player's feet
constexpr int friend_speed = 192;                  // 90 px/s in the original
constexpr int friend_calm_speed = 85;              // after the player, 40 px/s in the original
constexpr int friend_distance = 48;                // which it keeps from the player
constexpr int friend_ahead = 16;                   // of the player at a door
constexpr int friend_hit_interval = 30;
constexpr int eye_damage = 6;
constexpr int skunk_damage = 12;
constexpr int skunk_chance = 4;                    // one new room in so many
constexpr int skunk_half_width = 5;
constexpr int skunk_half_height = 2;
constexpr int skunk_aside_frames = 24;
constexpr int ward_frames = 36;                    // for which it goes out
constexpr int ring_keys = 10;
constexpr int swing_interval = 90;
constexpr int swing_frames = 6;
constexpr int sword_reach = 22;                    // 45 px in the original
constexpr int sword_throw = 3;                     // times a shot's knockback
constexpr int invulnerable_frames = 60;
constexpr int hurt_frames = 15;
constexpr int death_frames = 100;

constexpr int enemy_speed = 128;                   // 60 px/s in the original
constexpr int fast_speed = enemy_speed * 3 / 2;    // of yellow ones and ratlings, slower than the original's
constexpr int slimelet_hit_points = 28;
constexpr int ratling_hit_points = 28;
constexpr int spiderling_hit_points = 14;
constexpr int mage_interval = 120;
constexpr int mage_jitter = 18;
constexpr int mage_shot_speed = 384;               // 180 px/s in the original
constexpr int mage_shot_range = 120 * unit;
constexpr int small_spider_interval = 150;
constexpr int small_spider_shots = 3;              // 8 to 10 in the original
constexpr int small_spider_range = 80 * unit;
constexpr int small_spider_reach = 56;             // from there it stands and spits
constexpr int small_spider_retreat = 32;           // any closer and it backs off
constexpr int alchemist_interval = 132;
constexpr int cauldron_speed = 320;                // 51 px/s would be the original's 103
constexpr int thrower_interval = 60;
constexpr int bone_speed = 224;                    // 105 px/s in the original
constexpr int bone_frames = 240;
constexpr int black_shots = 6;                     // of the ring of a dead one, 8 in the original
constexpr int blue_again = 30;                     // percent of those after a blue one
constexpr int flash_frames = 6;
constexpr int burn_frames = 270;
constexpr int burn_beat = 90;
constexpr int shot_burn_frames = 90;               // on the player
constexpr int burn_damage = 14;                    // 3.375 in the original
constexpr int poison_beat = 180;
constexpr int poison_damage = 28;
constexpr int poison_frames = 360;                // on the player
constexpr int slow_frames = 120;                   // on the player
constexpr int slow_percent = 80;                   // of the player's speed, 60 in the original
constexpr int egg_poison_frames = 720;            // on whoever touches the player
constexpr int bag_interval = 600;                 // between two plague bags of the player
constexpr int bag_damage = 14;                     // also of each drop
constexpr int bag_half = 6;
constexpr int bag_poison_frames = 180;
constexpr int belladonna_frames = 180;             // of each turn
constexpr int lantern_radius = 44;                 // px of its circle around the player
constexpr int lantern_linger = 30;                 // frames of burning outside it
constexpr int knockback_frames = 3;
constexpr int knockback_speed = 341;
constexpr int player_knockback_frames = 6;
constexpr int player_knockback_speed = 640;        // that of The Minish Cap
constexpr int dying_frames = 32;
constexpr int attack_frames = 22;
constexpr int spawn_interval = 36;
constexpr int wave_reach = 10;                     // of a door that starts the countdown: right in front of it
constexpr int door_half_width = 9;
constexpr int countdown_frames = 180;
constexpr int breaking_frames = 36;

constexpr int max_staffs = 3;
constexpr int staff_half_hearts = 3;
constexpr int staff_spacing = 16;
constexpr int take_frames = 120;
constexpr int take_distance = 10;
constexpr int recharge_frames = 600;

constexpr int boss_speed = 64;
constexpr int boss_attack_interval = 240;
constexpr int boss_attack_frames = 32;
constexpr int boss_attack_hit = 16;
constexpr int boss_dying_frames = 60;
constexpr int boss_shot_speed = 341;
constexpr int boss_shot_range = 160 * unit;
constexpr int boss_glob_count = 5;
constexpr int glob_drops = 5;                      // shots of whatever bursts
constexpr int ring_shots = 16;
constexpr int rat_speed = 160;                     // 235 would be the original's 110 px/s
constexpr int rat_run_min = 120;                   // it runs so long before it stands and attacks
constexpr int rat_run_max = 180;
constexpr int spider_speed = 384;                  // faster than the player, as it rests long after each dash
constexpr int spider_run_min = 48;
constexpr int spider_run_max = 72;
constexpr int spider_rest = 60;                    // it still stands after an attack
constexpr int spider_web_count = 2;
constexpr int troll_walk = 88;                     // with its attack 2 s
constexpr int troll_ball_count = 2;
constexpr int fall_count = 3;                      // bags or piles of bones at once
constexpr int fall_frames = 54;
constexpr int fall_interval = 24;                  // from one to the next that falls
constexpr int fall_distance = 40;                  // at least, from the player
constexpr int pile_reach = 28;                     // the player sets it off
constexpr int pile_stay_frames = 15 * 60;
// The parts of the spider's leap: it crouches, its shadow follows, the shadow holds still, it falls and lands
constexpr int leap_windup = 18;
constexpr int leap_follow = 72;
constexpr int leap_warn = 36;
constexpr int leap_fall = 20;
constexpr int leap_land = 18;
constexpr int leap_frames = leap_windup + leap_follow + leap_warn + leap_fall + leap_land;
constexpr int leap_height = 200;                   // out of sight
constexpr int leap_speed = 213;                    // of the shadow

constexpr int fade_frames = 10;
constexpr int well_dark_frames = 2 * 60;          // black after the story
constexpr int well_open_frames = 90;               // the circle grows over the whole screen
constexpr int climb_slowness = 3;                  // the fade between floors, against that between rooms
constexpr int title_idle_frames = 8 * 60;
constexpr int story_picture_frames = 5 * 60;
constexpr int story_fall_frames = 7 * 60;
constexpr int story_fall = 3;                      // after the pictures 0 to 2

// The floor of the well a run starts in
constexpr int well_x = 160;
constexpr int well_y = 90;
constexpr int well_radius = 62;
constexpr int well_door = 36;
constexpr Rect well_blocks[] = { { 143, 28, 5, 25 }, { 172, 28, 6, 25 } };   // beside its stairs
constexpr int story_fade_frames = 30;
constexpr int story_dusk_frames = 5 * 60;       // of the fall, at its end
constexpr int story_break = 2;                     // the picture in which the ground breaks
constexpr int story_shake_start = story_fade_frames + 60;  // time to look at the picture first
constexpr int story_shake_frames = 48;
constexpr int found_frames = 180;

// The courtyard behind the last exit, then the ending
constexpr int courtyard_stay = 5 * 60;
constexpr int courtyard_fade = 90;                 // to white
constexpr int ending_shoot_frames = 60;
constexpr int ending_choice_frames = 3 * 60;       // until the way to the title shows
constexpr int ending_y = 128;                      // where the figure stands: its shots end at the screen's lower edge
constexpr int light_frames = 60;

constexpr int max_enemies = 8;
constexpr int max_shots = 9;
constexpr int barrel_damage = 6;                   // times a plain shot's
constexpr int max_shards = 3;                      // barrels seen breaking at once
constexpr int max_circling = 5;
constexpr int circle_start = 12;                   // px from the player's middle with one shot
constexpr int circle_step = 2;                     // px more for each further one
constexpr int seek_beat = 8;                       // frames between two looks for a target
constexpr int pressed_frames = 8;
constexpr int max_enemy_shots = 48;

// What lies in a room, the first of them that does, as in the original
enum class Left : unsigned char { nothing, heart, chest, thing };

enum class DoorState : unsigned char { none, closed, locked, open, exit };

// The box game's own follow, in BoxEvent
enum Event : unsigned long long
{
    event_shot = 1 << 0,
    event_impact = 1 << 1,
    event_player_hurt = 1 << 2,
    event_enemy_hurt = 1 << 3,
    event_enemy_dies = 1 << 4,
    event_slimelet_dies = 1 << 5,
    event_door_closes = 1 << 6,
    event_door_opens = 1 << 7,
    event_unlock = 1 << 8,
    event_pickup = 1 << 9,
    event_heal = 1 << 10,
    event_staff_set = 1 << 11,
    event_staff_hit = 1 << 12,
    event_staff_breaks = 1 << 13,
    event_boss_idle = 1 << 14,
    event_boss_shot = 1 << 15,
    event_boss_dies = 1 << 16,
    event_glob_lands = 1 << 17,
    event_menu = 1 << 18,
    event_enemy_idle = 1 << 19,
    event_slimelet_idle = 1 << 20,
    event_boss_appears = 1 << 21,
    event_item_drops = 1 << 22,
    event_exit_appears = 1 << 23,
    event_staff_charged = 1 << 24,
    event_swing = 1 << 25,
    event_staffs_gone = 1 << 26,
    event_chest_opens = 1 << 27,
    event_skeleton_idle = 1 << 28,
    event_skeleton_hurt = 1 << 29,
    event_skeleton_dies = 1 << 30,
    event_obstacle_breaks = 1u << 31,
    event_spider_idle = 1ull << 32,
    event_spider_hurt = 1ull << 33,
    event_spider_dies = 1ull << 34,
    event_alchemist_idle = 1ull << 35,
    event_alchemist_hurt = 1ull << 36,
    event_alchemist_dies = 1ull << 37,
    event_cauldron_breaks = 1ull << 38
};

// Burning or poison, which hurts at a fixed beat
struct Status
{
    int left;                                      // frames
    int beat;                                      // frames since it last hurt
};

struct Player
{
    Vec position;                                  // centre of the footprint
    Side facing;
    int half_hearts;
    int invulnerable;
    int hurt;
    Status burning;
    Status poisoned;
    int slowed;                                    // frames left
    int since_shot;
    int since_swing;
    int dead;                                      // frames since death, 0 while alive
    int knockback;                                 // frames left
    Vec knockback_direction;
    int walked;                                    // since the first step, a frame at the base speed counts one unit
    bool walking;
    bool shooting;
};

// The eye once it flies, or the skunk. Nobody can hurt it
struct Friend
{
    bool here;
    Vec position;                                  // on the ground
    Side facing;
    bool moves;
    int target;                                    // an enemy, max_enemies for the boss, -1 for none
    int since_hit;
    int aside;                                     // frames for which it goes around what is in its way
    bool leftwards;
};

// Where a thrown barrel broke, on the ground
struct Shards
{
    Vec position;
    int left;                                      // frames for which its pieces still fly
};

struct Staff
{
    bool standing;
    Vec position;                                  // foot
    int half_hearts;
    int invulnerable;
    int since_shot;
    int take;                                      // frames A has been held next to it
};

struct Shot
{
    bool alive;
    Vec position;                                  // on the ground, the orb flies shot_height above it
    Vec velocity;
    int travelled;                                 // straight ahead, whatever the wave adds
    bool turned_over;                              // its wave, by a bounce
    int swing;                                     // the wave's sine where it is now
    int lift;                                      // px drawn higher, sinking after a staff's shot
    int damage;
    bool harder;                                   // a chestnut
    unsigned hit;                                  // whom it went through: a bit per enemy
    bool hit_boss;
    int pressed;                                   // frames it stays flat after a bounce
    bool pressed_upright;                          // by a wall beside it, not above or below
    bool poisons;                                  // a drop of a plague bag or fired in the Tollkirsche's turn
    bool barrel;
    bool circles;                                  // around the player
    int angle;                                     // where in the circle, before its turning
    int target;                                    // whom it seeks: an enemy, max_enemies for the boss, -1 for none
    Step effect;                                   // the Tollkirsche's as it was fired
};

// The Tollkirsche's turns
struct Belladonna
{
    Step order[step_count] = { Step::fans, Step::bounces, Step::pierces, Step::waves, Step::seeks, Step::circles, Step::ignites, Step::poisons };
    int at = step_count;                           // in the order, which is shuffled as it has ended
    int left = 0;                                  // frames of this turn
};

// Thrown by the player with the plague sack
struct Bag
{
    int wait;                                      // frames to the next one
    int left;                                      // frames it still flies, 0 for none
    bool bursts;                                   // in this frame
    Vec position;                                  // on the ground, as a shot's
    Vec velocity;
};

struct EnemyShot
{
    bool alive;
    bool glob;                                     // flies over everything and bursts where it lands
    Vec position;
    Vec velocity;
    int left;                                      // frames
    int duration;
    int damage = 1;                                // in half hearts
    bool falls = false;                            // from above: a bag bursts at once, a pile of bones lies until something sets it off
    int warded = 0;                                // frames for which it still goes out at the ring, harmless
    bool poisons = false;
    bool burns = false;
    bool cauldron = false;
    bool slows = false;
    bool bone = false;                             // seeks its target, unlike the troll's
};

enum class EnemyKind : unsigned char { zombie, warrior, mage, spider, alchemist, thrower, slimelet, ratling, spiderling };
// Yellow is fast, red hits hard, another one stands up after blue, green poisons, black slows and leaves a ring of shots
enum class EnemyColour : unsigned char { none, yellow, red, blue, green, black };

// At most one is in a wave, as they cost much time; each floor has the first few of them
constexpr EnemyKind costly_kinds[] = { EnemyKind::mage, EnemyKind::spider, EnemyKind::thrower, EnemyKind::alchemist };
constexpr int costly_kinds_on[level_count] = { 0, 1, 3, 4 };

// Summoned by a boss
[[nodiscard]] constexpr bool is_helper(EnemyKind kind)
{
    return kind >= EnemyKind::slimelet;
}

enum class EnemyState : unsigned char { none, entering, chasing, dying };

struct Enemy
{
    EnemyKind kind;
    EnemyColour colour;
    EnemyState state;
    Vec position;                                  // centre of the body
    Side facing;
    bool direct;
    Vec way;                                       // where it walks to on the way round
    int detour;                                    // frames for which it stays on the way round
    int hit_points;
    int timer;
    int flash;
    Status burning;
    Status poisoned;
    int knockback;
    Vec knockback_direction;
    int attack;
    int voice;                                     // frames to its next sound
    int reload;                                    // frames to the next shot of whoever shoots
    bool stands;                                   // a spider at its distance
    bool breaks;                                   // whatever was moved, as no other way is left
};

// An obstacle of the room as it stands now
struct Standing
{
    Vec position;                                  // of the footprint's corner
    Rect footprint;                                // out of the room once broken
    bool shoot_over;
    bool movable;                                  // a crate or barrel
    bool loose;                                    // moved since the enemies' plan was built
    bool broken;
    int breaking;                                  // frames for which its splinters still fly
};

// Where an enemy walks in a cell, from its centre, and the ways to the cells around; no ways without room for it
struct Cell
{
    signed char x;
    signed char y;
    unsigned char ways;
};

// In the order of the floors
enum class BossKind : unsigned char { slime, rat, spider, troll };
enum class BossState : unsigned char { none, fighting, dying };
enum class BossAttack : unsigned char { burst, ring, globs, summon, leap, falls, cauldron };

struct BossRules
{
    int speed;
    int thrown;                                    // globs, web or bone balls at once
    EnemyKind helper;
    int fewest_helpers;                            // of a summoning
    int most_helpers;
    int helpers_alive;
    int attack_count;
    BossAttack attacks[6];                         // summoning comes last, so a full room leaves it out
};

// In the order of BossKind
constexpr BossRules boss_rules[] = {
    { boss_speed, boss_glob_count, EnemyKind::slimelet, 1, 3, 4, 4,
      { BossAttack::burst, BossAttack::ring, BossAttack::globs, BossAttack::summon } },
    { rat_speed, 0, EnemyKind::ratling, 2, 3, 4, 3,
      { BossAttack::burst, BossAttack::falls, BossAttack::summon } },
    { spider_speed, spider_web_count, EnemyKind::spiderling, 2, 3, 4, 4,
      { BossAttack::burst, BossAttack::globs, BossAttack::leap, BossAttack::summon } },
    { fast_speed, troll_ball_count, EnemyKind::warrior, 1, 1, 2, 6,
      { BossAttack::ring, BossAttack::burst, BossAttack::globs, BossAttack::falls, BossAttack::cauldron, BossAttack::summon } },
};

static_assert(sizeof(boss_rules) / sizeof(boss_rules[0]) == level_count);

constexpr int first_floor_shots = 3;               // of a player without items for an enemy, one more on each further floor
constexpr int boss_shots = 25;                     // more on each floor
constexpr int coloured_share = 25;                 // of the waves in percent, more on each floor

[[nodiscard]] constexpr int enemy_hit_points(int level)
{
    return (first_floor_shots + level) * plain_damage;
}

[[nodiscard]] constexpr int coloured_waves(int level)
{
    return coloured_share * (level + 1);
}

[[nodiscard]] constexpr int hit_points_of(BossKind kind)
{
    return boss_shots * (int(kind) + 1) * plain_damage;
}

struct Boss
{
    BossKind kind;
    BossState state;
    Vec position;                                  // centre of the body
    int hit_points;
    int clock;
    int idle;                                      // frames to its next sound
    int attacking;                                 // frames left of the running attack
    int rest;                                      // frames it still stands after that
    BossAttack attack;
    int timer;
    int flash;
    Status burning;
    Status poisoned;
    bool faces_left;

    [[nodiscard]] int height() const;              // px above the floor, in a leap
};

class World
{
public:
    explicit World(unsigned seed = 1) : _random(seed) { start(seed); }

    void start(unsigned seed);

    // A run that begins in the well; the floor is laid out when the player leaves it
    void start_in_well(unsigned seed, bool after_story = false);

    void step(const Input& input);

    // Puts the player into a room as if arriving through the door on that side
    void enter(int room, Side side);

    // Puts the room and the player back to how it was entered, behind a fade
    void reset_room();

    // The commands of the debug menu
    void go_to_boss();
    void kill_all();
    void go_to_floor(int next);
    void lay_down(const Find& find);

    // The staff button and the one for the one-use item count again only after they were let go
    void release_buttons();

    [[nodiscard]] bool combat() const;
    [[nodiscard]] bool calm() const;
    [[nodiscard]] DoorState door(Side side) const;
    [[nodiscard]] GAME_FAST bool is_free(const Rect& body) const;
    [[nodiscard]] int helpers() const;             // of the boss, alive
    [[nodiscard]] int fade() const;                // 0 clear to fade_frames black
    [[nodiscard]] int white() const;               // 0 clear to courtyard_fade white, on the way out of the courtyard
    [[nodiscard]] int staffs_held() const;
    [[nodiscard]] bool armed() const;              // with a staff in hand, else with the sword
    [[nodiscard]] const RoomLayout& layout() const { return room_layouts[floor.rooms[room].layout]; }

    // For the map: whether a room shows and whether something was left in it
    [[nodiscard]] Vec orbiting() const;            // where the eye is seen on its round, its height taken off
    [[nodiscard]] bool on_map(int room) const;
    [[nodiscard]] Step step_of_shots() const;      // the Tollkirsche's now
    [[nodiscard]] Left left_in(int room) const;    // what the map shows of it

    Player player;
    Staff staffs[max_staffs];
    int staffs_owned;                              // held and standing
    bool staff_marked = false;                     // the one in the first room, until it is taken up
    int recharge;                                  // frames until the last staff is back, 0 while one is left
    Stats stats;
    Items items;                                   // found in this run, as bits
    Books books;
    Item found;                                    // the last one, named for a while
    PickupKind found_kind;                         // an item or a one-use item
    int found_left;
    bool box_waits;                                // the game box just found, to open once its text is gone
    bool climbs;                                   // to the next floor, until its room is seen clearly
    int regrowth;                                  // frames since the evergreen heart last healed
    int juice_rooms;                               // still to be discovered in a hurry
    int light;                                     // frames the herbs still shine on the player
    PickupKind carried;                            // the one-use item, or none
    int keys;
    int level;                                     // which floor of the run this is, from 0
    int level_left;                                // frames for which its name still shows
    Floor floor;
    int orbit;                                     // frames of its round the eye has done
    bool eye_flies;                                // from the floor after the one it was found on
    Friend eye;
    Friend skunk;
    Boss boss;
    Enemy enemies[max_enemies];
    Shot shots[max_shots];
    EnemyShot enemy_shots[max_enemy_shots];
    Bag bag;
    Belladonna belladonna;
    Shards shards[max_shards] = {};
    int circle_radius = circle_start * unit;     // of the shots around the player, in 1/256 px
    int circle_turn = 0;                           // in 1/256 of the units of an angle
    bool in_well = false;
    int opening = 0;                               // frames until all of the well shows at the start of a run
    bool in_courtyard = false;
    int outside = 0;                               // frames since the player came there, going on in the ending
    int room;
    bool finished;                                 // the courtyard is all white, the ending shows
    bool invincible = false;                       // switched in the debug menu, also for the next runs
    Side wave_side;
    int wave_left;
    bool waiting = false;                          // the wave, until the countdown is over
    int countdown = 0;                             // frames left, 0 before the player stands at a door
    Standing obstacles[max_obstacles] = {};
    unsigned long long events;

private:
    // Walking distances to one goal, in cells
    struct Field
    {
        int goal;
        int root;                                  // the cell the distances count from
        Vec seen;                                  // where the goal stood when its cell was looked up
        bool first = false;                           // with every crate in its first place, as the plan holds no way
        bool touches = false;                              // whether an enemy in the goal's cell touches it
        unsigned char distance[cells];
    };

    Random _random;
    Items _drawn;                                  // items already drawn in this run
    bool _held[4] = {};
    unsigned char _order[4];
    int _order_size = 0;
    int _reward_wait = 0;                          // frames until the reward of the room just cleared is laid down, 0 for none
    int _unpacking;                                // things still in the box just found
    bool _staff_held = false;
    bool _staff_used;
    bool _use_held = false;
    int _frame;
    int _wave_timer;
    int _costly;                                   // which enemy of the wave is one, counted down, or none of them
    EnemyKind _costly_kind;
    EnemyColour _colour;                           // of the wave
    unsigned _carriers;                            // who wears it, as bits
    int _transition;
    int _next_room;
    Side _next_side;
    bool _laid_out = false;                        // the floor, once the player has left the well
    bool _to_well = false;                         // the way leads back there
    bool _to_courtyard = false;                    // or out of the last floor
    bool _resets;                                  // the room, instead of going to the next
    Vec _arrival;                                  // where and through which door the player came in
    Side _arrived;
    bool _left_door;                               // the one the player came through
    Cell _plan[cells];                             // the enemies' walk map, with the crates where they stood as the wave started
    Rect _planned[max_obstacles];
    int _plan_step;                                // of plan_steps, one row of the map each
    Field _player_field;
    Field _staff_fields[max_staffs];
    bool _field_updated = false;

    [[nodiscard]] int _pause(EnemyKind kind);
    [[nodiscard]] int _boss_pause();
    [[nodiscard]] bool _sets_off(const EnemyShot& pile);
    void _track_direction(Side direction, bool held);
    void _step_transition();
    void _leave_well();
    void _step_outside(Input input);
    void _return_to_well();
    [[nodiscard]] bool _leads_to_well(Side side) const;
    void _enter_floor(int next);
    void _enter_first_room();
    void _revive();
    void _step_player(const Input& input);
    void _step_staffs(const Input& input);
    void _set_staff();
    void _throw_bag(const Vec& velocity);
    void _step_bag();
    void _step_belladonna();
    GAME_FAST void _step_shots();
    void _step_circle();
    void _seek(Shot& shot, int index);
    void _end(Shot& shot);
    void _strike(Shot& shot);
    GAME_FAST void _step_enemy_shots();
    [[nodiscard]] Vec _player_size() const;
    [[nodiscard]] bool _push(int x, int y, const Vec& size);
    [[nodiscard]] Vec _around_corner(int x, int y, const Vec& size) const;
    void _step_waiting();
    void _count_down();
    void _start_wave();
    void _step_plan();
    void _step_wave();
    void _break_obstacles(const Enemy& enemy);
    void _step_friend(Friend& self, int damage, bool flies);
    void _place_friends();
    [[nodiscard]] bool _can_reach(int target) const;
    void _step_enemy(int index);
    void _chase(int index);
    void _step_boss();
    void _boss_attack();
    [[nodiscard]] bool _boss_on_floor() const;
    void _step_pickups();
    void _step_chest();
    void _use();
    void _reroll();
    void _step_doors();
    void _put_item(Pickup& pickup);
    [[nodiscard]] PickupKind _draw_use();
    Pickup& _drop(PickupKind kind, int x, int y);
    void _shoot(const Vec& from, const Vec& velocity, int lift, int circling);
    void _swing();
    void _shine();
    [[nodiscard]] bool _strikes(const Rect& hurtbox) const;
    void _hurt_enemy(Enemy& enemy, const Vec& push, int damage);
    void _hurt_boss(int damage);
    GAME_FAST void _shoot_enemy(const Vec& from, const Vec& velocity, int range, int damage = 1, bool poisons = false, bool burns = false,
                                bool slows = false);
    void _spray(const Vec& from, const Vec& aim, int count, int range, int damage, bool poisons, bool burns);
    void _throw_glob(const Vec& from, const Vec& to);
    void _throw_cauldron(const Vec& from, const Vec& to, int damage);
    void _add(const EnemyShot& added);
    void _spawn(EnemyKind kind, const Vec& position, EnemyColour colour = EnemyColour::none);
    void _cast(Enemy& enemy);
    void _stand_up(Enemy& enemy);
    void _hurt_player(int damage, const Vec& push, bool poisons = false, bool burns = false, bool slows = false);
    [[nodiscard]] int _walking_speed() const;
    [[nodiscard]] int _poison_frames() const;
    void _step_status();
    void _hurt_staff(Staff& staff, int damage);
    [[nodiscard]] bool _touches_player(const Rect& body) const;
    [[nodiscard]] bool _catches_egg(const Rect& body) const;
    bool _touch(const Rect& body, int damage, bool poisons = false, bool slows = false);
    void _check_cleared();
    void _drop_reward();
    void _update_field(Field& field, const Vec& goal, bool staff = false);
    GAME_FAST void _search(Field& field, int goal_cell, bool first);
    [[nodiscard]] const Cell* _map(bool first) const;
    [[nodiscard]] GAME_FAST bool _stops_shot(const Vec& position) const;
    [[nodiscard]] bool _reaches(const Vec& from, const Vec& to) const;
    void _slide(Vec& position, const Vec& movement, int half_width, int half_height) const;
    [[nodiscard]] int _nearest_staff(const Vec& position) const;
    [[nodiscard]] int _target_of(const Vec& position) const;
    [[nodiscard]] Vec _goal_of(const Vec& position) const;
    [[nodiscard]] bool _bone_flies() const;
    [[nodiscard]] bool _nearest_enemy(const Vec& from, Vec& position) const;
};

// What the pause offers, in its order, then the question before a restart and the debug menu
enum PauseChoice { choice_box = -1,              // offered once the item was found
                   choice_reset, choice_restart, choice_language, choice_licences, choice_debug,
                   choice_no, choice_yes,
                   choice_boss, choice_kill, choice_invincible, choice_floor, choice_item, choice_back };

enum class Screen : unsigned char { title, playing, paused, ending, story, box };

constexpr int box_dissolve_frames = 72;            // before it the picture turns coarse, green and black
constexpr int box_slide_in_frames = 180;           // the game box comes down from above
constexpr int box_open_frames = box_slide_in_frames + 50; // its picture comes on after the chime

class Game
{
public:
    void step(const Input& input);
    [[nodiscard]] int story_picture() const;
    [[nodiscard]] int story_shown() const;         // frames since the picture came
    [[nodiscard]] int story_fade() const;          // 0 clear to story_fade_frames black
    [[nodiscard]] int story_shake() const;         // frames left of it, 0 when the picture is still
    [[nodiscard]] int box_dissolved() const { return box_shown + box_dissolve_frames; }

    [[nodiscard]] bool ending_asks() const;        // whether the ending offers the title

    Screen screen = Screen::title;
    bool english = false;                          // else German
    bool debug_menu = true;                        // whether the pause leads to it
    int choice = 0;                                // in the pause, a PauseChoice
    int licence_page = -1;                         // shown in place of the pause, below 0 for none
    int chosen_level = 0;                          // in the debug menu
    int chosen_item = 0;                           // there, in finds_by_name
    unsigned long long events = 0;
    World world;
    BoxGame box;                                   // on the game box
    bool box_found = false;                        // once, in this run or one before
    int box_shown = 0;                             // frames since the game box began to come down, below 0 before

private:
    void _open_box();

    unsigned _clock = 1;
    int _idle = 0;                                 // frames of the title without a button
    int _story = 0;                                // frames since the story began
    Input _last;
};

[[nodiscard]] Rect body_at(const Vec& position, int half_width, int half_height);

[[nodiscard]] constexpr bool overlaps(const Rect& a, const Rect& b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

constexpr int player_half_width = 6;
constexpr int player_half_height = 3;
constexpr int enemy_half_width = 6;
constexpr int enemy_half_height = 4;
constexpr int enemy_walk_half_width = 7;           // the room an enemy needs between obstacles, more than the player
constexpr int enemy_walk_half_height = 5;
constexpr int boss_half_width = 16;
constexpr int boss_half_height = 6;
constexpr int staff_half_width = 3;
constexpr int staff_half_height = 2;
constexpr int shot_height = 6;
constexpr int orb_height = shot_height + 3;        // of the middle of its picture
constexpr int orb_radius = 4;

}
