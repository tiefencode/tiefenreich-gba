#include "view.h"

#include "bn_bg_palettes.h"
#include "bn_blending.h"
#include "bn_color.h"
#include "bn_sound.h"
#include "bn_sound_items.h"
#include "bn_sprite_palette_item.h"
#include "bn_sprite_palettes.h"

#include "common_variable_8x16_sprite_font.h"

#include "bn_regular_bg_items_ending.h"
#include "bn_regular_bg_items_room.h"
#include "bn_regular_bg_items_title.h"
#include "bn_sprite_items_arch.h"
#include "bn_sprite_items_banner.h"
#include "bn_sprite_items_barrel.h"
#include "bn_sprite_items_block_moss.h"
#include "bn_sprite_items_block_overgrown.h"
#include "bn_sprite_items_block_stack.h"
#include "bn_sprite_items_boss.h"
#include "bn_sprite_items_boss_shadow.h"
#include "bn_sprite_items_column_base.h"
#include "bn_sprite_items_column_stump.h"
#include "bn_sprite_items_crate.h"
#include "bn_sprite_items_crystal.h"
#include "bn_sprite_items_door.h"
#include "bn_sprite_items_door_side.h"
#include "bn_sprite_items_enemy_shot.h"
#include "bn_sprite_items_glob.h"
#include "bn_sprite_items_health_bar.h"
#include "bn_sprite_items_heart.h"
#include "bn_sprite_items_key.h"
#include "bn_sprite_items_pickup.h"
#include "bn_sprite_items_pillar_cross.h"
#include "bn_sprite_items_pillar_vine.h"
#include "bn_sprite_items_player.h"
#include "bn_sprite_items_player_sword.h"
#include "bn_sprite_items_pots.h"
#include "bn_sprite_items_rock_spire.h"
#include "bn_sprite_items_rocks_pile.h"
#include "bn_sprite_items_rocks_small.h"
#include "bn_sprite_items_ruin_fern.h"
#include "bn_sprite_items_sarcophagus.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_shot.h"
#include "bn_sprite_items_slash.h"
#include "bn_sprite_items_slimelet.h"
#include "bn_sprite_items_staff.h"
#include "bn_sprite_items_statue_niche.h"
#include "bn_sprite_items_tablet.h"
#include "bn_sprite_items_take_bar.h"
#include "bn_sprite_items_wall_broken.h"
#include "bn_sprite_items_wall_niche.h"
#include "bn_sprite_items_zombie.h"

namespace
{
    constexpr int room_centre_x = 160;
    constexpr int room_centre_y = 90;
    constexpr int camera_limit_x = 40;
    constexpr int camera_limit_y = 10;
    constexpr int door_order = 2000;
    constexpr int shadow_order = 1000;
    constexpr int room_order = 500;                // figures and obstacles, less for what stands lower
    constexpr int over_obstacle = 13;              // in front of the obstacle a shot flies over, 12 px deep
    constexpr int status_order = 0;
    constexpr int text_order = -100;               // the text generator keeps only 8 bits

    // Rows of the player sheet, four frames each
    enum PlayerRow { idle_front, walk_front, shoot_front, idle_right, walk_right, shoot_right,
                     idle_back, walk_back, shoot_back, hurt_row, wake_row, death_row };

    constexpr bn::color white_colors[16] = {
        bn::color(31, 31, 31), bn::color(31, 31, 31), bn::color(31, 31, 31), bn::color(31, 31, 31),
        bn::color(31, 31, 31), bn::color(31, 31, 31), bn::color(31, 31, 31), bn::color(31, 31, 31),
        bn::color(31, 31, 31), bn::color(31, 31, 31), bn::color(31, 31, 31), bn::color(31, 31, 31),
        bn::color(31, 31, 31), bn::color(31, 31, 31), bn::color(31, 31, 31), bn::color(31, 31, 31)
    };
    constexpr bn::sprite_palette_item white_palette(white_colors, bn::bpp_mode::BPP_4);

