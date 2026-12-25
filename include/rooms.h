#pragma once

// Written by tools/convert_rooms.py from the original's levels/depths

namespace game
{

struct Rect
{
    int x;
    int y;
    int w;
    int h;
};

enum class Look : unsigned char
{
    arch,
    banner,
    barrel,
    block_moss,
    block_overgrown,
    block_stack,
    column_base,
    column_stump,
    crate,
    pillar_cross,
    pillar_vine,
    pots,
    rock_spire,
    rocks_pile,
    rocks_small,
    ruin_fern,
    sarcophagus,
    statue_niche,
    tablet,
    wall_broken,
    wall_niche,
};

struct Obstacle
{
    Look look;
    Rect footprint;
    int height;
    bool shoot_over;
};

constexpr Obstacle room_01_obstacles[] = {
    { Look::pillar_cross, { 120, 50, 24, 12 }, 48, false },
    { Look::pillar_vine, { 72, 50, 24, 12 }, 48, false },
    { Look::block_moss, { 148, 58, 24, 12 }, 19, true },
    { Look::banner, { 268, 54, 16, 8 }, 50, false },
    { Look::banner, { 36, 54, 16, 8 }, 50, false },
    { Look::sarcophagus, { 196, 110, 48, 16 }, 25, false },
    { Look::statue_niche, { 144, 130, 32, 12 }, 50, false },
    { Look::pillar_vine, { 224, 50, 24, 12 }, 48, false },
    { Look::sarcophagus, { 76, 110, 48, 16 }, 25, false },
    { Look::pillar_cross, { 176, 50, 24, 12 }, 48, false },
    { Look::barrel, { 200, 74, 16, 12 }, 26, false },
    { Look::barrel, { 100, 74, 16, 12 }, 26, false },
    { Look::crate, { 236, 62, 18, 12 }, 22, true },
    { Look::crate, { 236, 78, 18, 12 }, 22, true },
    { Look::crate, { 232, 94, 18, 12 }, 22, true },
    { Look::crate, { 176, 102, 18, 12 }, 22, true },
    { Look::crate, { 124, 102, 18, 12 }, 22, true },
    { Look::crate, { 64, 62, 18, 12 }, 22, true },
    { Look::crate, { 64, 78, 18, 12 }, 22, true },
    { Look::crate, { 68, 94, 18, 12 }, 22, true },
};

constexpr Obstacle room_02_obstacles[] = {
    { Look::column_base, { 224, 122, 20, 12 }, 21, true },
    { Look::column_base, { 44, 50, 20, 12 }, 21, true },
    { Look::column_stump, { 188, 50, 24, 12 }, 24, false },
    { Look::column_stump, { 72, 122, 24, 12 }, 24, false },
    { Look::column_stump, { 104, 50, 24, 12 }, 24, false },
    { Look::crate, { 280, 134, 18, 12 }, 22, true },
    { Look::crate, { 20, 38, 18, 12 }, 22, true },
    { Look::block_moss, { 252, 118, 24, 12 }, 19, true },
    { Look::block_moss, { 72, 54, 24, 12 }, 19, true },
    { Look::pillar_vine, { 220, 50, 24, 12 }, 48, false },
    { Look::pillar_vine, { 192, 122, 24, 12 }, 48, false },
    { Look::pillar_vine, { 104, 122, 24, 12 }, 48, false },
    { Look::pillar_vine, { 252, 50, 24, 12 }, 48, false },
    { Look::pillar_vine, { 40, 122, 24, 12 }, 48, false },
    { Look::barrel, { 116, 22, 16, 12 }, 26, false },
    { Look::block_overgrown, { 276, 22, 24, 12 }, 24, false },
    { Look::barrel, { 184, 146, 16, 12 }, 26, false },
    { Look::barrel, { 124, 138, 16, 12 }, 26, false },
    { Look::barrel, { 168, 122, 16, 12 }, 26, false },
};

constexpr Obstacle room_03_obstacles[] = {
    { Look::wall_broken, { 72, 102, 44, 16 }, 25, false },
    { Look::block_moss, { 36, 98, 24, 12 }, 19, true },
    { Look::sarcophagus, { 232, 118, 48, 16 }, 25, false },
    { Look::crate, { 248, 66, 18, 12 }, 22, true },
    { Look::crate, { 220, 66, 18, 12 }, 22, true },
    { Look::barrel, { 40, 118, 16, 12 }, 26, false },
    { Look::barrel, { 72, 130, 16, 12 }, 26, false },
    { Look::barrel, { 44, 142, 16, 12 }, 26, false },
    { Look::statue_niche, { 108, 38, 32, 12 }, 50, false },
    { Look::pillar_cross, { 36, 38, 24, 12 }, 48, false },
    { Look::pillar_cross, { 76, 38, 24, 12 }, 48, false },
    { Look::tablet, { 180, 130, 32, 12 }, 23, false },
    { Look::tablet, { 184, 102, 32, 12 }, 23, false },
    { Look::arch, { 184, 42, 32, 12 }, 24, false },
    { Look::arch, { 244, 42, 32, 12 }, 24, false },
};

constexpr Obstacle room_04_obstacles[] = {
    { Look::rocks_small, { 76, 94, 16, 8 }, 14, true },
    { Look::wall_niche, { 80, 54, 28, 12 }, 45, false },
    { Look::crate, { 52, 34, 18, 12 }, 22, true },
    { Look::wall_broken, { 112, 50, 44, 16 }, 25, false },
    { Look::crate, { 52, 130, 18, 12 }, 22, true },
    { Look::rocks_pile, { 68, 74, 24, 12 }, 18, true },
    { Look::pots, { 208, 50, 24, 12 }, 22, true },
    { Look::rocks_small, { 156, 118, 16, 8 }, 14, true },
    { Look::block_moss, { 132, 110, 24, 12 }, 19, true },
    { Look::block_moss, { 212, 70, 24, 12 }, 19, true },
    { Look::block_moss, { 160, 106, 24, 12 }, 19, true },
    { Look::column_base, { 164, 54, 20, 12 }, 21, true },
    { Look::column_base, { 212, 110, 20, 12 }, 21, true },
    { Look::block_stack, { 88, 106, 36, 16 }, 44, false },
    { Look::ruin_fern, { 208, 90, 28, 12 }, 26, false },
};

constexpr Obstacle room_05_obstacles[] = {
    { Look::rocks_pile, { 140, 114, 24, 12 }, 18, true },
    { Look::rocks_pile, { 204, 106, 24, 12 }, 18, true },
    { Look::wall_broken, { 112, 54, 44, 16 }, 25, false },
    { Look::rocks_small, { 168, 118, 16, 8 }, 14, true },
    { Look::block_moss, { 80, 102, 24, 12 }, 19, true },
    { Look::block_moss, { 160, 58, 24, 12 }, 19, true },
    { Look::block_moss, { 208, 78, 24, 12 }, 19, true },
    { Look::block_moss, { 212, 94, 24, 12 }, 19, true },
    { Look::column_base, { 208, 58, 20, 12 }, 21, true },
    { Look::banner, { 88, 54, 16, 8 }, 50, false },
    { Look::crate, { 48, 86, 18, 12 }, 22, true },
    { Look::tablet, { 100, 114, 32, 12 }, 23, false },
    { Look::ruin_fern, { 80, 66, 28, 12 }, 26, false },
    { Look::barrel, { 252, 38, 16, 12 }, 26, false },
    { Look::barrel, { 252, 134, 16, 12 }, 26, false },
};

constexpr Obstacle room_06_obstacles[] = {
    { Look::rock_spire, { 256, 130, 28, 12 }, 35, false },
    { Look::block_moss, { 148, 62, 24, 12 }, 19, true },
    { Look::tablet, { 68, 86, 32, 12 }, 23, false },
    { Look::tablet, { 224, 82, 32, 12 }, 23, false },
    { Look::sarcophagus, { 136, 110, 48, 16 }, 25, false },
    { Look::arch, { 180, 58, 32, 12 }, 24, false },
    { Look::arch, { 108, 58, 32, 12 }, 24, false },
    { Look::block_overgrown, { 224, 130, 24, 12 }, 24, false },
    { Look::crate, { 68, 142, 18, 12 }, 22, true },
    { Look::crate, { 40, 122, 18, 12 }, 22, true },
    { Look::barrel, { 248, 46, 16, 12 }, 26, false },
    { Look::barrel, { 272, 30, 16, 12 }, 26, false },
    { Look::pots, { 108, 110, 24, 12 }, 22, true },
    { Look::pots, { 188, 110, 24, 12 }, 22, true },
    { Look::ruin_fern, { 40, 42, 28, 12 }, 26, false },
};

constexpr Obstacle room_07_obstacles[] = {
    { Look::column_stump, { 132, 102, 24, 12 }, 24, false },
    { Look::column_stump, { 164, 62, 24, 12 }, 24, false },
    { Look::crate, { 116, 126, 18, 12 }, 22, true },
    { Look::crate, { 48, 118, 18, 12 }, 22, true },
    { Look::barrel, { 276, 42, 16, 12 }, 26, false },
    { Look::barrel, { 248, 26, 16, 12 }, 26, false },
    { Look::crate, { 92, 122, 18, 12 }, 22, true },
    { Look::column_base, { 72, 102, 20, 12 }, 21, true },
    { Look::column_base, { 168, 102, 20, 12 }, 21, true },
    { Look::column_base, { 200, 102, 20, 12 }, 21, true },
    { Look::column_base, { 232, 102, 20, 12 }, 21, true },
    { Look::column_stump, { 68, 62, 24, 12 }, 24, false },
    { Look::pillar_vine, { 100, 62, 24, 12 }, 48, false },
    { Look::pillar_vine, { 132, 62, 24, 12 }, 48, false },
    { Look::pillar_vine, { 228, 62, 24, 12 }, 48, false },
    { Look::pillar_vine, { 196, 62, 24, 12 }, 48, false },
};

struct RoomLayout
{
    const Obstacle* obstacles;
    int obstacle_count;
    int enemies;
};

constexpr RoomLayout room_layouts[] = {
    { room_01_obstacles, 20, 0 },
    { room_02_obstacles, 19, 2 },
    { room_03_obstacles, 15, 2 },
    { room_04_obstacles, 15, 5 },
    { room_05_obstacles, 15, 3 },
    { room_06_obstacles, 15, 3 },
    { room_07_obstacles, 16, 5 },
    { nullptr, 0, 0 },
};

constexpr int max_obstacles = 20;

}
