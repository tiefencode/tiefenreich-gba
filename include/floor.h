#pragma once

#include "items.h"
#include "rooms.h"

namespace game
{

struct Vec
{
    int x = 0;
    int y = 0;
};

class Random
{
public:
    explicit Random(unsigned seed) : _state(seed ? seed : 1) {}

    // An even draw from 0 to count - 1
    [[nodiscard]] int draw(int count);

private:
    unsigned _state;
};

enum class Side : unsigned char { up, right, down, left };

[[nodiscard]] Side opposite(Side side);
[[nodiscard]] Vec outwards(Side side);

enum class PickupKind : unsigned char { none, half_heart, heart, key, crystal, item,
                                       speed_book, range_book, damage_book, rate_book, herbs, glass_ball, cross };

constexpr int use_count = int(PickupKind::cross) - int(PickupKind::item);

[[nodiscard]] constexpr bool is_use(PickupKind kind)
{
    return kind > PickupKind::item;
}

// An item or a one-use item, which has no Item
struct Find
{
    PickupKind kind;
    Item item = Item();
};

// In the order of their German names, for the debug menu
constexpr Find finds_by_name[] = {
    { PickupKind::item, Item::frog }, { PickupKind::item, Item::needle }, { PickupKind::item, Item::evil_spell },
    { PickupKind::item, Item::package }, { PickupKind::item, Item::dartboard },
    { PickupKind::item, Item::dried_meat }, { PickupKind::item, Item::snake },
    { PickupKind::item, Item::map }, { PickupKind::item, Item::stew },
    { PickupKind::item, Item::rotten_egg }, { PickupKind::item, Item::feather }, { PickupKind::item, Item::arrow }, { PickupKind::glass_ball },
    { PickupKind::item, Item::eye }, { PickupKind::item, Item::fire_beetle }, { PickupKind::herbs }, { PickupKind::item, Item::lantern },
    { PickupKind::item, Item::ball }, { PickupKind::item, Item::evergreen }, { PickupKind::item, Item::chestnut }, { PickupKind::item, Item::goblin_juice }, { PickupKind::cross }, { PickupKind::item, Item::ham },
    { PickupKind::item, Item::ferry_coin }, { PickupKind::item, Item::music_box }, { PickupKind::item, Item::plague_bag }, { PickupKind::item, Item::bread },
    { PickupKind::item, Item::key_ring }, { PickupKind::item, Item::ring }, { PickupKind::item, Item::sneakers },
    { PickupKind::item, Item::skunk }, { PickupKind::item, Item::belladonna }, { PickupKind::item, Item::game_box }, { PickupKind::item, Item::wine_barrel }, { PickupKind::item, Item::eel },
    { PickupKind::item, Item::wasp_nest }, { PickupKind::item, Item::bean }, { PickupKind::range_book }, { PickupKind::speed_book }, { PickupKind::rate_book }, { PickupKind::damage_book },
    { PickupKind::item, Item::box },
};
constexpr int find_count = item_count + use_count;
static_assert(sizeof(finds_by_name) / sizeof(finds_by_name[0]) == find_count);

struct Pickup
{
    PickupKind kind;
    Item item;
    Vec position;
};

enum class Chest : unsigned char { none, closed, locked, open, locked_open };

// A room's reward and either its item, up to two things from its chest or three from a box found as its item
constexpr int max_loot = 4;

struct Room
{
    int layout;                                    // in room_layouts
    int x;                                         // on the floor, in rooms
    int y;
    int next[4];                                   // the rooms behind its doors by side, -1 for none
    bool locked;                                   // its door, seen from its neighbour
    bool visited;
    bool cleared;
    Chest chest;
    Pickup loot[max_loot];
};

constexpr int layout_count = sizeof(room_layouts) / sizeof(room_layouts[0]);
constexpr int start_layout = 0;
constexpr int boss_layout = layout_count - 1;

constexpr int room_count = 10;                     // of the largest floor
constexpr int start_room = 0;
constexpr int floor_width = 6;
constexpr int floor_height = 4;

struct Floor
{
    Room rooms[room_count];
    int count;                                     // of its rooms, the others are unused
    int boss;                                      // the boss room
    Side exit;                                     // of the boss room
};

// Evenly one of the items whose bits are not set, of which there must be one
[[nodiscard]] Item draw_item(Items drawn, Random& random);

// Lays out the floor of a level by the original's rules
void lay_out(Floor& floor, int level, Random& random);

}