    [[nodiscard]] bn::fixed_point screen(const game::Vec& position, int lift = 0)
    {
        return { bn::fixed(position.x) / game::unit - room_centre_x,
                 bn::fixed(position.y) / game::unit - room_centre_y - lift };
    }

    // What stands lower in the room is drawn in front
    [[nodiscard]] int depth_order(const game::Vec& position, int offset)
    {
        return room_order - (position.y / game::unit + offset);
    }

    [[nodiscard]] const bn::sprite_item& item_of(game::Look look)
    {
        switch(look)
        {
        case game::Look::arch:
            return bn::sprite_items::arch;
        case game::Look::banner:
            return bn::sprite_items::banner;
        case game::Look::barrel:
            return bn::sprite_items::barrel;
        case game::Look::block_moss:
            return bn::sprite_items::block_moss;
        case game::Look::block_overgrown:
            return bn::sprite_items::block_overgrown;
        case game::Look::block_stack:
            return bn::sprite_items::block_stack;
        case game::Look::column_base:
            return bn::sprite_items::column_base;
        case game::Look::column_stump:
            return bn::sprite_items::column_stump;
        case game::Look::pillar_cross:
            return bn::sprite_items::pillar_cross;
        case game::Look::pillar_vine:
            return bn::sprite_items::pillar_vine;
        case game::Look::pots:
            return bn::sprite_items::pots;
        case game::Look::rock_spire:
            return bn::sprite_items::rock_spire;
        case game::Look::rocks_pile:
            return bn::sprite_items::rocks_pile;
        case game::Look::rocks_small:
            return bn::sprite_items::rocks_small;
        case game::Look::ruin_fern:
            return bn::sprite_items::ruin_fern;
        case game::Look::sarcophagus:
            return bn::sprite_items::sarcophagus;
        case game::Look::statue_niche:
            return bn::sprite_items::statue_niche;
        case game::Look::tablet:
            return bn::sprite_items::tablet;
        case game::Look::wall_broken:
            return bn::sprite_items::wall_broken;
        case game::Look::wall_niche:
            return bn::sprite_items::wall_niche;
        default:
            return bn::sprite_items::crate;
        }
    }

    [[nodiscard]] bn::sprite_ptr placed(const bn::sprite_item& item, const bn::camera_ptr& camera, int order = 0)
    {
        bn::sprite_ptr sprite = item.create_sprite(0, 0);
        sprite.set_camera(camera);
        sprite.set_z_order(order);
        sprite.set_visible(false);
        return sprite;
    }

    [[nodiscard]] bn::sprite_ptr shadow(const bn::sprite_item& item, const bn::camera_ptr& camera)
    {
        bn::sprite_ptr sprite = placed(item, camera, shadow_order);
        sprite.set_blending_enabled(true);
        return sprite;
    }

    [[nodiscard]] bn::sprite_ptr fixed_icon(const bn::sprite_item& item, int x, int y)
    {
        bn::sprite_ptr sprite = item.create_sprite(x, y);
        sprite.set_z_order(status_order);
        return sprite;
    }

    [[nodiscard]] int player_frame(const game::Player& player, bool armed, int clock)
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

        const int since_attack = armed ? player.since_shot : player.since_swing;

        if(since_attack < 15 && (player.shooting || ! armed))
        {
            return (view + 2) * 4 + (since_attack < 8 ? 0 : 1);
        }

        if(player.walking)
        {
            return (view + 1) * 4 + (clock / 8) % 4;
        }

