#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_tiles.h"
#include "bn_sprites.h"

#include "view.h"
#include "world.h"

namespace
{
    [[nodiscard]] game::Input read_input()
    {
        game::Input input;
        input.left = bn::keypad::left_held();
        input.right = bn::keypad::right_held();
        input.up = bn::keypad::up_held();
        input.down = bn::keypad::down_held();
        input.shoot = bn::keypad::b_held();
        input.staff = bn::keypad::a_held();
        input.use = bn::keypad::r_held();
        input.start = bn::keypad::start_held();
        input.any = bn::keypad::any_held();
        return input;
    }
}

#ifdef PROBE
// Read by tools/play.lua: highest and summed load in percent, frames counted and missed while playing,
// frames missed while the picture is black or changes, room, enemy shots and events of the highest load,
// and the most sprites, sprite tiles and sprite palettes in use on any screen
extern "C" { volatile int probe[11]; }

static void measure(const game::Game& game)
{
    static int settled = 0;
    probe[8] = bn::max(int(probe[8]), bn::sprites::used_items_count());
    probe[9] = bn::max(int(probe[9]), bn::sprite_tiles::used_tiles_count());
    probe[10] = bn::max(int(probe[10]), bn::sprite_palettes::used_colors_count() / 16);
    const bool playing = game.screen == game::Screen::playing && ! game.world.fade();
    settled = playing ? settled + 1 : 0;

    if(settled < 3)
    {
        probe[4] = probe[4] + bn::core::last_missed_frames();
        return;
    }

    const int load = (bn::core::last_cpu_usage() * 100).integer();

    if(load > probe[0])
    {
        int shots = 0;

        for(const game::EnemyShot& shot : game.world.enemy_shots)
        {
            shots += shot.alive;
        }

        probe[0] = load;
        probe[5] = game.world.room;
        probe[6] = shots;
        probe[7] = int(game.events);
    }

    probe[1] = probe[1] + load;
    probe[2] = probe[2] + 1;
    probe[3] = probe[3] + bn::core::last_missed_frames();
}
#endif

int main()
{
    bn::core::init();

    static game::Game game;
    static View view;

#ifdef CARTRIDGE
    // The version byte of the ROM's header, 0 as built: Tiefenreich sets it to 1 before it starts this ROM
    game.debug_menu = *reinterpret_cast<const volatile unsigned char*>(0x080000BC) == 1;
#endif

    while(true)
    {
        game.step(read_input());
        view.update(game);
        bn::core::update();
#ifdef PROBE
        measure(game);
#endif
    }
}
