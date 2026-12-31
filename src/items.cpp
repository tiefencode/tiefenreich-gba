#include "items.h"

#include <algorithm>

namespace game
{

namespace
{
    // What an item adds; shares are in percent, rates in half shots per second
    struct Effect
    {
        int speed;
        int damage;
        int rate;
        int range;
        int hearts;
    };

    // What a book adds and where it ends, in the units above; range at the width of the screen
    constexpr int book_speed = 10;
    constexpr int book_range = 20;
    constexpr int book_damage = 3;
    constexpr int most_speed = 200;
    constexpr int most_range = 240;
    constexpr int most_rate = 12;

    constexpr Effect effects[item_count] = {
        { 10, 0, 0, 0, 0 },
        { 30, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 1 },
        { 0, 2, 0, 0, 1 },
        { 0, 2, 0, 0, 1 },
        { 0, 4, 0, 0, 1 },
        {},
        { 10, 4, 1, 20, 1 },
        { 10, 4, 1, 20, 1 },
        {},
        {},
        {},
        {},
        {},
        {},
        {},
        {},
        {},
        { -10, 0, 0, 0, 0 },
        {},
        {},
        { 15, 0, 0, 0, 0 },
        {},
        {},
        {},
        {},
        {},
        {},
        {},
        {},
        { 0, 0, 0, 0, 1 },
        { 0, 0, 0, 0, 1 },
        {},
        {},
        { 10, 4, 1, 20, 1 },
    };
}

Stats stats_of(Items items, const Books& books, bool hurries)
{
    Effect sum = { 100, plain_damage, 4, 100, 3 };

    for(int i = 0; i < item_count; ++i)
    {
        if(items & bit(Item(i)))
        {
            sum.speed += effects[i].speed;
            sum.damage += effects[i].damage;
            sum.rate += effects[i].rate;
            sum.range += effects[i].range;
            sum.hearts += effects[i].hearts;
        }
    }

    sum.speed = hurries ? most_speed : std::min(sum.speed + book_speed * books.speed, most_speed);
    sum.range = std::min(sum.range + book_range * books.range, most_range);
    sum.damage += book_damage * books.damage;
    sum.rate = std::min(sum.rate + books.rate, most_rate);

    const bool fans = items & bit(Item::snake);
    const bool enchanted = items & bit(Item::belladonna);
    return {
        256 * sum.speed / 100,
        (items & bit(Item::needle) ? sum.damage * 3 / 2 : sum.damage) * (enchanted ? 65 : 100) / 100,
        120 / sum.rate * (fans ? 2 : 1) * (items & bit(Item::wine_barrel) ? 4 : 1) * (enchanted ? 4 : 3) / 3,
        256 * sum.range,
        2 * sum.hearts,
        fans,
        (items & bit(Item::ball)) != 0,
        (items & bit(Item::arrow)) != 0,
        (items & bit(Item::chestnut)) != 0,
        (items & bit(Item::frog)) != 0,
        (items & bit(Item::bean)) != 0,
        (items & bit(Item::eel)) != 0,
        (items & bit(Item::ring)) != 0,
        (items & bit(Item::fire_beetle)) != 0,
        (items & bit(Item::wine_barrel)) != 0,
        (items & bit(Item::wasp_nest)) != 0,
        (items & bit(Item::dartboard)) != 0,
    };
}

}