        return view * 4 + (clock / 30) % 2;
    }

    [[nodiscard]] int enemy_frame(const game::Enemy& enemy, int clock)
    {
        constexpr int cycle[] = { 0, 1, 2, 1 };
        const int step = cycle[(clock / 10) % 4];

        if(enemy.kind == game::EnemyKind::slimelet)
        {
            return step;
        }

        if(enemy.attack)
        {
            return 9 + bn::min((game::attack_frames - enemy.attack) / 8, 2);
        }

        return (enemy.facing == game::Facing::down ? 0 : enemy.facing == game::Facing::up ? 2 : 1) * 3 + step;
    }

    [[nodiscard]] int boss_frame(const game::Boss& boss, int clock)
    {
        if(boss.state == game::BossState::dying)
        {
            return 12 + bn::min((game::boss_dying_frames - boss.timer) / 15, 3);
        }

        if(boss.attacking)
        {
            const bool spits = boss.attack == game::BossAttack::burst || boss.attack == game::BossAttack::globs;
            return (spits ? 8 : 4) + bn::min((game::boss_attack_frames - boss.attacking) / 8, 3);
        }

        return (clock / 12) % 4;
    }
}

View::Stage::Stage(const bn::camera_ptr& camera) :
    player(placed(bn::sprite_items::player, camera)),
    player_shadow(shadow(bn::sprite_items::shadow, camera)),
    slash(placed(bn::sprite_items::slash, camera)),
    staff(placed(bn::sprite_items::staff, camera)),
    take_bar(placed(bn::sprite_items::take_bar, camera, status_order)),
    boss(placed(bn::sprite_items::boss, camera)),
    boss_shadow(shadow(bn::sprite_items::boss_shadow, camera)),
    pickup(placed(bn::sprite_items::pickup, camera)),
    key(fixed_icon(bn::sprite_items::key, -68, -71)),
    crystal(fixed_icon(bn::sprite_items::crystal, -110, -56))
{
    for(int i = 0; i < heart_count; ++i)
    {
        hearts.push_back(fixed_icon(bn::sprite_items::heart, -110 + i * 13, -71));
    }

    for(int i = 0; i < health_cells; ++i)
    {
        health.push_back(fixed_icon(bn::sprite_items::health_bar, -28 + i * 8, 72));
    }

    for(int i = 0; i < 4; ++i)
    {
        const bool upright = i % 2;
        doors.push_back(placed(upright ? bn::sprite_items::door_side : bn::sprite_items::door, camera, door_order));
    }

    doors[0].set_position(0, 12 - room_centre_y);
    doors[1].set_position(310 - room_centre_x, 0);
    doors[2].set_position(0, 168 - room_centre_y);
    doors[2].set_horizontal_flip(true);
    doors[2].set_vertical_flip(true);
    doors[3].set_position(10 - room_centre_x, 0);
    doors[3].set_horizontal_flip(true);
    doors[3].set_vertical_flip(true);

    for(int i = 0; i < game::max_enemies; ++i)
    {
        enemies.push_back(placed(bn::sprite_items::zombie, camera));
        enemy_shadows.push_back(shadow(bn::sprite_items::shadow, camera));
    }

    for(int i = 0; i < game::max_shots; ++i)
    {
        shots.push_back(placed(bn::sprite_items::shot, camera));
    }

    for(int i = 0; i < game::max_enemy_shots; ++i)
    {
        enemy_shots.push_back(placed(bn::sprite_items::enemy_shot, camera));
    }
}

View::View() :
    _camera(bn::camera_ptr::create(0, 0)),
    _text(common::variable_8x16_sprite_font)
{
    bn::bg_palettes::set_transparent_color(bn::color(0, 0, 0));
    bn::blending::set_transparency_alpha(0.5);
    _text.set_center_alignment();
    _text.set_z_order(text_order);
}

void View::update(const game::Game& game)
{
    ++_clock;

    if(! _drawn || game.screen != _screen)
    {
        _change_screen(game);
    }
    else if(game.choice != _choice)
    {
        _write(game);
    }

    if(game.screen == game::Screen::title)
    {
        for(bn::sprite_ptr& sprite : _text_sprites)
        {
            sprite.set_visible(_clock % 64 < 44);
        }
    }
    else if(game.screen == game::Screen::playing)
    {
        _draw_world(game.world);
    }

    _play(game.events);
}

