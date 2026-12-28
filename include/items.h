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
    music_box,
    snake,
    ball,
    arrow,
    chestnut,
    frog,
    package,
    goblin_juice,
    ferry_coin,
    key_ring,
    evil_spell,
};

constexpr int item_count = int(Item::evil_spell) + 1;

// How rare each item is, as in the original from 0 to 4, and how often each tier is drawn
constexpr int tier_of[] = { 1, 2, 1, 2, 2, 2, 3, 4, 4, 2, 1, 3, 2, 1, 0, 2, 4, 2, 0 };
constexpr int tier_count = 5;
constexpr int tier_weights[tier_count] = { 12, 34, 27, 15, 8 };
constexpr int all_tier_weights = 96;
static_assert(sizeof(tier_of) / sizeof(tier_of[0]) == item_count);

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
    bool swells;                                   // the shots, and hit a larger area
    bool grown;                                    // needs as much room as an enemy
};

[[nodiscard]] constexpr unsigned bit(Item item)
{
    return 1u << int(item);
}

// How often the player read each spell book in a run
struct Books
{
    int speed = 0;
    int range = 0;
    int damage = 0;
    int rate = 0;
};

// Takes the found items as bits; who hurries is as fast as anybody can be
[[nodiscard]] Stats stats_of(unsigned items, const Books& books = {}, bool hurries = false);

}
