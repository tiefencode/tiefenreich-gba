#include "floor.h"

#include <bit>

namespace game
{

namespace
{
    enum class Spot { any, dead_end, farthest_dead_end };

    constexpr int kind_rooms = 2;                  // with a chest and without one on a later floor

    [[nodiscard]] int room_at(const Floor& floor, int count, int x, int y)
    {
        for(int i = 0; i < count; ++i)
        {
            if(floor.rooms[i].x == x && floor.rooms[i].y == y)
            {
                return i;
            }
        }

        return -1;
    }

    // Puts a room on a free cell beside the others, drawn evenly from all of that kind
    [[nodiscard]] bool add(Floor& floor, int& count, int layout, Spot spot, Random& random)
    {
        int distances[room_count] = {};
        int left = 0;
        int right = 0;
        int top = 0;
        int bottom = 0;

        for(int i = 0; i < count; ++i)
        {
            const Room& room = floor.rooms[i];
            left = room.x < left ? room.x : left;
            right = room.x > right ? room.x : right;
            top = room.y < top ? room.y : top;
            bottom = room.y > bottom ? room.y : bottom;
            distances[i] = i ? room_count : 0;
        }

        // Only the boss room asks for the walking distance from the start
        for(int round = 0; round < count && spot == Spot::farthest_dead_end; ++round)
        {
            for(int i = 0; i < count; ++i)
            {
                for(int side = 0; side < 4; ++side)
                {
                    const Vec out = outwards(Side(side));
                    const int next = room_at(floor, count, floor.rooms[i].x + out.x, floor.rooms[i].y + out.y);

                    if(next >= 0 && distances[next] > distances[i] + 1)
                    {
                        distances[next] = distances[i] + 1;
                    }
                }
            }
        }

        int found = 0;
        int farthest = 0;
        Room added = {};
        added.layout = layout;

        for(int y = bottom - floor_height + 1; y < top + floor_height; ++y)
        {
            for(int x = right - floor_width + 1; x < left + floor_width; ++x)
            {
                const bool well = ! x && y == 1;        // below the start room, where the player comes from

                if(well || room_at(floor, count, x, y) >= 0)
                {
                    continue;
                }

                int neighbours = 0;
                int neighbour = 0;

                for(int side = 0; side < 4; ++side)
                {
                    const Vec out = outwards(Side(side));
                    const int next = room_at(floor, count, x + out.x, y + out.y);

                    if(next >= 0)
                    {
                        ++neighbours;
                        neighbour = next;
                    }
                }

                const RoomLayout& beside = room_layouts[floor.rooms[neighbour].layout];
                const bool dead_end = neighbours == 1 && ! beside.item && neighbour != floor.boss;

                if(! neighbours || (spot != Spot::any && ! dead_end))
                {
                    continue;
                }

                if(spot == Spot::farthest_dead_end && distances[neighbour] != farthest)
                {
                    if(distances[neighbour] < farthest)
                    {
                        continue;
                    }

                    farthest = distances[neighbour];
                    found = 0;
                }

                if(! random.draw(++found))
                {
                    added.x = x;
                    added.y = y;
                }
            }
        }

        floor.rooms[count++] = added;
        return found;
    }

    // Moves so many drawn by chance to the front
    void draw_first(int* layouts, int count, int drawn, Random& random)
    {
        for(int i = 0; i < drawn; ++i)
        {
            const int from = i + random.draw(count - i);
            const int layout = layouts[from];
            layouts[from] = layouts[i];
            layouts[i] = layout;
        }
    }

    [[nodiscard]] bool try_to_lay_out(Floor& floor, int level, Random& random)
    {
        int start = -1;
        int items[layout_count];
        int item_rooms = 0;
        int chests[layout_count];
        int chest_rooms = 0;
        int others[layout_count];
        int other_rooms = 0;

        for(int i = 0; i < boss_layout; ++i)
        {
            const RoomLayout& layout = room_layouts[i];

            if(layout.level != level)
            {
                continue;
            }

            if(start < 0)
            {
                start = i;
            }
            else if(layout.item)
            {
                items[item_rooms++] = i;
            }
            else if(layout.chest >= 0)
            {
                chests[chest_rooms++] = i;
            }
            else
            {
                others[other_rooms++] = i;
            }
        }

        int regular[room_count];
        int regular_count = 0;

        if(level)
        {
            draw_first(chests, chest_rooms, kind_rooms, random);
            draw_first(others, other_rooms, kind_rooms, random);
            chest_rooms = kind_rooms;
            other_rooms = kind_rooms;
        }
        else
        {
            // The Depths have too few rooms, so two of them come twice
            regular[regular_count++] = chests[random.draw(chest_rooms)];
            regular[regular_count++] = others[random.draw(other_rooms)];
        }

        for(int i = 0; i < chest_rooms; ++i)
        {
            regular[regular_count++] = chests[i];
        }

        for(int i = 0; i < other_rooms; ++i)
        {
            regular[regular_count++] = others[i];
        }

        draw_first(regular, regular_count, regular_count, random);
        floor.rooms[start_room].layout = start;
        floor.boss = regular_count + 1;
        floor.count = 1;
        bool fits = true;

        for(int i = 0; i < regular_count; ++i)
        {
            fits = fits && add(floor, floor.count, regular[i], Spot::any, random);
        }

        fits = fits && add(floor, floor.count, boss_layout, Spot::farthest_dead_end, random);

        for(int i = 0; i < item_rooms; ++i)
        {
            fits = fits && add(floor, floor.count, items[i], Spot::dead_end, random);
        }

        return fits;
    }
}

int Random::draw(int count)
{
    _state ^= _state << 13;
    _state ^= _state >> 17;
    _state ^= _state << 5;
    return int((_state >> 8) % unsigned(count));
}

Side opposite(Side side)
{
    return Side((int(side) + 2) % 4);
}

Vec outwards(Side side)
{
    constexpr Vec directions[] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
    return directions[int(side)];
}

Item draw_item(unsigned drawn, Random& random)
{
    unsigned open[tier_count] = {};

    for(int i = 0; i < item_count; ++i)
    {
        open[tier_of[i]] |= bit(Item(i)) & ~drawn;
    }

    int drawn_tier = 0;

    for(int roll = random.draw(all_tier_weights); roll >= tier_weights[drawn_tier]; ++drawn_tier)
    {
        roll -= tier_weights[drawn_tier];
    }

    // An empty tier gives way to the next lower one, the lowest to a higher one
    int tier = drawn_tier;

    while(tier >= 0 && ! open[tier])
    {
        --tier;
    }

    for(tier = tier < 0 ? drawn_tier : tier; ! open[tier]; ++tier)
    {
    }

    unsigned left = open[tier];

    for(int skip = random.draw(std::popcount(left)); skip; --skip)
    {
        left &= left - 1;
    }

    return Item(std::countr_zero(left));
}

void lay_out(Floor& floor, int level, Random& random)
{
    do
    {
        floor = Floor();
    }
    while(! try_to_lay_out(floor, level, random));

    int exits = 0;

    for(int i = 0; i < room_count; ++i)
    {
        Room& room = floor.rooms[i];

        if(i >= floor.count)
        {
            for(int& next : room.next)
            {
                next = -1;
            }
            continue;
        }

        room.locked = room_layouts[room.layout].item;

        for(int side = 0; side < 4; ++side)
        {
            const Vec out = outwards(Side(side));
            room.next[side] = room_at(floor, floor.count, room.x + out.x, room.y + out.y);

            if(i == floor.boss && room.next[side] < 0 && ! random.draw(++exits))
            {
                floor.exit = Side(side);
            }
        }
    }
}

}