void View::_change_screen(const game::Game& game)
{
    const bool in_game = game.screen == game::Screen::playing || game.screen == game::Screen::paused;
    const bool was_in_game = _stage.has_value();
    _screen = game.screen;
    _drawn = true;
    bn::sound::stop_all();

    if(in_game != was_in_game || ! in_game)
    {
        // The old picture goes first, both together do not fit into video memory
        _stage.reset();
        _background.reset();

        if(in_game)
        {
            _background = bn::regular_bg_items::room.create_bg(0, 0);
            _background->set_camera(_camera);
            _stage.emplace(_camera);
        }
        else
        {
            const bool title = game.screen == game::Screen::title;
            _background = (title ? bn::regular_bg_items::title : bn::regular_bg_items::ending).create_bg(0, 0);
        }
    }

    bn::sprite_palettes::set_fade_intensity(0);
    constexpr bn::fixed clear = 0;
    constexpr bn::fixed dimmed = 0.6;
    const bool dim = game.screen == game::Screen::paused || game.screen == game::Screen::ending;
    bn::bg_palettes::set_fade(bn::color(0, 0, 0), dim ? dimmed : clear);
    _write(game);
}

void View::_write(const game::Game& game)
{
    _choice = game.choice;
    _text_sprites.clear();

    switch(game.screen)
    {
    case game::Screen::title:
        _text.generate(0, 66, "START drücken", _text_sprites);
        break;

    case game::Screen::paused:
        _text.generate(0, -28, "PAUSE", _text_sprites);
        _text.generate(0, 0, game.choice ? "Weiter" : "> Weiter <", _text_sprites);
        _text.generate(0, 18, game.choice ? "> Zum Titel <" : "Zum Titel", _text_sprites);
        break;

    case game::Screen::ending:
        _text.generate(0, -20, "Der Schleim ist besiegt.", _text_sprites);
        _text.generate(0, 0, "Du bist den Tiefen entkommen.", _text_sprites);
        _text.generate(0, 40, "START", _text_sprites);
        break;

    default:
        break;
    }
}

void View::_draw_world(const game::World& world)
{
    _draw_room(world);
    _draw_player(world);
    _draw_enemies(world);
    _draw_boss(world);
    _draw_shots(world);
    _draw_status(world);

    const bn::fixed_point focus = screen(world.player.position, 8);
    _camera.set_position(bn::clamp(focus.x(), bn::fixed(-camera_limit_x), bn::fixed(camera_limit_x)),
                         bn::clamp(focus.y(), bn::fixed(-camera_limit_y), bn::fixed(camera_limit_y)));

    const bn::fixed black = bn::fixed(world.fade()) / game::fade_frames;
    bn::bg_palettes::set_fade(bn::color(0, 0, 0), black);
    bn::sprite_palettes::set_fade(bn::color(0, 0, 0), black);
}

void View::_draw_room(const game::World& world)
{
    Stage& stage = *_stage;

    if(stage.room != world.room)
    {
        stage.room = world.room;
        stage.obstacles.clear();
        const game::RoomLayout& layout = game::room_layouts[world.room];

        for(int i = 0; i < layout.obstacle_count; ++i)
        {
            const game::Obstacle& obstacle = layout.obstacles[i];
            const int bottom = obstacle.footprint.y + obstacle.footprint.h;
            bn::sprite_ptr sprite = placed(item_of(obstacle.look), _camera, room_order - bottom);
            sprite.set_position(obstacle.footprint.x + obstacle.footprint.w / 2 - room_centre_x,
                                bottom - 32 - room_centre_y);
            sprite.set_visible(true);
            stage.obstacles.push_back(bn::move(sprite));
        }
    }

    for(int i = 0; i < 4; ++i)
    {
        const game::Side side = game::Side(i);
        const game::DoorState state = world.door(side);
        bn::sprite_ptr& sprite = stage.doors[i];
        sprite.set_visible(state != game::DoorState::none);

        if(state == game::DoorState::none)
        {
            continue;
        }

        bool enemy_in_door = false;

        for(const game::Enemy& enemy : world.enemies)
        {
            enemy_in_door |= enemy.state == game::EnemyState::entering && enemy.entered == side;
        }

        const bool wave_door = side == world.wave_side && (world.wave_left || enemy_in_door);
        const int frame = wave_door || state == game::DoorState::open ? 2 : state == game::DoorState::exit ? 3 :
                          state == game::DoorState::locked ? 1 : 0;
        sprite.set_tiles((i % 2 ? bn::sprite_items::door_side : bn::sprite_items::door).tiles_item(), frame);
    }

    const game::Pickup& pickup = world.pickups[world.room];
    stage.pickup.set_visible(pickup.kind != game::PickupKind::none);

    if(pickup.kind != game::PickupKind::none)
    {
        stage.pickup.set_position(screen(pickup.position, 4));
        stage.pickup.set_tiles(bn::sprite_items::pickup.tiles_item(), int(pickup.kind) - 1);
        stage.pickup.set_z_order(depth_order(pickup.position, 3));
    }
}

