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

    constexpr Effect effects[item_count] = {
        { 10, 0, 0, 0, 0 },
        { 30, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 1 },
        { 0, 2, 0, 0, 1 },
        { 0, 2, 0, 0, 1 },
        { 0, 4, 0, 0, 1 },
        {},
        { 10, 4, 1, 20, 1 },
        {},
        {},
        {},
        {},
    };
}

Stats stats_of(unsigned items, const Books& books)
{
    Effect sum = { 100, 14, 4, 100, 3 };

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

    // The original's books and limits: 10 % speed up to twice, 0.75 damage, half a shot more up to six per second.
    // Range ends at the width of the screen, as nothing beyond it shows
    sum.speed = std::min(sum.speed + 10 * books.speed, 200);
    sum.range = std::min(sum.range + 20 * books.range, 240);
    sum.damage += 3 * books.damage;
    sum.rate = std::min(sum.rate + books.rate, 12);

    const bool fans = items & bit(Item::snake);
    return {
        256 * sum.speed / 100,
        items & bit(Item::needle) ? sum.damage * 3 / 2 : sum.damage,
        120 / sum.rate * (fans ? 2 : 1),
        256 * sum.range,
        2 * sum.hearts,
        fans,
        (items & bit(Item::ball)) != 0,
        (items & bit(Item::arrow)) != 0,
        (items & bit(Item::chestnut)) != 0,
        (items & bit(Item::bean)) != 0,
    };
}

}
