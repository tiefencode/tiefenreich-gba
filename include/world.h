#pragma once

#include "rooms.h"

// Game rules. Plain C++ without Butano, so the tests run on the host.
// Lengths are GBA pixels (half the original's), positions are in 1/256 px, times in frames at 60 fps.

// The two functions that decide the load run as ARM code from the fast internal RAM
#ifdef __arm__
    #define GAME_FAST __attribute__((section(".iwram.game"), long_call, target("arm"), noinline))
#else
    #define GAME_FAST
#endif

namespace game
{

constexpr int unit = 256;

struct Vec
{
    int x = 0;
    int y = 0;
};

constexpr Rect playfield = { 20, 22, 280, 136 };

constexpr int room_count = sizeof(room_layouts) / sizeof(room_layouts[0]);
constexpr int start_room = 0;
constexpr int boss_door_room = 2;
constexpr int key_room = 4;
constexpr int boss_room = 7;

// Damage and hit points are counted in halves of the original's
constexpr int player_speed = 256;                  // 120 px/s in the original
constexpr int player_half_hearts = 6;
constexpr int fire_interval = 30;
constexpr int shot_speed = 458;                    // 214.5 px/s at Fire Rate 2
constexpr int shot_range = 100 * unit;
constexpr int shot_damage = 7;
constexpr int swing_interval = 90;
constexpr int swing_frames = 6;                    // the arc is seen a little longer than the original's 4
constexpr int sword_reach = 22;                    // 45 px in the original
constexpr int sword_throw = 3;                     // times a shot's knockback
constexpr int invulnerable_frames = 60;
constexpr int hurt_frames = 15;
constexpr int death_frames = 100;

constexpr int enemy_speed = 128;                   // 60 px/s in the original
constexpr int zombie_hit_points = 42;
constexpr int slimelet_hit_points = 14;
constexpr int flash_frames = 6;
constexpr int knockback_frames = 3;
constexpr int knockback_speed = 341;
constexpr int dying_frames = 32;
constexpr int attack_frames = 22;
constexpr int spawn_interval = 36;

constexpr int staff_half_hearts = 3;
constexpr int take_frames = 120;
constexpr int take_distance = 10;
constexpr int recharge_frames = 600;

constexpr int boss_hit_points = 500;
constexpr int boss_speed = 64;
constexpr int boss_attack_interval = 240;
constexpr int boss_attack_frames = 32;
constexpr int boss_attack_hit = 16;
constexpr int boss_dying_frames = 60;
constexpr int boss_shot_speed = 341;
constexpr int boss_shot_range = 160 * unit;
constexpr int boss_glob_count = 5;
constexpr int max_slimelets = 4;

constexpr int fade_frames = 10;

constexpr int max_enemies = 8;
constexpr int max_shots = 8;
constexpr int max_enemy_shots = 48;

struct Input
{
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool shoot = false;
    bool staff = false;
    bool start = false;
};

enum class Facing : unsigned char { down, up, left, right };
enum class Side : unsigned char { up, right, down, left };
enum class DoorState : unsigned char { none, closed, locked, open, exit };

enum Event : unsigned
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
    event_swing = 1 << 25
};

struct Player
{
    Vec position;                                  // centre of the footprint
    Facing facing;
    int half_hearts;
    int invulnerable;
    int hurt;
    int since_shot;
    int since_swing;
    int dead;                                      // frames since death, 0 while alive
    bool walking;
    bool shooting;
};

enum class StaffState : unsigned char { held, standing, broken };

struct Staff
{
    StaffState state;
    Vec position;                                  // foot
    int half_hearts;
    int invulnerable;
    int since_shot;
    int recharge;
    int take;                                      // frames A has been held next to it
};

struct Shot
{
    bool alive;
    Vec position;                                  // on the ground, the orb flies shot_height above it
    Vec velocity;
    int travelled;
    int lift;                                      // px drawn higher, sinking after a staff's shot
};

struct EnemyShot
{
    bool alive;
    bool glob;                                     // flies over everything and bursts where it lands
    Vec position;
    Vec velocity;
    int left;                                      // frames
    int duration;
};

enum class EnemyKind : unsigned char { zombie, slimelet };
enum class EnemyState : unsigned char { none, entering, chasing, dying };

struct Enemy
{
    EnemyKind kind;
    EnemyState state;
    Vec position;                                  // centre of the body
    Facing facing;
    Side entered;
    bool direct;
    int hit_points;
    int timer;
    int flash;
    int knockback;
    Vec knockback_direction;
    int attack;
    int voice;                                     // frames to its next sound
};

enum class BossState : unsigned char { none, fighting, dying };
enum class BossAttack : unsigned char { burst, ring, globs, summon };

struct Boss
{
    BossState state;
    Vec position;                                  // centre of the body
    int hit_points;
    int clock;
    int idle;                                      // frames to its next sound
    int attacking;                                 // frames left of the running attack
    BossAttack attack;
    int timer;
    int flash;
    bool faces_left;
};

