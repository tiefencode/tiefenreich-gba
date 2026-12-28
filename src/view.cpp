#include "view.h"

#include "bn_bg_palette_ptr.h"
#include "bn_bg_palettes.h"
#include "bn_blending.h"
#include "bn_color.h"
#include "bn_core.h"
#include "bn_math.h"
#include "bn_display.h"
#include "bn_music.h"
#include "bn_music_items.h"
#include "bn_sound.h"
#include "bn_sound_items.h"
#include "bn_sprite_palette_item.h"
#include "bn_sprite_palette_ptr.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_tiles_ptr.h"
#include "bn_string.h"

#include "common_variable_8x16_sprite_font.h"

#include "bn_regular_bg_items_ending.h"
#include "bn_regular_bg_items_cistern_water.h"
#include "bn_regular_bg_items_room_cistern.h"
#include "bn_regular_bg_items_room_depths.h"
#include "bn_regular_bg_items_title.h"
#include "bn_regular_bg_items_story_collapse.h"
#include "bn_regular_bg_items_story_forest.h"
#include "bn_regular_bg_items_story_ruins.h"
#include "bn_regular_bg_items_story_shaft.h"
#include "bn_regular_bg_items_well.h"
#include "bn_regular_bg_items_well_water.h"
#include "bn_sprite_items_arch.h"
#include "bn_sprite_items_arch_wet.h"
#include "bn_sprite_items_banner_wet.h"
#include "bn_sprite_items_barrel_wet.h"
#include "bn_sprite_items_block_moss_wet.h"
#include "bn_sprite_items_block_overgrown_wet.h"
#include "bn_sprite_items_block_stack_wet.h"
#include "bn_sprite_items_chest_wet.h"
#include "bn_sprite_items_column_base_wet.h"
#include "bn_sprite_items_column_stump_wet.h"
#include "bn_sprite_items_crate_wet.h"
#include "bn_sprite_items_mage_wet.h"
#include "bn_sprite_items_pillar_cross_wet.h"
#include "bn_sprite_items_pillar_vine_wet.h"
#include "bn_sprite_items_player_wet.h"
#include "bn_sprite_items_player_sword_wet.h"
#include "bn_sprite_items_pots_wet.h"
#include "bn_sprite_items_rock_spire_wet.h"
#include "bn_sprite_items_rocks_pile_wet.h"
#include "bn_sprite_items_rocks_small_wet.h"
#include "bn_sprite_items_ruin_fern_wet.h"
#include "bn_sprite_items_sarcophagus_wet.h"
#include "bn_sprite_items_staff_wet.h"
#include "bn_sprite_items_statue_niche_wet.h"
#include "bn_sprite_items_tablet_wet.h"
#include "bn_sprite_items_wall_broken_wet.h"
#include "bn_sprite_items_wall_niche_wet.h"
#include "bn_sprite_items_warrior_wet.h"
#include "bn_sprite_items_zombie_wet.h"
#include "bn_sprite_items_bag.h"
#include "bn_sprite_items_banner.h"
#include "bn_sprite_items_barrel.h"
#include "bn_sprite_items_block_moss.h"
#include "bn_sprite_items_block_overgrown.h"
#include "bn_sprite_items_block_stack.h"
#include "bn_sprite_items_boss.h"
#include "bn_sprite_items_boss_shadow.h"
#include "bn_sprite_items_chest.h"
#include "bn_sprite_items_column_base.h"
#include "bn_sprite_items_column_stump.h"
#include "bn_sprite_items_crate.h"
#include "bn_sprite_items_crystal.h"
#include "bn_sprite_items_door.h"
#include "bn_sprite_items_door_side.h"
#include "bn_sprite_items_drop.h"
#include "bn_sprite_items_enemy_shot.h"
#include "bn_sprite_items_falling_figure.h"
#include "bn_sprite_items_font.h"
#include "bn_sprite_items_glob.h"
#include "bn_sprite_items_health_bar.h"
#include "bn_sprite_items_heart.h"
#include "bn_sprite_items_item_arrow.h"
#include "bn_sprite_items_item_ball.h"
#include "bn_sprite_items_item_bean.h"
#include "bn_sprite_items_item_damage_book.h"
#include "bn_sprite_items_item_glass_ball.h"
#include "bn_sprite_items_item_speed_book.h"
#include "bn_sprite_items_item_box.h"
#include "bn_sprite_items_item_bread.h"
#include "bn_sprite_items_item_chestnut.h"
#include "bn_sprite_items_item_dried_meat.h"
#include "bn_sprite_items_item_feather.h"
#include "bn_sprite_items_item_herbs.h"
#include "bn_sprite_items_item_needle.h"
#include "bn_sprite_items_item_range_book.h"
#include "bn_sprite_items_item_rate_book.h"
#include "bn_sprite_items_item_snake.h"
#include "bn_sprite_items_item_sneakers.h"
#include "bn_sprite_items_item_stew.h"
#include "bn_sprite_items_key.h"
#include "bn_sprite_items_mage.h"
#include "bn_sprite_items_map.h"
#include "bn_sprite_items_pickup.h"
#include "bn_sprite_items_pillar_cross.h"
#include "bn_sprite_items_pillar_vine.h"
#include "bn_sprite_items_player.h"
#include "bn_sprite_items_player_sword.h"
#include "bn_sprite_items_player_wading.h"
#include "bn_sprite_items_pots.h"
#include "bn_sprite_items_rock_spire.h"
#include "bn_sprite_items_rocks_pile.h"
#include "bn_sprite_items_rocks_small.h"
#include "bn_sprite_items_ruin_fern.h"
#include "bn_sprite_items_sarcophagus.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_shot.h"
#include "bn_sprite_items_slash.h"
#include "bn_sprite_items_slot.h"
#include "bn_sprite_items_splinter.h"
#include "bn_sprite_items_countdown.h"
#include "bn_sprite_items_dust.h"
#include "bn_sprite_items_rat.h"
#include "bn_sprite_items_ratling.h"
#include "bn_sprite_items_slimelet.h"
#include "bn_sprite_items_staff.h"
#include "bn_sprite_items_statue_niche.h"
#include "bn_sprite_items_tablet.h"
#include "bn_sprite_items_take_bar.h"
#include "bn_sprite_items_wall_broken.h"
#include "bn_sprite_items_wall_niche.h"
#include "bn_sprite_items_warrior.h"
#include "bn_sprite_items_zombie.h"
#include "bn_sprite_palette_items_enemy_blue.h"
#include "bn_sprite_palette_items_enemy_red.h"
#include "bn_sprite_palette_items_enemy_yellow.h"

namespace
{
    constexpr int room_centre_x = 160;
    constexpr int room_centre_y = 90;
    constexpr int camera_limit_x = 40;
    constexpr int camera_limit_y = 10;
    constexpr int door_order = 2000;
    constexpr int shadow_order = 1000;
    constexpr int room_order = 500;                // figures and obstacles, less for what stands lower
    constexpr int status_order = 0;
    constexpr int slot_x = 104;                    // in the upper right corner
    constexpr int slot_y = -64;
    constexpr int status_priority = 0;             // of the hardware's layers, 3 for the room and its figures
    constexpr int wading_priority = 1;
    constexpr int water_priority = 2;
    constexpr int menu_top = -10;
    constexpr int menu_step = 18;
    constexpr int water_edge = 47;                 // the row of the well's stairs above which they are dry
    constexpr bn::fixed music_volume = 0.5;
    constexpr int music_pieces = 4;
    constexpr int music_parts = 20;                // of one piece in the module
    constexpr int still_frames = 12;
    constexpr bn::fixed pause_fade = 0.4;
    constexpr int growing_frames = 42;                 // three wobbles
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