void View::_draw_player(const game::World& world)
{
    Stage& stage = *_stage;
    const game::Player& player = world.player;
    const game::Staff& staff = world.staff;
    const bool armed = staff.state == game::StaffState::held;
    stage.player.set_position(screen(player.position, 12));
    const bn::sprite_item& item = armed ? bn::sprite_items::player : bn::sprite_items::player_sword;
    stage.player.set_tiles(item.tiles_item(), player_frame(player, armed, _clock));
    stage.player.set_palette(item.palette_item());
    stage.player.set_horizontal_flip(! player.dead && ! player.hurt && player.facing == game::Facing::left);
    stage.player.set_z_order(depth_order(player.position, game::player_half_height));
    stage.player.set_visible(player.dead || player.hurt || (player.invulnerable / 6) % 2 == 0);
    stage.player_shadow.set_position(screen(player.position));
    stage.player_shadow.set_visible(true);

    const bool swinging = ! armed && ! player.dead && player.since_swing < game::swing_frames;
    stage.slash.set_visible(swinging);

    if(swinging)
    {
        const game::Vec direction = game::facing_vector(player.facing);
        const int frame = (direction.x ? 0 : 2) + (player.since_swing < game::swing_frames / 2 ? 0 : 1);
        const game::Vec middle = { player.position.x + 11 * game::unit * direction.x,
                                   player.position.y + 11 * game::unit * direction.y };
        stage.slash.set_position(screen(middle, game::shot_height));
        stage.slash.set_tiles(bn::sprite_items::slash.tiles_item(), frame);
        stage.slash.set_horizontal_flip(direction.x < 0);
        stage.slash.set_vertical_flip(direction.y < 0);
        stage.slash.set_z_order(depth_order(player.position, direction.y < 0 ? 0 : game::player_half_height + 1));
    }

    const bool standing = staff.state == game::StaffState::standing;
    stage.staff.set_visible(standing && (staff.invulnerable / 6) % 2 == 0);
    stage.take_bar.set_visible(standing && staff.take > 8);

    if(standing)
    {
        stage.staff.set_position(screen(staff.position, 15));
        stage.staff.set_z_order(depth_order(staff.position, 1));
        stage.take_bar.set_position(screen(staff.position, 36));
        stage.take_bar.set_tiles(bn::sprite_items::take_bar.tiles_item(), staff.take * 8 / game::take_frames);
    }
}

void View::_draw_enemies(const game::World& world)
{
    Stage& stage = *_stage;

    for(int i = 0; i < game::max_enemies; ++i)
    {
        const game::Enemy& enemy = world.enemies[i];
        bn::sprite_ptr& sprite = stage.enemies[i];
        bn::sprite_ptr& ground = stage.enemy_shadows[i];
        const bool shown = enemy.state != game::EnemyState::none &&
                (enemy.state != game::EnemyState::dying || (enemy.timer / 3) % 2);
        sprite.set_visible(shown);
        ground.set_visible(shown);

        if(! shown)
        {
            continue;
        }

        const bool zombie = enemy.kind == game::EnemyKind::zombie;
        const bn::sprite_item& item = zombie ? bn::sprite_items::zombie : bn::sprite_items::slimelet;
        sprite.set_position(screen(enemy.position, 12));
        sprite.set_tiles(item.tiles_item(), enemy_frame(enemy, _clock + i * 7));
        sprite.set_palette(enemy.flash ? white_palette : item.palette_item());
        sprite.set_horizontal_flip(zombie == (enemy.facing == game::Facing::left));
        sprite.set_z_order(depth_order(enemy.position, game::enemy_half_height));
        ground.set_position(screen(enemy.position));
        ground.set_tiles(bn::sprite_items::shadow.tiles_item(), zombie ? 1 : 0);
    }
}

