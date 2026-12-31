#pragma once

namespace game
{

struct Input
{
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool shoot = false;
    bool staff = false;
    bool use = false;
    bool start = false;
    bool any = false;                              // also a button the game has no use for
};

}
