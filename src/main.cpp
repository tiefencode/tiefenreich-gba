#include "bn_bg_palettes.h"
#include "bn_color.h"
#include "bn_core.h"

int main()
{
    bn::core::init();
    bn::bg_palettes::set_transparent_color(bn::color(4, 8, 16));

    while(true)
    {
        bn::core::update();
    }
}