    // Butano's font with the German letters it lacks
    constexpr bn::utf8_character letters[] = {
        "Á", "É", "Í", "Ó", "Ú", "Ü", "Ñ", "á", "é", "í", "ó", "ú", "ü", "ñ", "¡", "¿", "ä", "ö", "ß"
    };
    constexpr bn::span<const bn::utf8_character> letter_span(letters);
    constexpr auto letter_map = bn::utf8_characters_map<letter_span>();
    constexpr int common_widths = sizeof(common::variable_8x16_sprite_font_character_widths);

    struct Widths
    {
        int8_t values[common_widths + 3];
    };

    constexpr Widths make_widths()
    {
        Widths result = {};

        for(int i = 0; i < common_widths + 3; ++i)
        {
            result.values[i] = i < common_widths ? common::variable_8x16_sprite_font_character_widths[i] : int8_t(7);
        }

        return result;
    }

    constexpr Widths widths = make_widths();
    constexpr bn::sprite_font font(bn::sprite_items::font, letter_map.reference(), widths.values);

    struct ItemLook
    {
        const bn::sprite_item& picture;
        const char* name;
        const char* effect;
    };

    // In the order of game::Item
    constexpr ItemLook item_looks[] = {
        { bn::sprite_items::item_feather, "Feder", "Etwas schneller" },
        { bn::sprite_items::item_sneakers, "Siebenmeilen-Sneaker", "Viel schneller" },
        { bn::sprite_items::item_dried_meat, "Dörrfleisch", "Ein Herz mehr" },
        { bn::sprite_items::item_stew, "Eintopf mit Allem", "Mehr Schaden, ein Herz mehr" },
        { bn::sprite_items::item_bread, "Power Brot", "Mehr Schaden, ein Herz mehr" },
        { bn::sprite_items::item_bean, "Zauberbohne", "Viel mehr Schaden, ein Herz mehr" },
        { bn::sprite_items::item_needle, "Blutnadel", "Anderthalbfacher Schaden" },
        { bn::sprite_items::item_box, "Zauberkasten", "Verbessert alles" },
        { bn::sprite_items::item_snake, "Dreizüngige Schlange", "Schüsse fächern sich auf" },
        { bn::sprite_items::item_ball, "Hüpfball", "Schüsse prallen von Wänden ab" },
        { bn::sprite_items::item_arrow, "Geisterpfeil", "Schüsse durchdringen Gegner" },
        { bn::sprite_items::item_chestnut, "Kastanie", "Manche Schüsse treffen härter" },
        { bn::sprite_items::item_speed_book, "Zauberbuch: Kunst des Laufens", "R: Etwas schneller" },
        { bn::sprite_items::item_range_book, "Zauberbuch: Auf Distanz schießen", "R: Schüsse fliegen weiter" },
        { bn::sprite_items::item_damage_book, "Zauberbuch: Schwer verletzen", "R: Mehr Schaden" },
        { bn::sprite_items::item_rate_book, "Zauberbuch: Schneller zaubern", "R: Schießt öfter" },
        { bn::sprite_items::item_herbs, "Heilkräuter im Glas", "R: Füllt alle Herzen" },
        { bn::sprite_items::item_glass_ball, "Glaskugel", "R: Tauscht aus, was im Raum liegt" },
    };
    static_assert(sizeof(item_looks) / sizeof(item_looks[0]) == game::item_count + game::use_count);

    // The place in item_looks, or -1
    [[nodiscard]] int look_of(game::PickupKind kind, game::Item item)
    {
        return kind == game::PickupKind::item ? int(item) :
               game::is_use(kind) ? game::item_count + int(kind) - int(game::PickupKind::item) - 1 : -1;
    }

    // What is seen of a floor and its boss
    struct LevelLook
    {
        const bn::regular_bg_item& room;
        const bn::regular_bg_item* water;          // over its floor, null where it is dry
        const bn::sprite_item& boss;
        const bn::sprite_item& helper;
        const bn::sprite_item& thrown;
        const char* name;
        const char* won;
    };

    constexpr LevelLook level_looks[] = {
        { bn::regular_bg_items::room_depths, nullptr, bn::sprite_items::boss, bn::sprite_items::slimelet, bn::sprite_items::glob,
          "Die Tiefen", "Der Schleim ist besiegt." },
        { bn::regular_bg_items::room_cistern, &bn::regular_bg_items::cistern_water, bn::sprite_items::rat,
          bn::sprite_items::ratling, bn::sprite_items::bag, "Zisterne", "Die Ratte ist besiegt." },
    };
    static_assert(sizeof(level_looks) / sizeof(level_looks[0]) == game::level_count);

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

    // In water the wet sheets show: the same figures, their lowest rows already mixed with its colour
    [[nodiscard]] const bn::sprite_item& item_of(game::Look look, bool wet)
    {
        // In the order of game::Look
        static constexpr const bn::sprite_item* items[] = {
            &bn::sprite_items::arch, &bn::sprite_items::banner, &bn::sprite_items::barrel,
            &bn::sprite_items::block_moss, &bn::sprite_items::block_overgrown, &bn::sprite_items::block_stack,
            &bn::sprite_items::chest, &bn::sprite_items::column_base, &bn::sprite_items::column_stump, &bn::sprite_items::crate,
            &bn::sprite_items::pillar_cross, &bn::sprite_items::pillar_vine, &bn::sprite_items::pots,
            &bn::sprite_items::rock_spire, &bn::sprite_items::rocks_pile, &bn::sprite_items::rocks_small,
            &bn::sprite_items::ruin_fern, &bn::sprite_items::sarcophagus, &bn::sprite_items::statue_niche,
            &bn::sprite_items::tablet, &bn::sprite_items::wall_broken, &bn::sprite_items::wall_niche,
        };
        static constexpr const bn::sprite_item* wet_items[] = {
            &bn::sprite_items::arch_wet, &bn::sprite_items::banner_wet, &bn::sprite_items::barrel_wet,
            &bn::sprite_items::block_moss_wet, &bn::sprite_items::block_overgrown_wet, &bn::sprite_items::block_stack_wet,
            &bn::sprite_items::chest_wet, &bn::sprite_items::column_base_wet, &bn::sprite_items::column_stump_wet,
            &bn::sprite_items::crate_wet, &bn::sprite_items::pillar_cross_wet, &bn::sprite_items::pillar_vine_wet,
            &bn::sprite_items::pots_wet, &bn::sprite_items::rock_spire_wet, &bn::sprite_items::rocks_pile_wet,
            &bn::sprite_items::rocks_small_wet, &bn::sprite_items::ruin_fern_wet, &bn::sprite_items::sarcophagus_wet,
            &bn::sprite_items::statue_niche_wet, &bn::sprite_items::tablet_wet, &bn::sprite_items::wall_broken_wet,
            &bn::sprite_items::wall_niche_wet,
        };
        static_assert(sizeof(items) / sizeof(items[0]) == int(game::Look::wall_niche) + 1);
        static_assert(sizeof(wet_items) == sizeof(items));
        return *(wet ? wet_items : items)[int(look)];
    }

