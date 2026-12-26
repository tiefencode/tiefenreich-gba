#pragma once

namespace game
{

enum class Item : unsigned char
{
    feather,
    sneakers,
    dried_meat,
    stew,
    bread,
    bean,
    needle,
    box,
    rate_book,
    range_book,
    snake,
    ball,
    arrow,
    chestnut,
};

constexpr int item_count = int(Item::chestnut) + 1;

// In the order of their German names, for the debug menu
constexpr Item items_by_name[] = {
    Item::needle, Item::dried_meat, Item::snake, Item::stew, Item::feather, Item::arrow, Item::ball, Item::chestnut,
    Item::bread, Item::sneakers, Item::bean, Item::range_book, Item::rate_book, Item::box,
};
static_assert(sizeof(items_by_name) / sizeof(items_by_name[0]) == item_count);

// What the items found in a run make of the player and the staffs
struct Stats
{
    int speed;                                     // in 1/256 px per frame
    int damage;                                    // in quarters of the original's
    int fire_interval;                             // frames
    int range;                                     // in 1/256 px
    int half_hearts;
    bool fans;
    bool bounces;
    bool pierces;
    bool hits_harder;
    bool grown;                                    // needs as much room as an enemy
};

[[nodiscard]] constexpr unsigned bit(Item item)
{
    return 1u << int(item);
}

// Takes the found items as bits
[[nodiscard]] Stats stats_of(unsigned items);

}