void View::_draw_boss(const game::World& world)
{
    Stage& stage = *_stage;
    const game::Boss& boss = world.boss;
    const bool shown = boss.state != game::BossState::none;
    stage.boss.set_visible(shown);
    stage.boss_shadow.set_visible(shown);

    if(shown)
    {
        stage.boss.set_position(screen(boss.position, 25));
        stage.boss.set_tiles(bn::sprite_items::boss.tiles_item(), boss_frame(boss, _clock));
        stage.boss.set_palette(boss.flash ? white_palette : bn::sprite_items::boss.palette_item());
        stage.boss.set_horizontal_flip(boss.faces_left);
        stage.boss.set_z_order(depth_order(boss.position, game::boss_half_height));
        stage.boss_shadow.set_position(screen(boss.position, -1));
    }

    constexpr int full = health_cells * 8;
    const int filled = (boss.hit_points * full + game::boss_hit_points - 1) / game::boss_hit_points;

    for(int i = 0; i < health_cells; ++i)
    {
        stage.health[i].set_visible(boss.state == game::BossState::fighting);
        stage.health[i].set_tiles(bn::sprite_items::health_bar.tiles_item(), bn::clamp(filled - i * 8, 0, 8));
    }
}

void View::_draw_shots(const game::World& world)
{
    Stage& stage = *_stage;

    for(int i = 0; i < game::max_shots; ++i)
    {
        const game::Shot& shot = world.shots[i];
        stage.shots[i].set_visible(shot.alive);

        if(shot.alive)
        {
            const int hop = world.hop(shot.position, shot.velocity);
            stage.shots[i].set_position(screen(shot.position, game::orb_height + bn::max(shot.lift, hop)));
            stage.shots[i].set_z_order(depth_order(shot.position, hop ? over_obstacle : 0));
        }
    }

    for(int i = 0; i < game::max_enemy_shots; ++i)
    {
        const game::EnemyShot& shot = world.enemy_shots[i];
        bn::sprite_ptr& sprite = stage.enemy_shots[i];
        sprite.set_visible(shot.alive);

        if(! shot.alive)
        {
            continue;
        }

        if(shot.glob != stage.globs[i])
        {
            stage.globs[i] = shot.glob;
            sprite.set_item(shot.glob ? bn::sprite_items::glob : bn::sprite_items::enemy_shot);
        }

        int height = game::shot_height + 1;

        if(shot.glob)
        {
            const int flown = shot.duration - shot.left;
            height = 24 * shot.left / shot.duration + 112 * flown * shot.left / (shot.duration * shot.duration);
        }

        sprite.set_position(screen(shot.position, height));
        sprite.set_z_order(depth_order(shot.position, 0));
    }
}

void View::_draw_status(const game::World& world)
{
    Stage& stage = *_stage;

    for(int i = 0; i < heart_count; ++i)
    {
        const int halves = bn::clamp(world.player.half_hearts - i * 2, 0, 2);
        stage.hearts[i].set_tiles(bn::sprite_items::heart.tiles_item(), halves);
    }

    stage.key.set_visible(world.has_key);

    // Bright while held, dim while standing, blinking while it comes back
    const bool held = world.staff.state == game::StaffState::held;
    const bool broken = world.staff.state == game::StaffState::broken;
    stage.crystal.set_tiles(bn::sprite_items::crystal.tiles_item(), held ? 0 : 1);
    stage.crystal.set_visible(! broken || (world.staff.recharge / 16) % 2);
}

