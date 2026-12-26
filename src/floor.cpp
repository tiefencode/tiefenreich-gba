#include "floor.h"

namespace game
{

namespace
{
    enum class Spot { any, dead_end, farthest_dead_end };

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
                const bool dead_end = neighbours == 1 && ! beside.item && neighbour != boss_room;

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

    [[nodiscard]] bool try_to_lay_out(Floor& floor, Random& random)
    {
        int regular[] = { 1, 2, 3, 6, random.draw(2) ? 2 : 6, random.draw(2) ? 1 : 3 };
        constexpr int regular_count = sizeof(regular) / sizeof(regular[0]);
        int count = 1;
        bool fits = true;

        for(int i = regular_count - 1; i >= 0; --i)
        {
            const int drawn = random.draw(i + 1);
            const int layout = regular[drawn];
            regular[drawn] = regular[i];
            fits = fits && add(floor, count, layout, Spot::any, random);
        }

        fits = fits && add(floor, count, boss_layout, Spot::farthest_dead_end, random);

        for(int layout = 0; layout < layout_count; ++layout)
        {
            if(room_layouts[layout].item)
            {
                fits = fits && add(floor, count, layout, Spot::dead_end, random);
            }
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

void lay_out(Floor& floor, Random& random)
{
    do
    {
        floor = Floor();
    }
    while(! try_to_lay_out(floor, random));

    int exits = 0;

    for(int i = 0; i < room_count; ++i)
    {
        Room& room = floor.rooms[i];
        room.locked = room_layouts[room.layout].item;

        for(int side = 0; side < 4; ++side)
        {
            const Vec out = outwards(Side(side));
            room.next[side] = room_at(floor, room_count, room.x + out.x, room.y + out.y);

            if(i == boss_room && room.next[side] < 0 && ! random.draw(++exits))
            {
                floor.exit = Side(side);
            }
        }
    }
}

}