    [[nodiscard]] bn::sprite_ptr placed(const bn::sprite_item& item, const bn::camera_ptr& camera, int order = 0)
    {
        bn::sprite_ptr sprite = item.create_sprite(0, 0);
        sprite.set_camera(camera);
        sprite.set_z_order(order);
        sprite.set_visible(false);
        return sprite;
    }

    // Finding tiles costs far more than comparing them
    void show_frame(bn::sprite_ptr& sprite, const bn::sprite_item& item, int frame)
    {
        const bn::optional<bn::span<const bn::tile>> shown = sprite.tiles().tiles_ref();

        if(! shown || shown->data() != item.tiles_item().graphics_tiles_ref(frame).data())
        {
            sprite.set_tiles(item.tiles_item(), frame);
        }
    }

    // Puts an obstacle where its footprint lies. A low one sorts by its back edge: figures behind it stay behind,
    // shots over it are in front
    void stand(bn::sprite_ptr& sprite, const game::Rect& footprint, bool low)
    {
        const int bottom = footprint.y + footprint.h;
        sprite.set_position(footprint.x + footprint.w / 2 - room_centre_x, bottom - 32 - room_centre_y);
        sprite.set_z_order(room_order - (low ? footprint.y + 2 : bottom));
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
        sprite.set_bg_priority(status_priority);
        return sprite;
    }

    [[nodiscard]] const bn::sprite_item& item_of(game::EnemyKind kind, bool wet)
    {
        // In the order of game::EnemyKind
        static constexpr const bn::sprite_item* items[] = { &bn::sprite_items::zombie, &bn::sprite_items::warrior,
                                                            &bn::sprite_items::mage, &bn::sprite_items::slimelet,
                                                            &bn::sprite_items::ratling };
        static constexpr const bn::sprite_item* wet_items[] = { &bn::sprite_items::zombie_wet, &bn::sprite_items::warrior_wet,
                                                                &bn::sprite_items::mage_wet, &bn::sprite_items::slimelet,
                                                                &bn::sprite_items::ratling };
        static_assert(sizeof(items) / sizeof(items[0]) == int(game::EnemyKind::ratling) + 1);
        static_assert(sizeof(wet_items) == sizeof(items));
        return *(wet ? wet_items : items)[int(kind)];
    }

