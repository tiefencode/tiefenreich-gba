#pragma once

// Game rules of the one-room prototype. Plain C++ without Butano, so the tests run on the host.
// Lengths are GBA pixels (half the original's), positions are in 1/256 px, times in frames at 60 fps.

namespace game
{

constexpr int unit = 256;

struct Vec
{
    int x = 0;
    int y = 0;
};

struct Rect
{
    int x;
    int y;
    int w;
    int h;
};

enum class Look : unsigned char { pillar_cross, pillar_vine, block_moss, banner, sarcophagus, statue_niche, barrel, crate };

struct Obstacle
{
    Look look;
    Rect footprint;
    bool shoot_over;
};

constexpr Rect playfield = { 20, 22, 280, 136 };

// levels/depths/room_01.tscn at half size; crates and barrels are fixed here
constexpr Obstacle obstacles[] = {
    { Look::pillar_cross, { 120, 50, 24, 12 }, false },
    { Look::pillar_cross, { 176, 50, 24, 12 }, false },
    { Look::pillar_vine, { 72, 50, 24, 12 }, false },
    { Look::pillar_vine, { 224, 50, 24, 12 }, false },
    { Look::block_moss, { 148, 58, 24, 12 }, true },
    { Look::banner, { 268, 54, 16, 8 }, false },
    { Look::banner, { 36, 54, 16, 8 }, false },
    { Look::sarcophagus, { 196, 110, 48, 16 }, false },
    { Look::sarcophagus, { 76, 110, 48, 16 }, false },
    { Look::statue_niche, { 144, 130, 32, 12 }, false },
    { Look::barrel, { 200, 74, 16, 12 }, false },
    { Look::barrel, { 100, 74, 16, 12 }, false },
    { Look::crate, { 236, 62, 18, 12 }, true },
    { Look::crate, { 236, 78, 18, 12 }, true },
    { Look::crate, { 232, 94, 18, 12 }, true },
    { Look::crate, { 176, 102, 18, 12 }, true },
    { Look::crate, { 124, 102, 18, 12 }, true },
    { Look::crate, { 64, 62, 18, 12 }, true },
    { Look::crate, { 64, 78, 18, 12 }, true },
    { Look::crate, { 68, 94, 18, 12 }, true },
};
constexpr int obstacle_count = sizeof(obstacles) / sizeof(obstacles[0]);

constexpr int player_speed = 256;          // 120 px/s in the original
constexpr int player_half_hearts = 6;
constexpr int fire_interval = 30;
constexpr int shot_speed = 458;            // 214.5 px/s at Fire Rate 2
constexpr int shot_range = 100 * unit;
constexpr int shot_damage = 7;             // 3.5, counted in halves
constexpr int invulnerable_frames = 60;
constexpr int hurt_frames = 15;
constexpr int death_frames = 100;
constexpr int zombie_speed = 128;          // 60 px/s in the original
constexpr int zombie_hit_points = 42;      // 21, counted in halves
constexpr int flash_frames = 6;
constexpr int knockback_frames = 3;
constexpr int knockback_speed = 341;
constexpr int dying_frames = 32;
constexpr int respawn_frames = 120;
constexpr int max_shots = 6;

struct Input
{
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool shoot = false;
};

enum class Facing : unsigned char { down, up, left, right };

struct Player
{
    Vec position;                          // centre of the footprint
    Facing facing = Facing::down;
    int half_hearts = player_half_hearts;
    int invulnerable = 0;
    int hurt = 0;
    int since_shot = fire_interval;
    int dead = 0;                          // frames since death, 0 while alive
    bool walking = false;
    bool shooting = false;
};

struct Shot
{
    bool alive = false;
    Vec position;
    Vec direction;
    int travelled = 0;
};

enum class ZombieState : unsigned char { away, entering, chasing, dying };

struct Zombie
{
    ZombieState state = ZombieState::away;
    Vec position;                          // centre of the body
    Facing facing = Facing::right;
    int hit_points = zombie_hit_points;
    int timer = 0;
    int flash = 0;
    int knockback = 0;
    Vec knockback_direction;
    int attack = 0;
};

class World
{
public:
    World();

    void step(const Input& input);

    Player player;
    Zombie zombie;
    Shot shots[max_shots];
    int kills = 0;

private:
    static constexpr int cell = 8;
    static constexpr int columns = playfield.w / cell;
    static constexpr int rows = playfield.h / cell;

    bool _held[4] = {};
    unsigned char _order[4] = {};
    int _order_size = 0;
    bool _shoot_held = false;
    Facing _locked = Facing::down;
    bool _enter_left = true;
    int _frame = 0;
    int _field_cell = -1;
    bool _direct = false;
    bool _blocked[columns * rows] = {};
    unsigned char _distance[columns * rows] = {};

    void _track_direction(Facing direction, bool held);
    void _step_player(const Input& input);
    void _fire();
    void _step_shots();
    void _step_zombie();
    void _chase();
    void _update_field();
    [[nodiscard]] bool _sees_player() const;
    [[nodiscard]] static int _cell_of(const Vec& position);
};

[[nodiscard]] Vec facing_vector(Facing facing);
[[nodiscard]] Rect body_at(const Vec& position, int half_width, int half_height);
[[nodiscard]] bool overlaps(const Rect& a, const Rect& b);
[[nodiscard]] bool is_free(const Rect& body);

constexpr int player_half_width = 6;
constexpr int player_half_height = 3;
constexpr int zombie_half_width = 6;
constexpr int zombie_half_height = 4;

}