enum class PickupKind : unsigned char { none, half_heart, heart, key };

struct Pickup
{
    PickupKind kind;
    Vec position;
};

class World
{
public:
    explicit World(unsigned seed = 1);

    void start(unsigned seed);
    void step(const Input& input);

    // Puts the player into a room as if arriving through the door on that side
    void enter(int room, Side side);

    // The staff button counts again only after it was let go
    void release_staff_button();

    [[nodiscard]] bool combat() const;
    [[nodiscard]] DoorState door(Side side) const;
    [[nodiscard]] GAME_FAST bool is_free(const Rect& body) const;
    [[nodiscard]] int slimelets() const;

    // How much higher a shot is drawn while it passes over a low obstacle
    [[nodiscard]] int hop(const Vec& ground, const Vec& velocity) const;
    [[nodiscard]] int fade() const;                // 0 clear to fade_frames black

    Player player;
    Staff staff;
    Boss boss;
    Enemy enemies[max_enemies];
    Shot shots[max_shots];
    EnemyShot enemy_shots[max_enemy_shots];
    Pickup pickups[room_count];
    bool cleared[room_count];
    int room;
    bool has_key;
    bool boss_unlocked;
    bool finished;                                 // left through the exit
    Side wave_side;
    int wave_left;
    unsigned events;

private:
    static constexpr int cell = 8;
    static constexpr int columns = playfield.w / cell;
    static constexpr int rows = playfield.h / cell;
    static constexpr int cells = columns * rows;

    // Walking distances to one goal, in cells
    struct Field
    {
        int goal;
        unsigned char distance[cells];
    };

    unsigned _random;
    bool _held[4];
    unsigned char _order[4];
    int _order_size;
    bool _shoot_held;
    bool _staff_held;
    bool _staff_used;
    Facing _locked;
    int _frame;
    int _wave_timer;
    int _transition;
    int _next_room;
    Side _next_side;
    unsigned char _ways[cells];                    // the room's walk map, one byte a cell so the search stays fast
    Field _player_field;
    Field _staff_field;
    bool _field_updated;

    [[nodiscard]] int _draw(int count);
    void _track_direction(Facing direction, bool held);
    void _step_transition();
    void _step_player(const Input& input);
    void _step_staff(const Input& input);
    void _step_shots();
    void _step_enemy_shots();
    void _step_wave();
    void _step_enemy(int index);
    void _chase(int index);
    void _walk(Enemy& enemy, const Vec& movement, bool squeeze) const;
    void _step_boss();
    void _boss_attack();
    void _step_pickup();
    void _step_doors();
    void _shoot(const Vec& from, const Vec& velocity, int lift);
    void _swing();
    [[nodiscard]] bool _strikes(const Rect& hurtbox) const;
    void _hurt_enemy(Enemy& enemy, const Vec& push);
    void _hurt_boss();
    void _shoot_enemy(const Vec& from, const Vec& velocity, int range);
    void _throw_glob(const Vec& from, const Vec& to);
    void _spawn(EnemyKind kind, const Vec& position, EnemyState state, Side side);
    void _hurt_player();
    void _hurt_staff();
    void _check_cleared();
    GAME_FAST void _update_field(Field& field, const Vec& goal);
    [[nodiscard]] bool _stops_shot(const Vec& position) const;
    [[nodiscard]] bool _in_the_way(const Vec& position) const;
    [[nodiscard]] bool _reaches(const Vec& from, const Vec& to) const;
    void _slide(Vec& position, const Vec& movement, int half_width, int half_height) const;
    [[nodiscard]] bool _staff_is_nearer(const Vec& position) const;
    [[nodiscard]] bool _nearest_enemy(const Vec& from, Vec& position) const;
};

enum class Screen : unsigned char { title, playing, paused, ending };

class Game
{
public:
    void step(const Input& input);

    Screen screen = Screen::title;
    int choice = 0;                                // in the pause: 0 continue, 1 back to the title
    unsigned events = 0;
    World world;

private:
    unsigned _clock = 1;
    Input _last;
};

[[nodiscard]] int neighbour(int room, Side side);
[[nodiscard]] Side opposite(Side side);
[[nodiscard]] Vec facing_vector(Facing facing);
[[nodiscard]] Rect body_at(const Vec& position, int half_width, int half_height);
[[nodiscard]] bool overlaps(const Rect& a, const Rect& b);

constexpr int player_half_width = 6;
constexpr int player_half_height = 3;
constexpr int enemy_half_width = 6;
constexpr int enemy_half_height = 4;
constexpr int enemy_walk_half_width = 8;           // the room an enemy needs between obstacles
constexpr int enemy_walk_half_height = 5;
constexpr int boss_half_width = 16;
constexpr int boss_half_height = 6;
constexpr int staff_half_width = 3;
constexpr int staff_half_height = 2;
constexpr int shot_height = 6;
constexpr int orb_height = shot_height + 3;        // where a shot is drawn above the ground

}