    [[nodiscard]] const bn::sprite_palette_item& palette_of(const game::Enemy& enemy)
    {
        switch(enemy.flash ? game::EnemyColour::none : enemy.colour)
        {
        case game::EnemyColour::yellow:
            return bn::sprite_palette_items::enemy_yellow;
        case game::EnemyColour::red:
            return bn::sprite_palette_items::enemy_red;
        case game::EnemyColour::blue:
            return bn::sprite_palette_items::enemy_blue;
        default:
            return enemy.flash ? white_palette : item_of(enemy.kind, false).palette_item();
        }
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

        const int view = player.facing == game::Side::down ? idle_front :
                         player.facing == game::Side::up ? idle_back : idle_right;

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

    // The bean lets the player grow, wobbling at first. What can be hit stays as it is
    [[nodiscard]] bn::fixed player_size(const game::World& world)
    {
        if(! (world.items & game::bit(game::Item::bean)))
        {
            return 1;
        }

        constexpr bn::fixed grown = 0.25;
        const int age = game::found_frames - world.found_left;

        if(! world.found_left || world.found_kind != game::PickupKind::item || world.found != game::Item::bean || age >= growing_frames)
        {
            return 1 + grown;
        }

        return 1 + grown * age / growing_frames + bn::degrees_lut_sin(bn::fixed(age % 14 * 360 / 14)) / 8;
    }

    [[nodiscard]] int enemy_frame(const game::Enemy& enemy, int clock)
    {
        constexpr int cycle[] = { 0, 1, 2, 1 };
        const int step = cycle[(clock / 10) % 4];

        if(game::is_helper(enemy.kind))
        {
            return step;
        }

        if(enemy.attack)
        {
            return 9 + bn::min((game::attack_frames - enemy.attack) / 8, 2);
        }

        return (enemy.facing == game::Side::down ? 0 : enemy.facing == game::Side::up ? 2 : 1) * 3 + step;
    }

    [[nodiscard]] int boss_frame(const game::Boss& boss, int clock)
    {
        if(boss.state == game::BossState::dying)
        {
            return 12 + bn::min((game::boss_dying_frames - boss.timer) / 15, 3);
        }

        if(boss.attacking)
        {
            if(boss.kind == game::BossKind::rat)
            {
                return 4 + bn::min((game::boss_attack_frames - boss.attacking) / 8, 3);
            }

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
    take_bar(placed(bn::sprite_items::take_bar, camera, status_order)),
    boss(placed(bn::sprite_items::boss, camera)),
    boss_shadow(shadow(bn::sprite_items::boss_shadow, camera)),
    key(fixed_icon(bn::sprite_items::key, -68, -71)),
    slot(fixed_icon(bn::sprite_items::slot, slot_x, slot_y)),
    slot_back(fixed_icon(bn::sprite_items::slot, slot_x, slot_y)),
    carried(fixed_icon(bn::sprite_items::item_herbs, slot_x, slot_y)),
    number(fixed_icon(bn::sprite_items::countdown, 0, 0)),
    drop(placed(bn::sprite_items::drop, camera)),
    pressed_beside(bn::sprite_affine_mat_ptr::create()),
    pressed_above(bn::sprite_affine_mat_ptr::create())
{
    show_frame(slot_back, bn::sprite_items::slot, 1);
    slot_back.set_blending_enabled(true);
    slot_back.set_z_order(status_order + 1);
    carried.set_z_order(status_order - 1);
    pressed_beside.set_scale(0.6, 1.4);
    pressed_above.set_scale(1.4, 0.6);

    for(int i = 0; i < max_hearts; ++i)
    {
        hearts.push_back(fixed_icon(bn::sprite_items::heart, -110 + i * 13, -71));
    }

    for(int i = 0; i < game::max_staffs; ++i)
    {
        staffs.push_back(placed(bn::sprite_items::staff, camera));
        crystals.push_back(fixed_icon(bn::sprite_items::crystal, -110 + i * 13, -56));
    }

    for(int i = 0; i < game::max_loot; ++i)
    {
        loot.push_back(placed(bn::sprite_items::pickup, camera));
    }

    for(int i = 0; i < health_cells; ++i)
    {
        health.push_back(fixed_icon(bn::sprite_items::health_bar, -28 + i * 8, 72));
        health.back().set_visible(false);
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

// One palette after the other, as fading all sprites at once would take the text along
void View::Stage::dim(bn::fixed fade, bn::fixed grey)
{
    const auto fade_one = [&](const bn::sprite_ptr& sprite)
    {
        bn::sprite_palette_ptr palette = sprite.palette();
        palette.set_fade(bn::color(0, 0, 0), fade);
        palette.set_grayscale_intensity(grey);
    };

    for(const bn::sprite_ptr* sprite : { &player, &player_shadow, &slash, &take_bar, &boss, &boss_shadow, &key, &slot, &slot_back, &carried,
                                         &drop })
    {
        fade_one(*sprite);
    }

    const bn::ivector<bn::sprite_ptr>* groups[] = { &hearts, &staffs, &crystals, &loot, &health, &doors, &enemies,
                                                    &enemy_shadows, &shots, &enemy_shots, &obstacles, &dust, &splinters };

    for(const bn::ivector<bn::sprite_ptr>* group : groups)
    {
        for(const bn::sprite_ptr& sprite : *group)
        {
            fade_one(sprite);
        }
    }
}

View::View() :
    _camera(bn::camera_ptr::create(0, 0)),
    _text(font)
{
    bn::bg_palettes::set_transparent_color(bn::color(0, 0, 0));
    bn::blending::set_transparency_alpha(0.5);
    _text.set_center_alignment();
    _text.set_z_order(text_order);
    _text.set_bg_priority(status_priority);
}

void View::update(const game::Game& game)
{
    ++_clock;

    if(game.screen != _screen)
    {
        _change_screen(game);
    }
    else if(game.choice != _choice || game.chosen_level != _chosen_level || game.chosen_item != _chosen_item)
    {
        // The item's name shows only while its line is chosen
        const bool same_text = (game.choice >= game::choice_boss) == (_choice >= game::choice_boss) &&
                               (game.choice == game::choice_item) == (_choice == game::choice_item) &&
                               game.chosen_level == _chosen_level && game.chosen_item == _chosen_item;

        if(same_text)
        {
            _choice = game.choice;
            _mark(_choice);
        }
        else
        {
            _write(game);
        }
    }

    if(game.screen == game::Screen::story)
    {
        _draw_story(game);
    }
    else if(game.screen == game::Screen::title)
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
    else if(game.screen == game::Screen::paused && _stillness < still_frames)
    {
        ++_stillness;
        const bn::fixed share = bn::fixed(_stillness) / still_frames;
        // Paused while the room fades in or out, it stays that dark
        _dim(bn::max(share * pause_fade, bn::fixed(game.world.fade()) / game::fade_frames), share);
    }

    _play(game.events, game.world.level);
}

void View::_change_screen(const game::Game& game)
{
    const bool in_game = game.screen == game::Screen::playing || game.screen == game::Screen::paused;
    const bool was_in_game = _stage.has_value();
    const bool starts = _screen == game::Screen::title || _screen == game::Screen::story;
    _screen = game.screen;
    bn::sound::stop_all();

    // It goes on where it stopped, also in the next run
    if(game.screen != game::Screen::playing && game.screen != game::Screen::story)
    {
        if(bn::music::playing() && ! bn::music::paused())
        {
            bn::music::pause();
        }
    }
    else if(bn::music::paused())
    {
        bn::music::resume();
    }
    else if(! bn::music::playing())
    {
        // Any piece can come first, as in the original: the time spent on the title decides
        bn::music_items::music.play(music_volume);
        bn::music::set_position(_clock % music_pieces * music_parts);
    }

    if(in_game != was_in_game || ! in_game)
    {
        // The old picture goes first, both together do not fit into video memory, which the update frees
        _text_sprites.clear();
        _marks.clear();
        _map_sprites.clear();
        _stage.reset();
        _falling.reset();
        _water.reset();
        _wader.reset();
        _background.reset();
        bn::core::update();

        if(in_game)
        {
            _make_background(game.world);
            _stage.emplace(_camera);
            _draw_world(game.world);
        }
        else if(game.screen == game::Screen::story)
        {
            _picture = -1;
        }
        else if(game.screen != game::Screen::map)
        {
            const bool title = game.screen == game::Screen::title;
            _background = (title ? bn::regular_bg_items::title : bn::regular_bg_items::ending).create_bg(0, 0);
        }
    }

    if(starts && game.screen == game::Screen::playing)
    {
        bn::sound_items::story_splash.play();
    }

    bn::sprite_palettes::set_fade_intensity(0);
    bn::blending::set_fade_alpha(0);
    bn::blending::set_transparency_alpha(0.5);
    const bool paused = game.screen == game::Screen::paused;

    // Time stops: the room loses its colours, at once when the map leads back to the pause
    if(! paused || ! was_in_game)
    {
        _stillness = paused ? still_frames : 0;
        _dim(paused ? pause_fade : game.screen == game::Screen::ending ? bn::fixed(0.6) : bn::fixed(0), paused ? 1 : 0);
    }

    if(_stage)
    {
        // It has the text's colours, so it hides behind the menu instead of being dimmed
        _stage->number.set_visible(_stage->number.visible() && ! paused);
    }

    _write(game);
}

void View::_dim(bn::fixed fade, bn::fixed grey)
{
    bn::bg_palettes::set_fade(bn::color(0, 0, 0), fade);
    bn::bg_palettes::set_grayscale_intensity(grey);

    if(_stage)
    {
        _stage->dim(fade, grey);
    }
}

void View::_make_background(const game::World& world)
{
    _in_well = world.in_well;
    _background = (_in_well ? bn::regular_bg_items::well : level_looks[world.level].room).create_bg(0, 0);
    _background->set_camera(_camera);

    if(_in_well)
    {
        _water = bn::regular_bg_items::well_water.create_bg(0, 0);
        _water->set_camera(_camera);
        _water->set_priority(water_priority);
        _water->set_blending_enabled(true);
        _wader = placed(bn::sprite_items::player_wading, _camera);
        _wader->set_bg_priority(wading_priority);
    }
    else if(const bn::regular_bg_item* water = level_looks[world.level].water)
    {
        // Between the picture and all sprites
        _water = water->create_bg(0, 0);
        _water->set_camera(_camera);
        _water->set_z_order(-1);
        _water->set_blending_enabled(true);
    }
}

void View::_draw_story(const game::Game& game)
{
    if(game.story_picture() != _picture)
    {
        _picture = game.story_picture();
        _background.reset();
        _falling.reset();
        bn::core::update();                        // two pictures do not fit into video memory

        constexpr bn::regular_bg_item pictures[] = { bn::regular_bg_items::story_forest, bn::regular_bg_items::story_ruins,
                                                     bn::regular_bg_items::story_collapse, bn::regular_bg_items::story_shaft };
        _background = pictures[_picture].create_bg(0, 0);

        if(_picture == game::story_fall)
        {
            bn::sound_items::story_fall.play();
            _falling = bn::sprite_items::falling_figure.create_sprite(0, 0);
            // The brightness of the hardware, which allows no half transparency meanwhile
            bn::blending::set_transparency_alpha(1);
            _background->set_blending_enabled(true);
        }
    }

    const bn::fixed black = bn::fixed(game.story_fade()) / game::story_fade_frames;

    bn::bg_palettes::set_fade_intensity(_falling ? bn::fixed(0) : black);

    if(_falling)
    {
        // One whole pixel per frame: uneven steps made the shaft judder
        constexpr int unique_rows = 304;
        constexpr int repeated_rows = 96;
        const int shown = game.story_shown();
        const bn::fixed share = bn::fixed(shown) / game::story_fall_frames;
        const int row = shown < unique_rows ? shown : unique_rows - repeated_rows + (shown - unique_rows) % repeated_rows;

        _background->set_y(256 - bn::display::height() / 2 - row);
        _falling->set_y(-30 + share * share * 140);
        bn::blending::set_fade_alpha(black);
        bn::sprite_palettes::set_fade(bn::color(0, 0, 0), black);
    }
    else
    {
        const int shown = game.story_shown();
        const int strength = game.story_shake() / 4;
        _background->set_position((shown % 4 < 2 ? strength : -strength) / 3, (shown % 3 - 1) * strength / 5);
    }
}

void View::_write_menu(const game::Game& game)
{
    // Its text and what showed on the lower edge leave the video memory before the new text comes: in a full room
    // there is no place for both
    _stage->name.clear();
    _stage->named = -1;
    bn::core::update();

    const bool debug = game::debug_menu && game.choice >= game::choice_boss;
    bn::string<16> floor("Etage ");
    floor += bn::to_string<2>(game.chosen_level + 1);

    const game::Find& find = game::finds_by_name[game.chosen_item];
    const bn::string_view item = game.choice == game::choice_item ?
                item_looks[look_of(find.kind, find.item)].name : bn::string_view("Item wählen");
    const bn::string_view pause_lines[] = { "Weiter", "Karte", "Raum zurücksetzen", "Zum Titel", "Debug" };
    const bn::string_view debug_lines[] = { "Bossraum", "Alle töten", floor, item, "Zurück" };
    const int count = game::debug_menu ? 5 : 4;
    _text.generate(0, menu_top - 28, debug ? "DEBUG" : "PAUSE", _text_sprites);

    for(int i = 0; i < count; ++i)
    {
        const bn::string_view& line = debug ? debug_lines[i] : pause_lines[i];
        _menu_widths[i] = _text.width(line);
        _text.generate(0, menu_top + i * menu_step, line, _text_sprites);
    }

    _text.generate(0, 0, ">", _marks);
    _text.generate(0, 0, "<", _marks);
    _mark(game.choice);
}

// Puts the two marks around the chosen line, pointing outwards where left and right choose
void View::_mark(int choice)
{
    const int line = choice < game::choice_boss ? choice : choice - game::choice_boss;
    const bool outwards = choice == game::choice_floor || choice == game::choice_item;
    const int side = _menu_widths[line] / 2;
    constexpr int gap = 6;
    constexpr int mark_width = 6;
    constexpr int middle = 16;                     // of the sprite, whose left edge the letter stands at
    _marks[outwards].set_position(middle - side - gap - mark_width, menu_top + line * menu_step);
    _marks[! outwards].set_position(middle + side + gap, menu_top + line * menu_step);
}

void View::_write(const game::Game& game)
{
    _choice = game.choice;
    _chosen_level = game.chosen_level;
    _chosen_item = game.chosen_item;
    _text_sprites.clear();
    _marks.clear();
    _map_sprites.clear();

    switch(game.screen)
    {
    case game::Screen::title:
        _text.generate(0, 66, "START drücken", _text_sprites);
        break;

    case game::Screen::paused:
        _write_menu(game);
        break;

    case game::Screen::map:
        _text.generate(0, -66, "Karte", _text_sprites);
        _draw_map(game.world);
        break;

    case game::Screen::ending:
        _text.generate(0, -20, level_looks[game.world.level].won, _text_sprites);
        _text.generate(0, 0, "Du bist den Tiefen entkommen.", _text_sprites);
        _text.generate(0, 40, "START", _text_sprites);
        break;

    default:
        break;
    }
}

void View::_draw_map(const game::World& world)
{
    constexpr int wide = 32;
    constexpr int high = 24;
    enum MapFrame { unknown, visited, current, left_behind };
    int left = 0;
    int right = 0;
    int top = 0;
    int bottom = 0;

    for(const game::Room& room : world.floor.rooms)
    {
        left = bn::min(left, room.x);
        right = bn::max(right, room.x);
        top = bn::min(top, room.y);
        bottom = bn::max(bottom, room.y);
    }

    for(int i = 0; i < game::room_count; ++i)
    {
        const game::Room& room = world.floor.rooms[i];

        if(! world.on_map(i))
        {
            continue;
        }

        const int x = room.x * wide - (left + right) * wide / 2;
        const int y = room.y * high - (top + bottom) * high / 2 + 8;
        const auto show = [&](const bn::sprite_item& item, int frame, int lift = 0)
        {
            bn::sprite_ptr sprite = item.create_sprite(x, y - lift, frame);
            sprite.set_z_order(-_map_sprites.size());
            _map_sprites.push_back(bn::move(sprite));
        };
        show(bn::sprite_items::map, i == world.room ? current : room.visited ? visited : unknown);

        if(i == world.floor.boss)
        {
            show(level_looks[world.level].helper, 0, 9);
        }

        if(world.has_loot(i))
        {
            show(bn::sprite_items::map, left_behind);
        }
    }
}

void View::_draw_world(const game::World& world)
{
    if(_in_well != world.in_well)
    {
        // In and out of the well, in the dark: what showed goes before the new pictures come
        _water.reset();
        _wader.reset();
        _background.reset();
        _stage.reset();
        bn::core::update();
        _make_background(world);
        _stage.emplace(_camera);
        _stage->slash.set_bg_priority(3);
    }

    if(! _in_well)
    {
        _draw_room(world);
        _draw_drop(world);
    }

    _draw_bursts(world);
    _draw_player(world);

    if(_in_well)
    {
        _draw_wader(world);
    }

    if(_water)
    {
        _move_water();
    }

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

    if(stage.room != world.room || stage.level != world.level)
    {
        if(stage.room >= 0)
        {
            const bool climbs = stage.level != world.level;

            if(climbs)
            {
                _water.reset();
                _background.reset();
            }

            stage.obstacles.clear();
            stage.dust.clear();
            stage.bursts = 0;
            stage.splinters.clear();
            bn::core::update();

            // Two pictures do not fit into video memory, so the old one went before
            if(climbs)
            {
                _make_background(world);
            }
        }

        stage.room = world.room;
        stage.level = world.level;
        stage.drop_age = -60;
        const bool flooded = _water.has_value();

        for(bn::sprite_ptr& sprite : stage.staffs)
        {
            sprite.set_item(flooded ? bn::sprite_items::staff_wet : bn::sprite_items::staff);
        }

        const game::RoomLayout& layout = world.layout();

        for(int i = 0; i < layout.obstacle_count; ++i)
        {
            const game::Obstacle& obstacle = layout.obstacles[i];
            bn::sprite_ptr sprite = placed(item_of(obstacle.look, flooded), _camera, room_order);
            stand(sprite, obstacle.footprint, obstacle.shoot_over);
            sprite.set_visible(true);
            stage.obstacles.push_back(bn::move(sprite));
        }

        // Made with the room, in the dark, as making them when a crate breaks costs a quarter of a frame
        for(int i = 0; i < max_bursts && layout.obstacle_count; ++i)
        {
            stage.dust.push_back(placed(bn::sprite_items::dust, _camera));

            for(int j = 0; j < burst_splinters; ++j)
            {
                stage.splinters.push_back(placed(bn::sprite_items::splinter, _camera));
            }
        }

        // Hidden ones would hold on to the palettes of items from other rooms
        for(int i = 0; i < game::max_loot; ++i)
        {
            stage.loot[i].set_item(bn::sprite_items::pickup);
            stage.lying[i] = -1;
        }

        for(bn::sprite_ptr& sprite : stage.enemies)
        {
            sprite.set_item(bn::sprite_items::zombie);
        }

        // Hidden in all other rooms, the boss would hold on to a tenth of the video memory there
        const bool boss_here = world.room == world.floor.boss;
        stage.boss.set_item(boss_here ? level_looks[world.level].boss : bn::sprite_items::zombie);
        stage.boss_shadow.set_item(boss_here ? bn::sprite_items::boss_shadow : bn::sprite_items::shadow);

        // The boss spits yellow, a mage shoots red
        for(int i = 0; i < game::max_enemy_shots; ++i)
        {
            stage.globs[i] = false;
            stage.enemy_shots[i].set_item(bn::sprite_items::enemy_shot, world.room == world.floor.boss ? 0 : 1);
        }
    }

    for(int i = 0; i < world.layout().obstacle_count; ++i)
    {
        const game::Standing& obstacle = world.obstacles[i];

        if(obstacle.broken)
        {
            stage.obstacles[i].set_visible(false);
        }
        else if(obstacle.movable)
        {
            stage.obstacles[i].set_visible(true);
            stand(stage.obstacles[i], obstacle.footprint, obstacle.shoot_over);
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
            enemy_in_door |= enemy.state == game::EnemyState::entering;
        }

        const bool wave_door = side == world.wave_side && ! world.waiting && (world.wave_left || enemy_in_door);
        const int frame = wave_door || state == game::DoorState::open ? 2 : state == game::DoorState::exit ? 3 :
                          state == game::DoorState::locked ? 1 : 0;
        show_frame(sprite, (i % 2 ? bn::sprite_items::door_side : bn::sprite_items::door), frame);
    }

    const game::Room& room = world.floor.rooms[world.room];

    if(room.chest != game::Chest::none)
    {
        show_frame(stage.obstacles[world.layout().chest], item_of(game::Look::chest, _water.has_value()), int(room.chest) - 1);
    }

    for(int i = 0; i < game::max_loot; ++i)
    {
        const game::Pickup& pickup = room.loot[i];
        bn::sprite_ptr& sprite = stage.loot[i];
        const bool lies = pickup.kind != game::PickupKind::none;
        const int item = look_of(pickup.kind, pickup.item);
        const int lying = item >= 0 ? game::item_count + item : int(pickup.kind);

        // An empty place gives back the palette of the item that lay there
        if(lying != stage.lying[i])
        {
            const bn::sprite_item& look = item >= 0 ? item_looks[item].picture : bn::sprite_items::pickup;
            stage.lying[i] = lying;
            sprite.set_visible(lies);
            show_frame(sprite, look, item >= 0 || ! lies ? 0 : int(pickup.kind) - 1);
            sprite.set_palette(look.palette_item());
        }

        if(lies)
        {
            sprite.set_position(screen(pickup.position, 4));
            sprite.set_z_order(depth_order(pickup.position, 3));
        }
    }
}

// In the Depths water drips from the ceiling. It changes nothing in the game, so no rule knows of it.
void View::_draw_drop(const game::World& world)
{
    constexpr int fall = 24;
    constexpr int splash_step = 5;
    constexpr int ceiling = 30;
    Stage& stage = *_stage;

    if(world.level)
    {
        stage.drop.set_visible(false);
        return;
    }

    if(++stage.drop_age == 0)
    {
        const game::Rect& floor = game::playfield;
        const int x = floor.x + 4 + _random.get_int(floor.w - 8);
        const int y = floor.y + 4 + _random.get_int(floor.h - 8);

        if(! world.is_free({ x - 3, y - 3, 6, 6 }))
        {
            --stage.drop_age;
            return;
        }

        stage.drop_spot = { x * game::unit, y * game::unit };
        stage.drop.set_z_order(depth_order(stage.drop_spot, 0));
        stage.drop.set_visible(true);
    }

    if(stage.drop_age < 0)
    {
        return;
    }

    const int splash = (stage.drop_age - fall) / splash_step;

    if(splash > 2)
    {
        stage.drop.set_visible(false);
        stage.drop_age = -60 - _random.get_int(121);
        return;
    }

    const int left = bn::max(fall - stage.drop_age, 0);
    stage.drop.set_position(screen(stage.drop_spot, 3 + ceiling * left / fall));
    show_frame(stage.drop, bn::sprite_items::drop, left ? 0 : 1 + splash);
}

// A broken crate bursts into splinters that fly, bounce once and lie, and a puff of dust. All follows from its age.
void View::_draw_bursts(const game::World& world)
{
    Stage& stage = *_stage;
    int bursts = 0;

    for(int i = 0; i < world.layout().obstacle_count && bursts < max_bursts; ++i)
    {
        const game::Standing& obstacle = world.obstacles[i];

        if(! obstacle.breaking)
        {
            continue;
        }

        const int age = game::breaking_frames - obstacle.breaking;
        const game::Rect& size = world.layout().obstacles[i].footprint;
        const int x = obstacle.position.x / game::unit + size.w / 2 - room_centre_x;
        const int y = obstacle.position.y / game::unit + size.h / 2 - room_centre_y;
        const int order = room_order - (y + room_centre_y + size.h);
        bn::sprite_ptr& cloud = stage.dust[bursts];
        cloud.set_visible(age < 20);

        if(age % 5 <= 1)
        {
            cloud.set_position(x, y - 6);
            cloud.set_z_order(order);
            show_frame(cloud, bn::sprite_items::dust, bn::min(age / 5, 3));
        }

        for(int j = 0; j < burst_splinters; ++j)
        {
            // Sixteenths of a pixel per frame, and how high it is thrown
            constexpr struct { signed char x; signed char y; signed char up; } throws[burst_splinters] = {
                { -21, -4, 34 }, { 18, -7, 38 }, { -10, 7, 28 }, { 23, 4, 30 }, { 2, -5, 46 } };
            constexpr int pull = 3;
            const int up = throws[j].up;
            const int flight = 2 * up / pull;
            const int second = age - flight;
            const int height = second < 0 ? up * age - pull * age * age / 2 :
                                            bn::max(up / 2 * second - pull * second * second / 2, 0);
            const int way = bn::min(age, flight + flight / 2);
            const bool flies = second < flight / 2;
            const int turn = (flies ? (age + j) / 3 : flight / 6) + j;
            bn::sprite_ptr& splinter = stage.splinters[bursts * burst_splinters + j];
            splinter.set_visible(age < game::breaking_frames - 10 || age % 4 < 2);
            splinter.set_position(x + throws[j].x * way / 16, y + (throws[j].y * way - height) / 16);

            // One in three changes its look in a frame, as finding tiles costs more than moving
            if(age <= 1 || (age + j) % 3 == 0)
            {
                splinter.set_z_order(order);
                splinter.set_horizontal_flip(turn / 4 % 2);
                show_frame(splinter, bn::sprite_items::splinter, j % 4 == 3 ? 3 : turn % 3);
            }
        }

        ++bursts;
    }

    for(int i = bursts; i < stage.bursts; ++i)
    {
        stage.dust[i].set_visible(false);

        for(int j = 0; j < burst_splinters; ++j)
        {
            stage.splinters[i * burst_splinters + j].set_visible(false);
        }
    }

    stage.bursts = bursts;
}

// The player stands under the water, and what sticks out of it is drawn once more above
void View::_draw_wader(const game::World& world)
{
    const game::Player& player = world.player;
    const int x = player.position.x / game::unit;
    const bool on_stairs = x >= game::well_blocks[0].x && x < game::well_blocks[1].x + game::well_blocks[1].w;
    const bool wet = ! on_stairs || player.position.y / game::unit > water_edge;
    const bn::sprite_item& item = wet ? bn::sprite_items::player_wading : bn::sprite_items::player_sword;
    show_frame(*_wader, item, player_frame(player, false, _clock));
    _wader->set_scale(player_size(world));
    _wader->set_position(_stage->player.position());
    _wader->set_horizontal_flip(_stage->player.horizontal_flip());
    _wader->set_z_order(_stage->player.z_order());
    _wader->set_visible(true);
    _stage->player_shadow.set_visible(! wet);
    _stage->slash.set_bg_priority(wading_priority);
}

void View::_move_water()
{
    // The light wanders through the first colours, the last one is the still water
    constexpr int steps = 14;
    constexpr int step_frames = 8;

    if(_clock % step_frames == 0)
    {
        const bn::span<const bn::color> still = bn::regular_bg_items::well_water.palette_item().colors_ref();
        bn::color colors[16];

        for(int i = 0; i < 16; ++i)
        {
            colors[i] = i && i <= steps ? still[1 + (i - 1 + _clock / step_frames) % steps] : still[i];
        }

        bn::bg_palette_ptr palette = _water->palette();
        palette.set_colors(colors);
    }
}

void View::_draw_player(const game::World& world)
{
    Stage& stage = *_stage;
    const game::Player& player = world.player;
    const bool armed = world.armed();
    const bn::fixed size = player_size(world);
    stage.player.set_scale(size);
    stage.player.set_position(screen(player.position) - bn::fixed_point(0, 12 * size));
    stage.player_shadow.set_scale(size);
    const bool flooded = _water && ! _in_well;
    const bn::sprite_item& item = flooded ? (armed ? bn::sprite_items::player_wet : bn::sprite_items::player_sword_wet) :
                                            (armed ? bn::sprite_items::player : bn::sprite_items::player_sword);
    show_frame(stage.player, item, player_frame(player, armed, _clock));
    stage.player.set_palette(item.palette_item());
    stage.player.set_horizontal_flip(! player.dead && ! player.hurt && player.facing == game::Side::left);
    stage.player.set_z_order(depth_order(player.position, game::player_half_height));
    stage.player.set_visible(player.dead || player.hurt || (player.invulnerable / 6) % 2 == 0);
    stage.player_shadow.set_position(screen(player.position));
    stage.player_shadow.set_visible(! flooded);

    const bool swinging = ! armed && ! player.dead && player.since_swing < game::swing_frames;
    stage.slash.set_visible(swinging);

    if(swinging)
    {
        const game::Vec direction = game::outwards(player.facing);
        const int frame = (direction.x ? 0 : 2) + (player.since_swing < game::swing_frames / 2 ? 0 : 1);
        const game::Vec middle = { player.position.x + 11 * game::unit * direction.x,
                                   player.position.y + 11 * game::unit * direction.y };
        stage.slash.set_position(screen(middle, game::shot_height));
        show_frame(stage.slash, bn::sprite_items::slash, frame);
        stage.slash.set_horizontal_flip(direction.x < 0);
        stage.slash.set_vertical_flip(direction.y < 0);
        stage.slash.set_z_order(depth_order(player.position, direction.y < 0 ? 0 : game::player_half_height + 1));
    }

    stage.take_bar.set_visible(false);

    for(int i = 0; i < game::max_staffs; ++i)
    {
        const game::Staff& staff = world.staffs[i];
        stage.staffs[i].set_visible(staff.standing && (staff.invulnerable / 6) % 2 == 0);

        if(! staff.standing)
        {
            continue;
        }

        stage.staffs[i].set_position(screen(staff.position, 15));
        stage.staffs[i].set_z_order(depth_order(staff.position, 1));

        if(staff.take > 8)
        {
            stage.take_bar.set_visible(true);
            stage.take_bar.set_position(screen(staff.position, 36));
            show_frame(stage.take_bar, bn::sprite_items::take_bar, staff.take * 8 / game::take_frames);
        }
    }
}

void View::_draw_enemies(const game::World& world)
{
    Stage& stage = *_stage;
    const bool flooded = _water && ! _in_well;

    for(int i = 0; i < game::max_enemies; ++i)
    {
        const game::Enemy& enemy = world.enemies[i];
        bn::sprite_ptr& sprite = stage.enemies[i];
        bn::sprite_ptr& ground = stage.enemy_shadows[i];
        const bool shown = enemy.state != game::EnemyState::none &&
                (enemy.state != game::EnemyState::dying || (enemy.timer / 3) % 2);
        sprite.set_visible(shown);
        ground.set_visible(shown && ! flooded);

        if(! shown)
        {
            continue;
        }

        // The slimelet's sheet looks to the left, all others to the right
        const bool looks_left = enemy.kind == game::EnemyKind::slimelet;
        sprite.set_position(screen(enemy.position, 12));
        show_frame(sprite, item_of(enemy.kind, flooded), enemy_frame(enemy, _clock + i * 7));
        sprite.set_palette(palette_of(enemy));
        sprite.set_horizontal_flip(looks_left != (enemy.facing == game::Side::left));
        sprite.set_z_order(depth_order(enemy.position, game::enemy_half_height));
        ground.set_position(screen(enemy.position));
        show_frame(ground, bn::sprite_items::shadow, game::is_helper(enemy.kind) ? 0 : 1);
    }
}

void View::_draw_boss(const game::World& world)
{
    Stage& stage = *_stage;
    const game::Boss& boss = world.boss;
    const bool shown = boss.state != game::BossState::none;

    if(! shown && ! stage.boss.visible())
    {
        return;
    }

    stage.boss.set_visible(shown);
    stage.boss_shadow.set_visible(shown && ! _water);

    if(shown)
    {
        stage.boss.set_position(screen(boss.position, 25));
        const bn::sprite_item& look = level_looks[world.level].boss;
        show_frame(stage.boss, look, boss_frame(boss, _clock));
        stage.boss.set_palette(boss.flash ? white_palette : look.palette_item());
        stage.boss.set_horizontal_flip(boss.faces_left);
        stage.boss.set_z_order(depth_order(boss.position, game::boss_half_height));
        stage.boss_shadow.set_position(screen(boss.position, -1));
    }

    constexpr int full = health_cells * 8;
    const int most = game::hit_points_of(boss.kind);
    const int filled = (boss.hit_points * full + most - 1) / most;

    for(int i = 0; i < health_cells; ++i)
    {
        stage.health[i].set_visible(boss.state == game::BossState::fighting);
        show_frame(stage.health[i], bn::sprite_items::health_bar, bn::clamp(filled - i * 8, 0, 8));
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
            stage.shots[i].set_position(screen(shot.position, game::orb_height + shot.lift));
            stage.shots[i].set_z_order(depth_order(shot.position, 6));

            if(shot.pressed)
            {
                stage.shots[i].set_affine_mat(shot.pressed_upright ? stage.pressed_beside : stage.pressed_above);
            }
            else if(stage.shots[i].affine_mat())
            {
                stage.shots[i].remove_affine_mat();
            }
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
            sprite.set_item(shot.glob ? level_looks[world.level].thrown : bn::sprite_items::enemy_shot);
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

    const int hearts = world.stats.half_hearts / 2;
    const int held = world.staffs_held();
    const bool blinks = (world.recharge / 16) % 2;
    const int icons = (((hearts * 32 + world.player.half_hearts) * 4 + held) * 4 + world.staffs_owned) * 2 + blinks;

    if(icons != stage.icons)
    {
        stage.icons = icons;

        for(int i = 0; i < max_hearts; ++i)
        {
            const int halves = bn::clamp(world.player.half_hearts - i * 2, 0, 2);
            stage.hearts[i].set_visible(i < hearts);
            show_frame(stage.hearts[i], bn::sprite_items::heart, halves);
        }

        // One for each staff: bright while held, dim while it stands, blinking while the last one comes back
        for(int i = 0; i < game::max_staffs; ++i)
        {
            stage.crystals[i].set_visible(i < world.staffs_owned || (i == 0 && blinks));
            show_frame(stage.crystals[i], bn::sprite_items::crystal, i < held ? 0 : 1);
        }
    }

    // Each number pops up large and shrinks into place
    stage.number.set_visible(world.countdown);

    if(world.countdown)
    {
        const int age = 59 - world.countdown % 60;
        show_frame(stage.number, bn::sprite_items::countdown, world.countdown / 60);
        stage.number.set_scale(age < 8 ? 2 - bn::fixed(age) / 8 : bn::fixed(1));
    }

    const int carried = look_of(world.carried, game::Item());
    const int counts = (world.keys * 16 + hearts) * 32 + carried + 1;

    if(counts != stage.counts)
    {
        const int key_x = -108 + hearts * 13;
        stage.counts = counts;
        stage.key.set_x(key_x);
        stage.keys.clear();
        _text.generate(key_x + 12, -71, bn::to_string<4>(world.keys), stage.keys);
        stage.carried.set_visible(carried >= 0);

        if(carried >= 0)
        {
            const bn::sprite_item& look = item_looks[carried].picture;
            show_frame(stage.carried, look, 0);
            stage.carried.set_palette(look.palette_item());
        }
    }

    const int named = world.found_left ? look_of(world.found_kind, world.found) : world.level_left ? game::find_count + world.level : -1;

    // One line per frame, as text is costly in a fight
    if(named != stage.named)
    {
        stage.named = named;
        stage.effect_due = named >= 0 && named < game::find_count;
        stage.name.clear();

        if(named >= game::find_count)
        {
            _text.generate(0, 62, level_looks[world.level].name, stage.name);
        }
        else if(named >= 0)
        {
            _text.generate(0, 54, item_looks[named].name, stage.name);
        }
    }
    else if(stage.effect_due && named >= 0)
    {
        stage.effect_due = false;
        _text.generate(0, 70, item_looks[named].effect, stage.name);
    }
}

void View::_play(unsigned events, int level)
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
        int level = -1;                            // the only floor it is heard on, -1 for all
    };

    using namespace bn::sound_items;

    static constexpr Entry entries[] = {
        { game::event_player_hurt, 2, { player_hurt_1, player_hurt_2, player_hurt_1 }, 1, 1 },
        { game::event_boss_dies, 1, { boss_dies, boss_dies, boss_dies }, 1, 1, 0 },
        { game::event_boss_dies, 1, { rat_dies, rat_dies, rat_dies }, 1, 1, 1 },
        { game::event_boss_appears, 1, { boss_appears, boss_appears, boss_appears }, 1, 1 },
        { game::event_exit_appears, 1, { exit_appears, exit_appears, exit_appears }, 0.6, 1 },
        { game::event_staffs_gone, 1, { staff_gone, staff_gone, staff_gone }, 0.8, 1 },
        { game::event_staff_breaks, 1, { staff_break, staff_break, staff_break }, 1, 1 },
        { game::event_staff_charged, 1, { staff_charged, staff_charged, staff_charged }, 0.6, 1 },
        { game::event_staff_hit, 1, { staff_hit, staff_hit, staff_hit }, 1, 1 },
        { game::event_staff_set, 1, { staff_set, staff_set, staff_set }, 1, 1 },
        { game::event_unlock, 1, { door_unlock, door_unlock, door_unlock }, 0.8, 1 },
        { game::event_chest_opens, 1, { chest_open, chest_open, chest_open }, 0.8, 1 },
        { game::event_door_opens, 1, { door_open, door_open, door_open }, 0.8, 1 },
        { game::event_door_closes, 1, { door, door, door }, 0.8, 1 },
        { game::event_obstacle_breaks, 1, { obstacle_break, obstacle_break, obstacle_break }, 1, 1 },
        { game::event_pickup, 1, { pickup, pickup, pickup }, 0.6, 1 },
        { game::event_heal, 1, { heal, heal, heal }, 0.8, 1 },
        { game::event_item_drops, 1, { item_drop, item_drop, item_drop }, 1, 1 },
        { game::event_swing, 1, { swing, swing, swing }, 0.7, 1 },
        { game::event_boss_shot, 1, { boss_shot, boss_shot, boss_shot }, 0.8, 1, 0 },
        { game::event_boss_shot, 1, { rat_shot, rat_shot, rat_shot }, 0.8, 1, 1 },
        { game::event_enemy_dies, 1, { enemy_dies, enemy_dies, enemy_dies }, 0.8, 1 },
        { game::event_skeleton_dies, 1, { skeleton_dies, skeleton_dies, skeleton_dies }, 0.8, 1 },
        { game::event_slimelet_dies, 1, { slimelet_dies, slimelet_dies, slimelet_dies }, 0.7, 1, 0 },
        { game::event_slimelet_dies, 1, { ratling_dies, ratling_dies, ratling_dies }, 0.7, 1, 1 },
        { game::event_glob_lands, 1, { glob_splat, glob_splat, glob_splat }, 0.6, 1, 0 },
        { game::event_glob_lands, 1, { bag_split, bag_split, bag_split }, 0.6, 1, 1 },
        { game::event_boss_idle, 2, { boss_idle_1, boss_idle_2, boss_idle_1 }, 0.7, 1, 0 },
        { game::event_boss_idle, 2, { rat_idle_1, rat_idle_2, rat_idle_1 }, 0.7, 1, 1 },
        { game::event_enemy_idle, 2, { enemy_idle_1, enemy_idle_2, enemy_idle_1 }, 0.6, 1 },
        { game::event_skeleton_idle, 2, { skeleton_idle_1, skeleton_idle_2, skeleton_idle_1 }, 0.6, 1 },
        { game::event_slimelet_idle, 2, { boss_idle_1, boss_idle_2, boss_idle_1 }, 0.4, 2, 0 },
        { game::event_slimelet_idle, 2, { rat_idle_1, rat_idle_2, rat_idle_1 }, 0.4, 2, 1 },
        { game::event_enemy_hurt, 1, { enemy_hurt, enemy_hurt, enemy_hurt }, 0.6, 1 },
        { game::event_skeleton_hurt, 1, { skeleton_hurt, skeleton_hurt, skeleton_hurt }, 0.6, 1 },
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

        if((events & entry.event) && (entry.level < 0 || entry.level == level))
        {
            const bn::sound_item& sound = entry.sounds[_random.get_int(entry.takes)];
            const bn::fixed speed = entry.speed * (bn::fixed(1) + bn::fixed(_random.get_int(13) - 6) / 100);
            sound.play_with_priority(entry_count - i, entry.volume, speed, 0);
            ++played;
        }
    }
}
