#include "bn_bg_palettes.h"
#include "bn_blending.h"
#include "bn_camera_ptr.h"
#include "bn_color.h"
#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_regular_bg_ptr.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_palette_ptr.h"
#include "bn_vector.h"

#include "bn_regular_bg_items_room.h"
#include "bn_sprite_items_banner.h"
#include "bn_sprite_items_barrel.h"
#include "bn_sprite_items_block_moss.h"
#include "bn_sprite_items_crate.h"
#include "bn_sprite_items_heart.h"
#include "bn_sprite_items_pillar_cross.h"
#include "bn_sprite_items_pillar_vine.h"
#include "bn_sprite_items_player.h"
#include "bn_sprite_items_sarcophagus.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_shot.h"
#include "bn_sprite_items_statue_niche.h"
#include "bn_sprite_items_zombie.h"

#include "world.h"

namespace
{
    constexpr int room_centre_x = 160;
    constexpr int room_centre_y = 90;
    constexpr int camera_limit_x = 40;
    constexpr int camera_limit_y = 10;
    constexpr int shadow_order = 1000;
    constexpr int heart_count = game::player_half_hearts / 2;

    // Rows of the player sheet, four frames each
    enum PlayerRow { idle_front, walk_front, shoot_front, idle_right, walk_right, shoot_right,
                     idle_back, walk_back, shoot_back, hurt_row, wake_row, death_row };

    [[nodiscard]] bn::fixed_point screen(const game::Vec& position, int lift = 0)
    {
        return { bn::fixed(position.x) / game::unit - room_centre_x,
                 bn::fixed(position.y) / game::unit - room_centre_y - lift };
    }

    // What stands lower in the room is drawn in front
    [[nodiscard]] int depth_order(int bottom)
    {
        return -bottom;
    }

    [[nodiscard]] const bn::sprite_item& item_of(game::Look look)
    {
        switch(look)
        {
        case game::Look::pillar_cross:
            return bn::sprite_items::pillar_cross;
        case game::Look::pillar_vine:
            return bn::sprite_items::pillar_vine;
        case game::Look::block_moss:
            return bn::sprite_items::block_moss;
        case game::Look::banner:
            return bn::sprite_items::banner;
        case game::Look::sarcophagus:
            return bn::sprite_items::sarcophagus;
        case game::Look::statue_niche:
            return bn::sprite_items::statue_niche;
        case game::Look::barrel:
            return bn::sprite_items::barrel;
        default:
            return bn::sprite_items::crate;
        }
    }

    [[nodiscard]] game::Input read_input()
    {
        game::Input input;
        input.left = bn::keypad::left_held();
        input.right = bn::keypad::right_held();
        input.up = bn::keypad::up_held();
        input.down = bn::keypad::down_held();
        input.shoot = bn::keypad::b_held() || bn::keypad::a_held();
        return input;
    }

    [[nodiscard]] int player_frame(const game::Player& player, int clock)
    {
        if(player.dead)
        {
            return death_row * 4 + bn::min(player.dead / 10, 3);
        }

        if(player.hurt)
        {
            return hurt_row * 4 + (player.hurt > 7 ? 0 : 1);
        }

        const int view = player.facing == game::Facing::down ? idle_front :
                         player.facing == game::Facing::up ? idle_back : idle_right;

        if(player.shooting && player.since_shot < 15)
        {
            return (view + 2) * 4 + (player.since_shot < 8 ? 0 : 1);
        }

        if(player.walking)
        {
            return (view + 1) * 4 + (clock / 8) % 4;
        }

        return view * 4 + (clock / 30) % 2;
    }

    [[nodiscard]] int zombie_frame(const game::Zombie& zombie, int clock)
    {
        constexpr int cycle[] = { 0, 1, 2, 1 };

        if(zombie.attack)
        {
            return 9 + bn::min((22 - zombie.attack) / 8, 2);
        }

        const int row = zombie.facing == game::Facing::down ? 0 : zombie.facing == game::Facing::up ? 2 : 1;
        return row * 3 + cycle[(clock / 10) % 4];
    }
}

