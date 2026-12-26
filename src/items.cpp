#include "items.h"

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
        { 0, 0, 1, 0, 0 },
        { 0, 0, 0, 20, 0 },
        {},
        {},
        {},
        {},
    };
}

Stats stats_of(unsigned items)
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
