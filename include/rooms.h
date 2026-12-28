#pragma once

// Written by tools/convert_rooms.py from the original's levels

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
    chest,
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
    bool shoot_over;
};

constexpr Obstacle depths_room_01_obstacles[] = {
    { Look::pillar_cross, { 120, 50, 24, 12 }, false },
    { Look::pillar_vine, { 72, 50, 24, 12 }, false },
    { Look::block_moss, { 148, 58, 24, 12 }, true },
    { Look::banner, { 268, 54, 16, 8 }, false },
    { Look::banner, { 36, 54, 16, 8 }, false },
    { Look::sarcophagus, { 196, 110, 48, 16 }, false },
    { Look::statue_niche, { 144, 130, 32, 12 }, false },
    { Look::pillar_vine, { 224, 50, 24, 12 }, false },
    { Look::sarcophagus, { 76, 110, 48, 16 }, false },
    { Look::pillar_cross, { 176, 50, 24, 12 }, false },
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

constexpr Obstacle depths_room_02_obstacles[] = {
    { Look::column_base, { 224, 122, 20, 12 }, true },
    { Look::column_base, { 44, 50, 20, 12 }, true },
    { Look::column_stump, { 188, 50, 24, 12 }, false },
    { Look::column_stump, { 72, 122, 24, 12 }, false },
    { Look::column_stump, { 104, 50, 24, 12 }, false },
    { Look::crate, { 280, 134, 18, 12 }, true },
    { Look::crate, { 20, 38, 18, 12 }, true },
    { Look::block_moss, { 252, 118, 24, 12 }, true },
    { Look::block_moss, { 72, 54, 24, 12 }, true },
    { Look::pillar_vine, { 220, 50, 24, 12 }, false },
    { Look::pillar_vine, { 192, 122, 24, 12 }, false },
    { Look::pillar_vine, { 104, 122, 24, 12 }, false },
    { Look::pillar_vine, { 252, 50, 24, 12 }, false },
    { Look::pillar_vine, { 40, 122, 24, 12 }, false },
    { Look::barrel, { 116, 22, 16, 12 }, false },
    { Look::block_overgrown, { 276, 22, 24, 12 }, false },
    { Look::barrel, { 184, 146, 16, 12 }, false },
    { Look::barrel, { 124, 138, 16, 12 }, false },
    { Look::barrel, { 168, 122, 16, 12 }, false },
};

constexpr Obstacle depths_room_03_obstacles[] = {
    { Look::wall_broken, { 72, 102, 44, 16 }, false },
    { Look::block_moss, { 36, 98, 24, 12 }, true },
    { Look::sarcophagus, { 232, 118, 48, 16 }, false },
    { Look::crate, { 248, 66, 18, 12 }, true },
    { Look::crate, { 220, 66, 18, 12 }, true },
    { Look::barrel, { 40, 118, 16, 12 }, false },
    { Look::barrel, { 72, 130, 16, 12 }, false },
    { Look::barrel, { 44, 142, 16, 12 }, false },
    { Look::statue_niche, { 108, 38, 32, 12 }, false },
    { Look::pillar_cross, { 36, 38, 24, 12 }, false },
    { Look::pillar_cross, { 76, 38, 24, 12 }, false },
    { Look::tablet, { 180, 130, 32, 12 }, false },
    { Look::tablet, { 184, 102, 32, 12 }, false },
    { Look::arch, { 184, 42, 32, 12 }, false },
    { Look::arch, { 244, 42, 32, 12 }, false },
    { Look::chest, { 58, 22, 20, 14 }, true },
};

constexpr Obstacle depths_room_04_obstacles[] = {
    { Look::rocks_small, { 76, 94, 16, 8 }, true },
    { Look::wall_niche, { 80, 54, 28, 12 }, false },
    { Look::crate, { 52, 34, 18, 12 }, true },
    { Look::wall_broken, { 112, 50, 44, 16 }, false },
    { Look::crate, { 52, 130, 18, 12 }, true },
    { Look::rocks_pile, { 68, 74, 24, 12 }, true },
    { Look::pots, { 208, 50, 24, 12 }, true },
    { Look::rocks_small, { 156, 118, 16, 8 }, true },
    { Look::block_moss, { 132, 110, 24, 12 }, true },
    { Look::block_moss, { 212, 70, 24, 12 }, true },
    { Look::block_moss, { 160, 106, 24, 12 }, true },
    { Look::column_base, { 164, 54, 20, 12 }, true },
    { Look::column_base, { 212, 110, 20, 12 }, true },
    { Look::block_stack, { 88, 106, 36, 16 }, false },
    { Look::ruin_fern, { 208, 90, 28, 12 }, false },
};

constexpr Obstacle depths_room_05_obstacles[] = {
    { Look::rocks_pile, { 140, 114, 24, 12 }, true },
    { Look::rocks_pile, { 204, 106, 24, 12 }, true },
    { Look::wall_broken, { 112, 54, 44, 16 }, false },
    { Look::rocks_small, { 168, 118, 16, 8 }, true },
    { Look::block_moss, { 80, 102, 24, 12 }, true },
    { Look::block_moss, { 160, 58, 24, 12 }, true },
    { Look::block_moss, { 208, 78, 24, 12 }, true },
    { Look::block_moss, { 212, 94, 24, 12 }, true },
    { Look::column_base, { 208, 58, 20, 12 }, true },
    { Look::banner, { 88, 54, 16, 8 }, false },
    { Look::crate, { 48, 86, 18, 12 }, true },
    { Look::tablet, { 100, 114, 32, 12 }, false },
    { Look::ruin_fern, { 80, 66, 28, 12 }, false },
    { Look::barrel, { 252, 38, 16, 12 }, false },
    { Look::barrel, { 252, 134, 16, 12 }, false },
};

constexpr Obstacle depths_room_06_obstacles[] = {
    { Look::rock_spire, { 256, 130, 28, 12 }, false },
    { Look::block_moss, { 148, 62, 24, 12 }, true },
    { Look::tablet, { 68, 86, 32, 12 }, false },
    { Look::tablet, { 224, 82, 32, 12 }, false },
    { Look::sarcophagus, { 136, 110, 48, 16 }, false },
    { Look::arch, { 180, 58, 32, 12 }, false },
    { Look::arch, { 108, 58, 32, 12 }, false },
    { Look::block_overgrown, { 224, 130, 24, 12 }, false },
    { Look::crate, { 68, 142, 18, 12 }, true },
    { Look::crate, { 40, 122, 18, 12 }, true },
    { Look::barrel, { 248, 46, 16, 12 }, false },
    { Look::barrel, { 272, 30, 16, 12 }, false },
    { Look::pots, { 108, 110, 24, 12 }, true },
    { Look::pots, { 188, 110, 24, 12 }, true },
    { Look::ruin_fern, { 40, 42, 28, 12 }, false },
};

constexpr Obstacle depths_room_07_obstacles[] = {
    { Look::column_stump, { 132, 102, 24, 12 }, false },
    { Look::column_stump, { 164, 62, 24, 12 }, false },
    { Look::crate, { 116, 126, 18, 12 }, true },
    { Look::crate, { 48, 118, 18, 12 }, true },
    { Look::barrel, { 276, 50, 16, 12 }, false },
    { Look::barrel, { 240, 26, 16, 12 }, false },
    { Look::crate, { 92, 122, 18, 12 }, true },
    { Look::column_base, { 72, 102, 20, 12 }, true },
    { Look::column_base, { 168, 102, 20, 12 }, true },
    { Look::column_base, { 200, 102, 20, 12 }, true },
    { Look::column_base, { 232, 102, 20, 12 }, true },
    { Look::column_stump, { 68, 62, 24, 12 }, false },
    { Look::pillar_vine, { 100, 62, 24, 12 }, false },
    { Look::pillar_vine, { 132, 62, 24, 12 }, false },
    { Look::pillar_vine, { 228, 62, 24, 12 }, false },
    { Look::pillar_vine, { 196, 62, 24, 12 }, false },
    { Look::chest, { 274, 22, 20, 14 }, true },
};

constexpr Obstacle cistern_room_01_obstacles[] = {
    { Look::wall_broken, { 60, 46, 44, 16 }, false },
    { Look::tablet, { 108, 46, 32, 12 }, false },
    { Look::wall_niche, { 112, 62, 28, 12 }, false },
    { Look::ruin_fern, { 112, 78, 28, 12 }, false },
    { Look::rock_spire, { 112, 98, 28, 12 }, false },
    { Look::wall_broken, { 216, 122, 44, 16 }, false },
    { Look::statue_niche, { 180, 70, 32, 12 }, false },
    { Look::rock_spire, { 180, 106, 28, 12 }, false },
    { Look::wall_niche, { 180, 122, 28, 12 }, false },
    { Look::ruin_fern, { 180, 86, 28, 12 }, false },
    { Look::pots, { 228, 50, 24, 12 }, true },
    { Look::pots, { 68, 122, 24, 12 }, true },
    { Look::crate, { 80, 70, 18, 12 }, true },
    { Look::crate, { 224, 102, 18, 12 }, true },
    { Look::barrel, { 32, 62, 16, 12 }, false },
    { Look::barrel, { 268, 106, 16, 12 }, false },
};

constexpr Obstacle cistern_room_02_obstacles[] = {
    { Look::sarcophagus, { 136, 86, 48, 16 }, false },
    { Look::wall_niche, { 132, 74, 28, 12 }, false },
    { Look::wall_niche, { 160, 74, 28, 12 }, false },
    { Look::column_base, { 80, 86, 20, 12 }, true },
    { Look::column_base, { 220, 86, 20, 12 }, true },
    { Look::crate, { 72, 50, 18, 12 }, true },
    { Look::crate, { 232, 50, 18, 12 }, true },
    { Look::crate, { 72, 126, 18, 12 }, true },
    { Look::crate, { 232, 126, 18, 12 }, true },
    { Look::barrel, { 112, 50, 16, 12 }, false },
    { Look::barrel, { 188, 126, 16, 12 }, false },
};

constexpr Obstacle cistern_room_03_obstacles[] = {
    { Look::pillar_cross, { 196, 118, 24, 12 }, false },
    { Look::block_moss, { 164, 118, 24, 12 }, true },
    { Look::pillar_cross, { 164, 58, 24, 12 }, false },
    { Look::pillar_cross, { 196, 58, 24, 12 }, false },
    { Look::pillar_cross, { 132, 58, 24, 12 }, false },
    { Look::pillar_cross, { 100, 58, 24, 12 }, false },
    { Look::pillar_cross, { 132, 118, 24, 12 }, false },
    { Look::pillar_cross, { 100, 118, 24, 12 }, false },
    { Look::crate, { 96, 74, 18, 12 }, true },
    { Look::crate, { 96, 90, 18, 12 }, true },
    { Look::crate, { 96, 106, 18, 12 }, true },
    { Look::pots, { 64, 50, 24, 12 }, true },
    { Look::rocks_pile, { 228, 106, 24, 12 }, true },
    { Look::crate, { 256, 54, 18, 12 }, true },
    { Look::crate, { 232, 54, 18, 12 }, true },
    { Look::barrel, { 248, 26, 16, 12 }, false },
    { Look::barrel, { 276, 26, 16, 12 }, false },
    { Look::chest, { 38, 127, 20, 14 }, true },
};

constexpr Obstacle cistern_room_04_obstacles[] = {
    { Look::tablet, { 176, 46, 32, 12 }, false },
    { Look::wall_broken, { 212, 46, 44, 16 }, false },
    { Look::arch, { 176, 62, 32, 12 }, false },
    { Look::statue_niche, { 176, 78, 32, 12 }, false },
    { Look::tablet, { 176, 98, 32, 12 }, false },
    { Look::arch, { 112, 126, 32, 12 }, false },
    { Look::wall_broken, { 64, 122, 44, 16 }, false },
    { Look::tablet, { 112, 110, 32, 12 }, false },
    { Look::arch, { 112, 94, 32, 12 }, false },
    { Look::statue_niche, { 112, 74, 32, 12 }, false },
    { Look::rocks_small, { 56, 50, 16, 8 }, true },
    { Look::rocks_small, { 248, 126, 16, 8 }, true },
    { Look::crate, { 224, 70, 18, 12 }, true },
    { Look::crate, { 80, 102, 18, 12 }, true },
    { Look::barrel, { 264, 62, 16, 12 }, false },
    { Look::barrel, { 36, 110, 16, 12 }, false },
};

constexpr Obstacle cistern_room_05_obstacles[] = {
    { Look::tablet, { 100, 86, 32, 12 }, false },
    { Look::sarcophagus, { 136, 82, 48, 16 }, false },
    { Look::tablet, { 188, 86, 32, 12 }, false },
    { Look::pots, { 76, 50, 24, 12 }, true },
    { Look::pots, { 220, 118, 24, 12 }, true },
    { Look::crate, { 52, 86, 18, 12 }, true },
    { Look::crate, { 252, 86, 18, 12 }, true },
    { Look::barrel, { 116, 122, 16, 12 }, false },
    { Look::barrel, { 184, 54, 16, 12 }, false },
};

constexpr Obstacle cistern_room_06_obstacles[] = {
    { Look::pillar_cross, { 100, 22, 24, 12 }, false },
    { Look::pillar_vine, { 100, 38, 24, 12 }, false },
    { Look::column_stump, { 100, 54, 24, 12 }, false },
    { Look::crate, { 104, 70, 18, 12 }, true },
    { Look::crate, { 104, 90, 18, 12 }, true },
    { Look::block_overgrown, { 100, 106, 24, 12 }, false },
    { Look::pillar_cross, { 100, 122, 24, 12 }, false },
    { Look::pots, { 220, 54, 24, 12 }, true },
    { Look::column_base, { 236, 118, 20, 12 }, true },
    { Look::barrel, { 196, 54, 16, 12 }, false },
    { Look::barrel, { 196, 118, 16, 12 }, false },
    { Look::crate, { 260, 50, 18, 12 }, true },
    { Look::crate, { 56, 118, 18, 12 }, true },
    { Look::barrel, { 56, 62, 16, 12 }, false },
};

constexpr Obstacle cistern_room_07_obstacles[] = {
    { Look::wall_broken, { 52, 54, 44, 16 }, false },
    { Look::wall_broken, { 224, 54, 44, 16 }, false },
    { Look::statue_niche, { 112, 86, 32, 12 }, false },
    { Look::statue_niche, { 176, 86, 32, 12 }, false },
    { Look::wall_broken, { 52, 118, 44, 16 }, false },
    { Look::wall_broken, { 224, 118, 44, 16 }, false },
    { Look::rocks_small, { 152, 62, 16, 8 }, true },
    { Look::rocks_small, { 152, 114, 16, 8 }, true },
    { Look::crate, { 88, 34, 18, 12 }, true },
    { Look::crate, { 216, 134, 18, 12 }, true },
    { Look::barrel, { 28, 50, 16, 12 }, false },
    { Look::barrel, { 272, 126, 16, 12 }, false },
};

constexpr Obstacle cistern_room_08_obstacles[] = {
    { Look::statue_niche, { 124, 70, 32, 12 }, false },
    { Look::block_stack, { 160, 66, 36, 16 }, false },
    { Look::arch, { 116, 90, 32, 12 }, false },
    { Look::tablet, { 152, 90, 32, 12 }, false },
    { Look::wall_niche, { 188, 90, 28, 12 }, false },
    { Look::wall_niche, { 136, 110, 28, 12 }, false },
    { Look::ruin_fern, { 168, 110, 28, 12 }, false },
    { Look::rocks_small, { 84, 90, 16, 8 }, true },
    { Look::rocks_small, { 228, 74, 16, 8 }, true },
    { Look::crate, { 92, 46, 18, 12 }, true },
    { Look::crate, { 212, 122, 18, 12 }, true },
    { Look::crate, { 80, 126, 18, 12 }, true },
    { Look::barrel, { 212, 46, 16, 12 }, false },
    { Look::barrel, { 252, 110, 16, 12 }, false },
    { Look::chest, { 34, 33, 20, 14 }, true },
};

constexpr Obstacle cistern_room_09_obstacles[] = {
    { Look::wall_broken, { 136, 74, 44, 16 }, false },
    { Look::sarcophagus, { 136, 90, 48, 16 }, false },
    { Look::block_moss, { 72, 78, 24, 12 }, true },
    { Look::block_moss, { 224, 78, 24, 12 }, true },
    { Look::crate, { 88, 46, 18, 12 }, true },
    { Look::crate, { 216, 46, 18, 12 }, true },
    { Look::crate, { 88, 122, 18, 12 }, true },
    { Look::crate, { 216, 122, 18, 12 }, true },
    { Look::barrel, { 120, 50, 16, 12 }, false },
    { Look::barrel, { 180, 118, 16, 12 }, false },
    { Look::block_moss, { 72, 94, 24, 12 }, true },
    { Look::block_moss, { 224, 94, 24, 12 }, true },
    { Look::crate, { 64, 46, 18, 12 }, true },
    { Look::crate, { 240, 46, 18, 12 }, true },
    { Look::crate, { 64, 122, 18, 12 }, true },
    { Look::crate, { 240, 122, 18, 12 }, true },
    { Look::barrel, { 180, 50, 16, 12 }, false },
    { Look::barrel, { 120, 118, 16, 12 }, false },
};

constexpr Obstacle crypt_room_01_obstacles[] = {
    { Look::pillar_cross, { 68, 50, 24, 12 }, false },
    { Look::pillar_cross, { 228, 118, 24, 12 }, false },
    { Look::pots, { 228, 50, 24, 12 }, true },
    { Look::pots, { 68, 118, 24, 12 }, true },
    { Look::crate, { 108, 46, 18, 12 }, true },
    { Look::crate, { 196, 46, 18, 12 }, true },
    { Look::crate, { 108, 126, 18, 12 }, true },
    { Look::crate, { 196, 126, 18, 12 }, true },
    { Look::crate, { 52, 86, 18, 12 }, true },
    { Look::crate, { 252, 86, 18, 12 }, true },
    { Look::crate, { 128, 66, 18, 12 }, true },
    { Look::crate, { 172, 102, 18, 12 }, true },
    { Look::barrel, { 88, 86, 16, 12 }, false },
    { Look::barrel, { 212, 86, 16, 12 }, false },
};

constexpr Obstacle crypt_room_02_obstacles[] = {
    { Look::pillar_cross, { 84, 46, 24, 12 }, false },
    { Look::column_stump, { 84, 66, 24, 12 }, false },
    { Look::pillar_vine, { 84, 86, 24, 12 }, false },
    { Look::block_overgrown, { 84, 106, 24, 12 }, false },
    { Look::pillar_cross, { 84, 126, 24, 12 }, false },
    { Look::pillar_vine, { 212, 46, 24, 12 }, false },
    { Look::block_overgrown, { 212, 66, 24, 12 }, false },
    { Look::pillar_cross, { 212, 86, 24, 12 }, false },
    { Look::column_stump, { 212, 106, 24, 12 }, false },
    { Look::pillar_vine, { 212, 126, 24, 12 }, false },
    { Look::crate, { 48, 50, 18, 12 }, true },
    { Look::crate, { 120, 50, 18, 12 }, true },
    { Look::crate, { 180, 118, 18, 12 }, true },
    { Look::crate, { 252, 118, 18, 12 }, true },
    { Look::barrel, { 124, 118, 16, 12 }, false },
    { Look::column_base, { 176, 50, 20, 12 }, true },
};

constexpr Obstacle crypt_room_03_obstacles[] = {
    { Look::pillar_cross, { 88, 22, 24, 12 }, false },
    { Look::block_overgrown, { 88, 38, 24, 12 }, false },
    { Look::pillar_vine, { 88, 54, 24, 12 }, false },
    { Look::column_stump, { 88, 70, 24, 12 }, false },
    { Look::pillar_cross, { 88, 86, 24, 12 }, false },
    { Look::pillar_vine, { 88, 102, 24, 12 }, false },
    { Look::block_overgrown, { 88, 118, 24, 12 }, false },
    { Look::column_stump, { 208, 146, 24, 12 }, false },
    { Look::pillar_vine, { 208, 130, 24, 12 }, false },
    { Look::pillar_cross, { 208, 114, 24, 12 }, false },
    { Look::block_overgrown, { 208, 98, 24, 12 }, false },
    { Look::column_stump, { 208, 82, 24, 12 }, false },
    { Look::pillar_cross, { 208, 66, 24, 12 }, false },
    { Look::pillar_vine, { 208, 50, 24, 12 }, false },
    { Look::pots, { 120, 50, 24, 12 }, true },
    { Look::pots, { 176, 118, 24, 12 }, true },
    { Look::crate, { 48, 50, 18, 12 }, true },
    { Look::crate, { 252, 114, 18, 12 }, true },
    { Look::crate, { 120, 118, 18, 12 }, true },
    { Look::crate, { 180, 50, 18, 12 }, true },
    { Look::barrel, { 132, 94, 16, 12 }, false },
    { Look::barrel, { 260, 42, 16, 12 }, false },
};

constexpr Obstacle crypt_room_04_obstacles[] = {
    { Look::arch, { 60, 62, 32, 12 }, false },
    { Look::arch, { 228, 110, 32, 12 }, false },
    { Look::rocks_small, { 236, 58, 16, 8 }, true },
    { Look::rocks_small, { 68, 118, 16, 8 }, true },
    { Look::crate, { 112, 58, 18, 12 }, true },
    { Look::crate, { 136, 58, 18, 12 }, true },
    { Look::crate, { 168, 122, 18, 12 }, true },
    { Look::crate, { 192, 122, 18, 12 }, true },
    { Look::crate, { 100, 90, 18, 12 }, true },
    { Look::crate, { 204, 90, 18, 12 }, true },
    { Look::barrel, { 80, 34, 16, 12 }, false },
    { Look::barrel, { 220, 138, 16, 12 }, false },
};

constexpr Obstacle crypt_room_05_obstacles[] = {
    { Look::pillar_vine, { 72, 46, 24, 12 }, false },
    { Look::pillar_cross, { 72, 66, 24, 12 }, false },
    { Look::column_stump, { 72, 86, 24, 12 }, false },
    { Look::pillar_vine, { 72, 106, 24, 12 }, false },
    { Look::block_overgrown, { 72, 126, 24, 12 }, false },
    { Look::pillar_cross, { 148, 50, 24, 12 }, false },
    { Look::block_overgrown, { 148, 70, 24, 12 }, false },
    { Look::pillar_vine, { 148, 90, 24, 12 }, false },
    { Look::column_stump, { 148, 110, 24, 12 }, false },
    { Look::column_stump, { 224, 46, 24, 12 }, false },
    { Look::pillar_vine, { 224, 66, 24, 12 }, false },
    { Look::pillar_cross, { 224, 86, 24, 12 }, false },
    { Look::block_overgrown, { 224, 106, 24, 12 }, false },
    { Look::crate, { 108, 50, 18, 12 }, true },
    { Look::crate, { 188, 110, 18, 12 }, true },
    { Look::crate, { 36, 118, 18, 12 }, true },
    { Look::barrel, { 108, 118, 16, 12 }, false },
    { Look::pots, { 188, 50, 24, 12 }, true },
    { Look::chest, { 246, 123, 20, 14 }, true },
};

constexpr Obstacle crypt_room_06_obstacles[] = {
    { Look::sarcophagus, { 20, 54, 48, 16 }, false },
    { Look::wall_broken, { 72, 54, 44, 16 }, false },
    { Look::sarcophagus, { 120, 54, 48, 16 }, false },
    { Look::arch, { 172, 54, 32, 12 }, false },
    { Look::statue_niche, { 208, 54, 32, 12 }, false },
    { Look::tablet, { 244, 54, 32, 12 }, false },
    { Look::tablet, { 44, 114, 32, 12 }, false },
    { Look::arch, { 80, 114, 32, 12 }, false },
    { Look::statue_niche, { 116, 114, 32, 12 }, false },
    { Look::wall_broken, { 152, 110, 44, 16 }, false },
    { Look::sarcophagus, { 200, 110, 48, 16 }, false },
    { Look::sarcophagus, { 252, 110, 48, 16 }, false },
    { Look::crate, { 56, 74, 18, 12 }, true },
    { Look::crate, { 244, 94, 18, 12 }, true },
    { Look::barrel, { 116, 74, 16, 12 }, false },
    { Look::barrel, { 192, 94, 16, 12 }, false },
};

constexpr Obstacle crypt_room_07_obstacles[] = {
    { Look::banner, { 76, 50, 16, 8 }, false },
    { Look::banner, { 228, 50, 16, 8 }, false },
    { Look::banner, { 76, 126, 16, 8 }, false },
    { Look::banner, { 228, 126, 16, 8 }, false },
    { Look::crate, { 116, 50, 18, 12 }, true },
    { Look::crate, { 188, 50, 18, 12 }, true },
    { Look::crate, { 60, 86, 18, 12 }, true },
    { Look::crate, { 244, 86, 18, 12 }, true },
    { Look::crate, { 116, 126, 18, 12 }, true },
    { Look::crate, { 188, 126, 18, 12 }, true },
    { Look::crate, { 140, 86, 18, 12 }, true },
    { Look::crate, { 164, 86, 18, 12 }, true },
    { Look::barrel, { 96, 86, 16, 12 }, false },
    { Look::barrel, { 204, 86, 16, 12 }, false },
};

constexpr Obstacle crypt_room_08_obstacles[] = {
    { Look::pillar_vine, { 100, 46, 24, 12 }, false },
    { Look::pillar_cross, { 100, 66, 24, 12 }, false },
    { Look::column_stump, { 100, 86, 24, 12 }, false },
    { Look::block_overgrown, { 100, 106, 24, 12 }, false },
    { Look::pillar_vine, { 100, 126, 24, 12 }, false },
    { Look::pillar_cross, { 196, 46, 24, 12 }, false },
    { Look::block_overgrown, { 196, 66, 24, 12 }, false },
    { Look::pillar_vine, { 196, 86, 24, 12 }, false },
    { Look::column_stump, { 196, 106, 24, 12 }, false },
    { Look::pillar_cross, { 196, 126, 24, 12 }, false },
    { Look::pots, { 52, 62, 24, 12 }, true },
    { Look::pots, { 244, 106, 24, 12 }, true },
    { Look::crate, { 60, 98, 18, 12 }, true },
    { Look::crate, { 232, 50, 18, 12 }, true },
    { Look::crate, { 128, 50, 18, 12 }, true },
    { Look::crate, { 148, 114, 18, 12 }, true },
    { Look::barrel, { 56, 34, 16, 12 }, false },
    { Look::barrel, { 244, 134, 16, 12 }, false },
    { Look::chest, { 150, 85, 20, 14 }, true },
};

constexpr Obstacle crypt_room_09_obstacles[] = {
    { Look::pillar_vine, { 108, 66, 24, 12 }, false },
    { Look::column_stump, { 108, 82, 24, 12 }, false },
    { Look::pillar_cross, { 108, 98, 24, 12 }, false },
    { Look::block_overgrown, { 108, 114, 24, 12 }, false },
    { Look::pillar_vine, { 108, 130, 24, 12 }, false },
    { Look::column_stump, { 108, 146, 24, 12 }, false },
    { Look::pillar_cross, { 188, 22, 24, 12 }, false },
    { Look::pillar_vine, { 188, 38, 24, 12 }, false },
    { Look::block_overgrown, { 188, 54, 24, 12 }, false },
    { Look::column_stump, { 188, 70, 24, 12 }, false },
    { Look::pillar_cross, { 188, 86, 24, 12 }, false },
    { Look::pillar_vine, { 188, 102, 24, 12 }, false },
    { Look::pots, { 48, 50, 24, 12 }, true },
    { Look::pots, { 224, 70, 24, 12 }, true },
    { Look::crate, { 52, 122, 18, 12 }, true },
    { Look::crate, { 144, 54, 18, 12 }, true },
    { Look::crate, { 228, 134, 18, 12 }, true },
    { Look::barrel, { 60, 90, 16, 12 }, false },
    { Look::barrel, { 240, 50, 16, 12 }, false },
    { Look::chest, { 258, 127, 20, 14 }, true },
};

constexpr Obstacle threshold_room_01_obstacles[] = {
    { Look::column_stump, { 64, 50, 24, 12 }, false },
    { Look::block_overgrown, { 232, 50, 24, 12 }, false },
    { Look::block_overgrown, { 64, 118, 24, 12 }, false },
    { Look::column_stump, { 232, 118, 24, 12 }, false },
    { Look::crate, { 108, 58, 18, 12 }, true },
    { Look::crate, { 196, 58, 18, 12 }, true },
    { Look::crate, { 108, 114, 18, 12 }, true },
    { Look::crate, { 196, 114, 18, 12 }, true },
    { Look::barrel, { 124, 86, 16, 12 }, false },
    { Look::barrel, { 176, 86, 16, 12 }, false },
    { Look::crate, { 84, 82, 18, 12 }, true },
    { Look::crate, { 216, 90, 18, 12 }, true },
    { Look::crate, { 100, 138, 18, 12 }, true },
    { Look::crate, { 200, 30, 18, 12 }, true },
    { Look::barrel, { 80, 30, 16, 12 }, false },
    { Look::barrel, { 220, 134, 16, 12 }, false },
};

constexpr Obstacle threshold_room_02_obstacles[] = {
    { Look::sarcophagus, { 136, 82, 48, 16 }, false },
    { Look::rocks_small, { 84, 90, 16, 8 }, true },
    { Look::rocks_small, { 220, 90, 16, 8 }, true },
    { Look::crate, { 44, 42, 18, 12 }, true },
    { Look::crate, { 260, 42, 18, 12 }, true },
    { Look::crate, { 44, 134, 18, 12 }, true },
    { Look::crate, { 260, 134, 18, 12 }, true },
};

constexpr Obstacle threshold_room_03_obstacles[] = {
    { Look::tablet, { 144, 50, 32, 12 }, false },
    { Look::tablet, { 144, 118, 32, 12 }, false },
    { Look::rocks_pile, { 64, 54, 24, 12 }, true },
    { Look::rocks_pile, { 228, 114, 24, 12 }, true },
    { Look::crate, { 100, 90, 18, 12 }, true },
    { Look::barrel, { 72, 122, 16, 12 }, false },
    { Look::barrel, { 224, 50, 16, 12 }, false },
    { Look::chest, { 266, 43, 20, 14 }, true },
};

constexpr Obstacle threshold_room_04_obstacles[] = {
    { Look::rock_spire, { 56, 46, 28, 12 }, false },
    { Look::rock_spire, { 236, 118, 28, 12 }, false },
    { Look::block_stack, { 236, 46, 36, 16 }, false },
    { Look::block_stack, { 48, 114, 36, 16 }, false },
    { Look::crate, { 116, 66, 18, 12 }, true },
    { Look::crate, { 184, 106, 18, 12 }, true },
    { Look::barrel, { 120, 118, 16, 12 }, false },
    { Look::barrel, { 180, 54, 16, 12 }, false },
    { Look::crate, { 76, 82, 18, 12 }, true },
    { Look::crate, { 116, 98, 18, 12 }, true },
    { Look::crate, { 200, 74, 18, 12 }, true },
    { Look::crate, { 92, 138, 18, 12 }, true },
    { Look::barrel, { 204, 134, 16, 12 }, false },
    { Look::barrel, { 128, 82, 16, 12 }, false },
};

constexpr Obstacle threshold_room_05_obstacles[] = {
    { Look::column_stump, { 148, 50, 24, 12 }, false },
    { Look::block_overgrown, { 148, 66, 24, 12 }, false },
    { Look::column_stump, { 148, 118, 24, 12 }, false },
    { Look::block_moss, { 68, 90, 24, 12 }, true },
    { Look::block_moss, { 228, 90, 24, 12 }, true },
    { Look::barrel, { 96, 50, 16, 12 }, false },
    { Look::barrel, { 204, 126, 16, 12 }, false },
};

constexpr Obstacle threshold_room_06_obstacles[] = {
    { Look::block_stack, { 124, 78, 36, 16 }, false },
    { Look::block_stack, { 164, 94, 36, 16 }, false },
    { Look::rocks_pile, { 64, 62, 24, 12 }, true },
    { Look::rocks_pile, { 232, 110, 24, 12 }, true },
    { Look::crate, { 56, 118, 18, 12 }, true },
    { Look::crate, { 248, 50, 18, 12 }, true },
    { Look::barrel, { 92, 90, 16, 12 }, false },
    { Look::barrel, { 216, 66, 16, 12 }, false },
};

constexpr Obstacle threshold_room_07_obstacles[] = {
    { Look::rocks_pile, { 52, 42, 24, 12 }, true },
    { Look::rocks_pile, { 244, 42, 24, 12 }, true },
    { Look::rocks_pile, { 52, 130, 24, 12 }, true },
    { Look::rocks_pile, { 244, 130, 24, 12 }, true },
    { Look::column_stump, { 100, 86, 24, 12 }, false },
    { Look::column_stump, { 196, 86, 24, 12 }, false },
    { Look::crate, { 144, 58, 18, 12 }, true },
    { Look::crate, { 160, 118, 18, 12 }, true },
    { Look::barrel, { 64, 86, 16, 12 }, false },
    { Look::barrel, { 236, 86, 16, 12 }, false },
    { Look::crate, { 100, 50, 18, 12 }, true },
    { Look::crate, { 200, 122, 18, 12 }, true },
    { Look::crate, { 192, 54, 18, 12 }, true },
    { Look::crate, { 108, 118, 18, 12 }, true },
    { Look::barrel, { 152, 86, 16, 12 }, false },
    { Look::barrel, { 52, 62, 16, 12 }, false },
};

constexpr Obstacle threshold_room_08_obstacles[] = {
    { Look::column_stump, { 148, 54, 24, 12 }, false },
    { Look::column_stump, { 148, 110, 24, 12 }, false },
    { Look::wall_broken, { 60, 54, 44, 16 }, false },
    { Look::rocks_pile, { 228, 122, 24, 12 }, true },
    { Look::barrel, { 88, 118, 16, 12 }, false },
    { Look::barrel, { 220, 50, 16, 12 }, false },
    { Look::chest, { 150, 81, 20, 14 }, true },
};

constexpr Obstacle threshold_room_09_obstacles[] = {
    { Look::rock_spire, { 148, 66, 28, 12 }, false },
    { Look::wall_broken, { 140, 82, 44, 16 }, false },
    { Look::rock_spire, { 148, 102, 28, 12 }, false },
    { Look::block_moss, { 76, 90, 24, 12 }, true },
    { Look::block_moss, { 224, 62, 24, 12 }, true },
    { Look::crate, { 88, 50, 18, 12 }, true },
    { Look::crate, { 204, 122, 18, 12 }, true },
    { Look::crate, { 56, 126, 18, 12 }, true },
    { Look::barrel, { 216, 94, 16, 12 }, false },
    { Look::chest, { 262, 81, 20, 14 }, true },
};

constexpr Obstacle threshold_room_10_obstacles[] = {
    { Look::block_stack, { 88, 82, 36, 16 }, false },
    { Look::block_stack, { 196, 82, 36, 16 }, false },
    { Look::crate, { 140, 54, 18, 12 }, true },
    { Look::crate, { 164, 118, 18, 12 }, true },
    { Look::barrel, { 52, 50, 16, 12 }, false },
    { Look::barrel, { 248, 122, 16, 12 }, false },
    { Look::crate, { 88, 46, 18, 12 }, true },
    { Look::crate, { 212, 118, 18, 12 }, true },
    { Look::crate, { 108, 118, 18, 12 }, true },
    { Look::crate, { 196, 50, 18, 12 }, true },
    { Look::crate, { 144, 86, 18, 12 }, true },
    { Look::crate, { 236, 50, 18, 12 }, true },
    { Look::barrel, { 64, 126, 16, 12 }, false },
    { Look::barrel, { 168, 86, 16, 12 }, false },
};

struct RoomLayout
{
    const Obstacle* obstacles;
    int obstacle_count;
    int enemies;
    int chest;                                     // the obstacle that is one, -1 for none
    bool item;
    int level;                                     // the floor it belongs to
};

constexpr int level_count = 4;

constexpr RoomLayout room_layouts[] = {
    { depths_room_01_obstacles, 20, 2, -1, false, 0 },
    { depths_room_02_obstacles, 19, 2, -1, false, 0 },
    { depths_room_03_obstacles, 16, 2, 15, false, 0 },
    { depths_room_04_obstacles, 15, 3, -1, false, 0 },
    { depths_room_05_obstacles, 15, 2, -1, true, 0 },
    { depths_room_06_obstacles, 15, 2, -1, true, 0 },
    { depths_room_07_obstacles, 17, 3, 16, false, 0 },
    { cistern_room_01_obstacles, 16, 2, -1, false, 1 },
    { cistern_room_02_obstacles, 11, 2, -1, false, 1 },
    { cistern_room_03_obstacles, 18, 2, 17, false, 1 },
    { cistern_room_04_obstacles, 16, 2, -1, true, 1 },
    { cistern_room_05_obstacles, 9, 2, -1, false, 1 },
    { cistern_room_06_obstacles, 14, 2, -1, true, 1 },
    { cistern_room_07_obstacles, 12, 3, -1, false, 1 },
    { cistern_room_08_obstacles, 15, 2, 14, false, 1 },
    { cistern_room_09_obstacles, 18, 2, -1, false, 1 },
    { crypt_room_01_obstacles, 14, 2, -1, false, 2 },
    { crypt_room_02_obstacles, 16, 2, -1, true, 2 },
    { crypt_room_03_obstacles, 22, 2, -1, false, 2 },
    { crypt_room_04_obstacles, 12, 2, -1, true, 2 },
    { crypt_room_05_obstacles, 19, 2, 18, false, 2 },
    { crypt_room_06_obstacles, 16, 3, -1, false, 2 },
    { crypt_room_07_obstacles, 14, 2, -1, false, 2 },
    { crypt_room_08_obstacles, 19, 3, 18, false, 2 },
    { crypt_room_09_obstacles, 20, 3, 19, false, 2 },
    { threshold_room_01_obstacles, 16, 2, -1, false, 3 },
    { threshold_room_02_obstacles, 7, 2, -1, false, 3 },
    { threshold_room_03_obstacles, 8, 2, 7, false, 3 },
    { threshold_room_04_obstacles, 14, 3, -1, true, 3 },
    { threshold_room_05_obstacles, 7, 3, -1, true, 3 },
    { threshold_room_06_obstacles, 8, 2, -1, false, 3 },
    { threshold_room_07_obstacles, 16, 2, -1, false, 3 },
    { threshold_room_08_obstacles, 7, 2, 6, false, 3 },
    { threshold_room_09_obstacles, 10, 2, 9, false, 3 },
    { threshold_room_10_obstacles, 14, 2, -1, false, 3 },
    { nullptr, 0, 0, -1, false, 4 },
};

constexpr int max_obstacles = 22;

}