int main()
{
    bn::core::init();
    bn::bg_palettes::set_transparent_color(bn::color(0, 0, 0));
    bn::blending::set_transparency_alpha(0.5);

    bn::camera_ptr camera = bn::camera_ptr::create(0, 0);
    bn::regular_bg_ptr room = bn::regular_bg_items::room.create_bg(0, 0);
    room.set_camera(camera);

    bn::vector<bn::sprite_ptr, game::obstacle_count> obstacle_sprites;

    for(const game::Obstacle& obstacle : game::obstacles)
    {
        const int bottom = obstacle.footprint.y + obstacle.footprint.h;
        const bn::fixed x = obstacle.footprint.x + obstacle.footprint.w / 2 - room_centre_x;
        bn::sprite_ptr sprite = item_of(obstacle.look).create_sprite(x, bottom - 32 - room_centre_y);
        sprite.set_camera(camera);
        sprite.set_z_order(depth_order(bottom));
        obstacle_sprites.push_back(bn::move(sprite));
    }

    bn::sprite_ptr player_sprite = bn::sprite_items::player.create_sprite(0, 0);
    bn::sprite_ptr player_shadow = bn::sprite_items::shadow.create_sprite(0, 0, 0);
    bn::sprite_ptr zombie_sprite = bn::sprite_items::zombie.create_sprite(0, 0);
    bn::sprite_ptr zombie_shadow = bn::sprite_items::shadow.create_sprite(0, 0, 1);
    bn::sprite_palette_ptr zombie_palette = zombie_sprite.palette();
    player_sprite.set_camera(camera);
    zombie_sprite.set_camera(camera);

    for(bn::sprite_ptr* shadow : { &player_shadow, &zombie_shadow })
    {
        shadow->set_camera(camera);
        shadow->set_z_order(shadow_order);
        shadow->set_blending_enabled(true);
    }

    bn::vector<bn::sprite_ptr, game::max_shots> shot_sprites;

    for(int i = 0; i < game::max_shots; ++i)
    {
        bn::sprite_ptr sprite = bn::sprite_items::shot.create_sprite(0, 0);
        sprite.set_camera(camera);
        sprite.set_visible(false);
        shot_sprites.push_back(bn::move(sprite));
    }

    bn::vector<bn::sprite_ptr, heart_count> heart_sprites;

    for(int i = 0; i < heart_count; ++i)
    {
        bn::sprite_ptr sprite = bn::sprite_items::heart.create_sprite(-110 + i * 13, -71, 2);
        sprite.set_z_order(-shadow_order);
        heart_sprites.push_back(bn::move(sprite));
    }

    static game::World world;
    int clock = 0;

    while(true)
    {
        world.step(read_input());
        ++clock;

        const game::Player& player = world.player;
        const game::Zombie& zombie = world.zombie;

        const int player_y = player.position.y / game::unit;
        player_sprite.set_position(screen(player.position, 12));
        player_sprite.set_tiles(bn::sprite_items::player.tiles_item(), player_frame(player, clock));
        player_sprite.set_horizontal_flip(! player.dead && ! player.hurt && player.facing == game::Facing::left);
        player_sprite.set_z_order(depth_order(player_y + game::player_half_height));
        player_sprite.set_visible(player.dead || player.hurt || (player.invulnerable / 6) % 2 == 0);
        player_shadow.set_position(screen(player.position));

        const bool zombie_shown = zombie.state != game::ZombieState::away &&
                (zombie.state != game::ZombieState::dying || (zombie.timer / 3) % 2);
        zombie_sprite.set_visible(zombie_shown);
        zombie_shadow.set_visible(zombie_shown);

        if(zombie_shown)
        {
            zombie_sprite.set_position(screen(zombie.position, 12));
            zombie_sprite.set_tiles(bn::sprite_items::zombie.tiles_item(), zombie_frame(zombie, clock));
            zombie_sprite.set_horizontal_flip(zombie.facing == game::Facing::left);
            zombie_sprite.set_z_order(depth_order(zombie.position.y / game::unit + game::zombie_half_height));
            zombie_shadow.set_position(screen(zombie.position));
            zombie_palette.set_fade(bn::color(31, 31, 31), zombie.flash ? 0.8 : 0);
        }

        for(int i = 0; i < game::max_shots; ++i)
        {
            const game::Shot& shot = world.shots[i];
            shot_sprites[i].set_visible(shot.alive);

            if(shot.alive)
            {
                shot_sprites[i].set_position(screen(shot.position, 3));
                shot_sprites[i].set_z_order(depth_order(shot.position.y / game::unit + 6));
            }
        }

        for(int i = 0; i < heart_count; ++i)
        {
            const int halves = bn::clamp(player.half_hearts - i * 2, 0, 2);
            heart_sprites[i].set_tiles(bn::sprite_items::heart.tiles_item(), halves);
        }

        const bn::fixed_point focus = screen(player.position, 8);
        camera.set_position(bn::clamp(focus.x(), bn::fixed(-camera_limit_x), bn::fixed(camera_limit_x)),
                            bn::clamp(focus.y(), bn::fixed(-camera_limit_y), bn::fixed(camera_limit_y)));

        bn::core::update();
    }
}
