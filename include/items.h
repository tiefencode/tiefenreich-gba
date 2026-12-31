#pragma once

#include <cstdint>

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
    eel,
    evergreen,
    map,
    ring,
    eye,
    skunk,
    fire_beetle,
    wine_barrel,
    wasp_nest,
    dartboard,
    lantern,
    rotten_egg,
    ham,
    plague_bag,
    belladonna,
    game_box,
};

constexpr int item_count = int(Item::game_box) + 1;

// What the Tollkirsche gives the shots, one after the other
enum class Step : unsigned char { none, fans, bounces, pierces, waves, seeks, circles, ignites, poisons };

constexpr int plain_damage = 14;                   // of a shot without items
constexpr int step_count = int(Step::poisons);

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
    bool waves;
    bool wards;                                    // off some of the enemies' shots
    bool ignites;
    bool barrels;                                  // instead of orbs
    bool circles;                                  // the shots, around the player while shooting
    bool seeks;                                    // the shots, for the nearest enemy ahead
};

// Found or drawn items, a bit each
using Items = std::uint64_t;
constexpr Items every_item = (Items(1) << item_count) - 1;
constexpr int max_hearts = 12;                     // with every item that adds one

[[nodiscard]] constexpr Items bit(Item item)
{
    return Items(1) << int(item);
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
[[nodiscard]] Stats stats_of(Items items, const Books& books = {}, bool hurries = false);

}