void View::_play(unsigned events)
{
    // Most important first: that sound keeps its channel longest when all are taken.
    // Several takes of one sound change by chance, and speed varies a little, as in the original.
    struct Entry
    {
        game::Event event;
        int takes;
        bn::sound_item sounds[3];
        bn::fixed volume;
        bn::fixed speed;
    };

    using namespace bn::sound_items;

    static constexpr Entry entries[] = {
        { game::event_player_hurt, 2, { player_hurt_1, player_hurt_2, player_hurt_1 }, 1, 1 },
        { game::event_boss_dies, 1, { boss_dies, boss_dies, boss_dies }, 1, 1 },
        { game::event_boss_appears, 1, { boss_appears, boss_appears, boss_appears }, 1, 1 },
        { game::event_exit_appears, 1, { exit_appears, exit_appears, exit_appears }, 0.6, 1 },
        { game::event_staff_breaks, 1, { staff_gone, staff_gone, staff_gone }, 0.8, 1 },
        { game::event_staff_breaks, 1, { staff_break, staff_break, staff_break }, 1, 1 },
        { game::event_staff_charged, 1, { staff_charged, staff_charged, staff_charged }, 0.6, 1 },
        { game::event_staff_hit, 1, { staff_hit, staff_hit, staff_hit }, 1, 1 },
        { game::event_staff_set, 1, { staff_set, staff_set, staff_set }, 1, 1 },
        { game::event_unlock, 1, { door_unlock, door_unlock, door_unlock }, 0.8, 1 },
        { game::event_door_opens, 1, { door_open, door_open, door_open }, 0.8, 1 },
        { game::event_door_closes, 1, { door, door, door }, 0.8, 1 },
        { game::event_pickup, 1, { pickup, pickup, pickup }, 0.6, 1 },
        { game::event_heal, 1, { heal, heal, heal }, 0.8, 1 },
        { game::event_item_drops, 1, { item_drop, item_drop, item_drop }, 1, 1 },
        { game::event_swing, 1, { swing, swing, swing }, 0.7, 1 },
        { game::event_boss_shot, 1, { boss_shot, boss_shot, boss_shot }, 0.8, 1 },
        { game::event_enemy_dies, 1, { enemy_dies, enemy_dies, enemy_dies }, 0.8, 1 },
        { game::event_slimelet_dies, 1, { slimelet_dies, slimelet_dies, slimelet_dies }, 0.7, 1 },
        { game::event_glob_lands, 1, { glob_splat, glob_splat, glob_splat }, 0.6, 1 },
        { game::event_boss_idle, 2, { boss_idle_1, boss_idle_2, boss_idle_1 }, 0.7, 1 },
        { game::event_enemy_idle, 2, { enemy_idle_1, enemy_idle_2, enemy_idle_1 }, 0.6, 1 },
        { game::event_slimelet_idle, 2, { boss_idle_1, boss_idle_2, boss_idle_1 }, 0.4, 2 },
        { game::event_enemy_hurt, 1, { enemy_hurt, enemy_hurt, enemy_hurt }, 0.6, 1 },
        { game::event_impact, 3, { impact_1, impact_2, impact_3 }, 0.8, 1 },
        { game::event_shot, 1, { shot, shot, shot }, 0.6, 1 },
        { game::event_menu, 1, { menu, menu, menu }, 0.8, 1 },
    };
    constexpr int entry_count = sizeof(entries) / sizeof(entries[0]);
    constexpr int most_at_once = 6;
    int played = 0;

    for(int i = 0; i < entry_count && played < most_at_once; ++i)
    {
        const Entry& entry = entries[i];

        if(events & entry.event)
        {
            const bn::sound_item& sound = entry.sounds[_random.get_int(entry.takes)];
            const bn::fixed speed = entry.speed * (bn::fixed(1) + bn::fixed(_random.get_int(13) - 6) / 100);
            sound.play_with_priority(entry_count - i, entry.volume, speed, 0);
            ++played;
        }
    }
}
