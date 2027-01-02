#include "view.h"

#include "licences.h"

#include <algorithm>

#include "bn_array.h"
#include "bn_bg_palette_ptr.h"
#include "bn_bg_palettes.h"
#include "bn_bgs_mosaic.h"
#include "bn_bit.h"
#include "bn_blending.h"
#include "bn_rect_window.h"
#include "bn_regular_bg_item.h"
#include "bn_regular_bg_map_cell_info.h"
#include "bn_regular_bg_map_item.h"
#include "bn_regular_bg_map_ptr.h"
#include "bn_window.h"
#include "bn_color.h"
#include "bn_core.h"
#include "bn_hdma.h"
#include "bn_math.h"
#include "bn_display.h"
#include "bn_dmg_music.h"
#include "bn_dmg_music_items_box_theme.h"
#include "bn_dmg_music_items_box_victory.h"
#include "bn_music.h"
#include "bn_music_items.h"
#include "bn_sound.h"
#include "bn_sound_items.h"
#include "bn_sprite_palette_item.h"
#include "bn_sprite_palette_ptr.h"
#include "bn_sprite_palettes.h"
#include "bn_sprites_mosaic.h"
#include "bn_sprite_tiles_ptr.h"
#include "bn_string.h"

#include "common_variable_8x16_sprite_font.h"

#include "bn_bg_palette_items_box_shades.h"
#include "bn_regular_bg_tiles_items_box_tiles.h"
#include "bn_regular_bg_items_courtyard.h"
#include "bn_regular_bg_items_game_box.h"
#include "bn_regular_bg_items_cistern_walls.h"
#include "bn_regular_bg_items_cistern_water.h"
#include "bn_regular_bg_items_room_cistern.h"
#include "bn_regular_bg_items_room_crypt.h"
#include "bn_regular_bg_items_room_threshold.h"
#include "bn_regular_bg_items_room_depths.h"
#include "bn_regular_bg_items_light.h"
#include "bn_regular_bg_items_menu.h"
#include "bn_regular_bg_items_menu_debug.h"
#include "bn_regular_bg_items_title.h"
#include "bn_regular_bg_items_story_collapse.h"
#include "bn_regular_bg_items_story_forest.h"
#include "bn_regular_bg_items_story_ruins.h"
#include "bn_regular_bg_items_story_shaft.h"
#include "bn_regular_bg_items_well.h"
#include "bn_regular_bg_items_well_walls.h"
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
#include "bn_sprite_items_door_wet.h"
#include "bn_sprite_items_door_side_wet.h"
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
#include "bn_sprite_items_bones.h"
#include "bn_sprite_items_boss.h"
#include "bn_sprite_items_boss_shadow.h"
#include "bn_sprite_items_chest.h"
#include "bn_sprite_items_chestnut.h"
#include "bn_sprite_items_column_base.h"
#include "bn_sprite_items_column_stump.h"
#include "bn_sprite_items_crate.h"
#include "bn_sprite_items_button_a.h"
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
#include "bn_sprite_items_item_evil_spell.h"
#include "bn_sprite_items_item_eel.h"
#include "bn_sprite_items_item_evergreen.h"
#include "bn_sprite_items_item_map.h"
#include "bn_sprite_items_item_ring.h"
#include "bn_sprite_items_item_eye.h"
#include "bn_sprite_items_item_skunk.h"
#include "bn_sprite_items_item_fire_beetle.h"
#include "bn_sprite_items_item_lantern.h"
#include "bn_sprite_items_item_rotten_egg.h"
#include "bn_sprite_items_item_ham.h"
#include "bn_sprite_items_item_plague_bag.h"
#include "bn_sprite_items_item_belladonna.h"
#include "bn_sprite_items_item_game_box.h"
#include "bn_sprite_items_box_figures.h"
#include "bn_sprite_items_box_giants.h"
#include "bn_sprite_items_plague_bag.h"
#include "bn_sprite_items_lantern_mask.h"
#include "bn_sprite_items_item_wine_barrel.h"
#include "bn_sprite_items_item_wasp_nest.h"
#include "bn_sprite_items_item_dartboard.h"
#include "bn_sprite_items_wine_barrel.h"
#include "bn_sprite_items_item_cross.h"
#include "bn_sprite_items_eye.h"
#include "bn_sprite_items_eye_flying.h"
#include "bn_sprite_items_skunk.h"
#include "bn_sprite_items_skunk_wet.h"
#include "bn_sprite_items_player_outline.h"
#include "bn_sprite_items_player_sword_outline.h"
#include "bn_sprite_items_ward.h"
#include "bn_sprite_items_item_ferry_coin.h"
#include "bn_sprite_items_item_frog.h"
#include "bn_sprite_items_item_glass_ball.h"
#include "bn_sprite_items_item_goblin_juice.h"
#include "bn_sprite_items_item_key_ring.h"
#include "bn_sprite_items_item_package.h"
#include "bn_sprite_items_item_speed_book.h"
#include "bn_sprite_items_item_box.h"
#include "bn_sprite_items_item_bread.h"
#include "bn_sprite_items_item_chestnut.h"
#include "bn_sprite_items_item_dried_meat.h"
#include "bn_sprite_items_item_feather.h"
#include "bn_sprite_items_item_herbs.h"
#include "bn_sprite_items_item_music_box.h"
#include "bn_sprite_items_item_needle.h"
#include "bn_sprite_items_item_range_book.h"
#include "bn_sprite_items_item_rate_book.h"
#include "bn_sprite_items_item_snake.h"
#include "bn_sprite_items_item_sneakers.h"
#include "bn_sprite_items_item_stew.h"
#include "bn_sprite_items_key.h"
#include "bn_sprite_items_mage.h"
#include "bn_sprite_items_small_spider.h"
#include "bn_sprite_items_alchemist.h"
#include "bn_sprite_items_thrower.h"
#include "bn_sprite_items_bone.h"
#include "bn_sprite_items_cauldron.h"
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
#include "bn_sprite_items_spark.h"
#include "bn_sprite_items_splinter.h"
#include "bn_sprite_items_countdown.h"
#include "bn_sprite_items_dust.h"
#include "bn_sprite_items_rat.h"
#include "bn_sprite_items_ratling.h"
#include "bn_sprite_items_spider.h"
#include "bn_sprite_items_spiderling.h"
#include "bn_sprite_items_troll.h"
#include "bn_sprite_items_web.h"
#include "bn_sprite_items_slimelet.h"
#include "bn_sprite_items_staff.h"
#include "bn_sprite_items_staff_mask.h"
#include "bn_sprite_items_statue_niche.h"
#include "bn_sprite_items_tablet.h"
#include "bn_sprite_items_take_bar.h"
#include "bn_sprite_items_wall_broken.h"
#include "bn_sprite_items_wall_niche.h"
#include "bn_sprite_items_warrior.h"
#include "bn_sprite_items_zombie.h"
#include "bn_sprite_palette_items_enemy_black.h"
#include "bn_sprite_palette_items_enemy_blue.h"
#include "bn_sprite_palette_items_enemy_green.h"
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
    constexpr bn::fixed swelling = 1.5;            // of the shots with the frog
    constexpr int slot_x = 104;                    // in the upper right corner
    constexpr int slot_y = -64;
    constexpr int status_priority = 0;             // of the hardware's layers, 3 for the room and its figures
    constexpr int wading_priority = 1;
    constexpr int light_priority = 1;
    constexpr int room_priority = 3;
    constexpr int water_priority = 2;
    constexpr int water_edge = 47;                 // the row of the well's stairs above which they are dry
    constexpr bn::fixed music_volume = 0.5;
    constexpr int music_pieces = 4;
    constexpr int music_parts = 20;                // of one piece in the module
    constexpr int growing_frames = 42;                 // three wobbles
    constexpr int text_order = -100;               // the text generator keeps only 8 bits
    constexpr int menu_step = 16;
    constexpr int ending_items_x = -56;
    constexpr int ending_figure_x = 56;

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

    // The figures' colours go from dark to light, so in these the burning ones keep their shades
    constexpr bn::color burning_colors[16] = {
        bn::color(), bn::color(4, 0, 0), bn::color(8, 0, 0), bn::color(11, 0, 0), bn::color(14, 0, 0), bn::color(17, 0, 0),
        bn::color(20, 1, 1), bn::color(22, 1, 1), bn::color(24, 2, 1), bn::color(26, 3, 2), bn::color(28, 4, 3),
        bn::color(29, 6, 4), bn::color(31, 8, 5), bn::color(31, 11, 7), bn::color(31, 14, 9), bn::color(31, 18, 12)
    };
    constexpr bn::sprite_palette_item burning_palette(burning_colors, bn::bpp_mode::BPP_4);

    constexpr bn::color poisoned_colors[16] = {
        bn::color(), bn::color(0, 4, 0), bn::color(0, 7, 1), bn::color(1, 9, 1), bn::color(1, 11, 2), bn::color(2, 13, 2),
        bn::color(2, 15, 2), bn::color(3, 17, 3), bn::color(4, 19, 3), bn::color(5, 21, 4), bn::color(7, 23, 5),
        bn::color(9, 25, 6), bn::color(12, 27, 8), bn::color(15, 29, 10), bn::color(18, 30, 13), bn::color(23, 31, 17)
    };
    constexpr bn::sprite_palette_item poisoned_palette(poisoned_colors, bn::bpp_mode::BPP_4);

    // The colours of a tinted figure, from half (16) to the full (32) tint over a brown like that of all figures
    void tint(bn::sprite_palette_ptr& palette, const bn::color (&full)[16], int strength)
    {
        bn::array<bn::color, 16> colors;

        for(int i = 1; i < 16; ++i)
        {
            const auto mixed = [&](int own, int tinted) { return own + (tinted - own) * strength / 32; };
            colors[i] = bn::color(mixed(i * 3 / 2, full[i].red()), mixed(i * 9 / 8, full[i].green()), mixed(i, full[i].blue()));
        }

        palette.set_colors(colors);
    }

    // The font uses two colours, its letters and their shade
    constexpr bn::color chosen_colors[16] = {
        bn::color(), bn::color(), bn::color(), bn::color(), bn::color(), bn::color(), bn::color(), bn::color(),
        bn::color(), bn::color(), bn::color(), bn::color(), bn::color(6, 3, 1), bn::color(), bn::color(31, 26, 12), bn::color()
    };
    constexpr bn::sprite_palette_item chosen_palette(chosen_colors, bn::bpp_mode::BPP_4);

    // Butano's font with the German letters it lacks
    constexpr bn::utf8_character letters[] = {
        "Á", "É", "Í", "Ó", "Ú", "Ü", "Ñ", "á", "é", "í", "ó", "ú", "ü", "ñ", "¡", "¿", "ä", "ö", "ß", "ã"
    };
    constexpr bn::span<const bn::utf8_character> letter_span(letters);
    constexpr auto letter_map = bn::utf8_characters_map<letter_span>();
    constexpr int common_widths = sizeof(common::variable_8x16_sprite_font_character_widths);

    struct Widths
    {
        int8_t values[common_widths + 4];
    };

    constexpr Widths make_widths()
    {
        Widths result = {};

        for(int i = 0; i < common_widths + 4; ++i)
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
        const char* name[2];                       // German, English
        const char* effect[2];
    };

    // In the order of game::Item
    constexpr ItemLook item_looks[] = {
        { bn::sprite_items::item_feather, { "Feder", "Feather" },
          { "Etwas schneller", "A bit faster" } },
        { bn::sprite_items::item_sneakers, { "Siebenmeilen-Sneaker", "Seven-League Sneakers" },
          { "Viel schneller", "Much faster" } },
        { bn::sprite_items::item_dried_meat, { "Dörrfleisch", "Jerky" },
          { "Ein Herz mehr", "One more heart" } },
        { bn::sprite_items::item_stew, { "Eintopf mit Allem", "Stew with Everything" },
          { "Mehr Schaden, ein Herz mehr", "More damage, one more heart" } },
        { bn::sprite_items::item_bread, { "Power Brot", "Power Bread" },
          { "Mehr Schaden, ein Herz mehr", "More damage, one more heart" } },
        { bn::sprite_items::item_bean, { "Zauberbohne", "Magic Bean" },
          { "Viel mehr Schaden, ein Herz mehr", "Much more damage, one more heart" } },
        { bn::sprite_items::item_needle, { "Blutnadel", "Blood Needle" },
          { "Anderthalbfacher Schaden", "Damage times one and a half" } },
        { bn::sprite_items::item_box, { "Zauberkasten", "Magic Kit" },
          { "Verbessert alles", "Improves everything" } },
        { bn::sprite_items::item_music_box, { "Musikschachtel", "Music Box" },
          { "Verbessert alles", "Improves everything" } },
        { bn::sprite_items::item_snake, { "Dreizüngige Schlange", "Three-Tongued Snake" },
          { "Schüsse fächern sich auf", "Shots fan out" } },
        { bn::sprite_items::item_ball, { "Hüpfball", "Bouncy Ball" },
          { "Schüsse prallen von Wänden ab", "Shots bounce off walls" } },
        { bn::sprite_items::item_arrow, { "Geisterpfeil", "Ghost Arrow" },
          { "Schüsse durchdringen Gegner", "Shots pierce enemies" } },
        { bn::sprite_items::item_chestnut, { "Kastanie", "Chestnut" },
          { "Manche Schüsse treffen härter", "Some shots hit harder" } },
        { bn::sprite_items::item_frog, { "Aufgeblasener Frosch", "Puffed-Up Frog" },
          { "Größere Schüsse", "Bigger shots" } },
        { bn::sprite_items::item_package, { "Box", "Box" },
          { "Enthält ein paar Dinge", "Holds a few things" } },
        { bn::sprite_items::item_goblin_juice, { "Koboldsaft (Mate)", "Goblin Juice (Mate)" },
          { "Höchsttempo für zehn Räume", "Top speed for ten rooms" } },
        { bn::sprite_items::item_ferry_coin, { "Münze für den Fährmann", "Coin for the Ferryman" },
          { "Ein Extraleben", "An extra life" } },
        { bn::sprite_items::item_key_ring, { "Schlüsselbund", "Bunch of Keys" },
          { "Zehn Schlüssel mehr", "Ten more keys" } },
        { bn::sprite_items::item_evil_spell, { "Böser Spruch", "Wicked Spell" },
          { "Etwas langsamer", "A bit slower" } },
        { bn::sprite_items::item_eel, { "Welliger Aal", "Wavy Eel" },
          { "Schüsse fliegen in Wellen", "Shots fly in waves" } },
        { bn::sprite_items::item_evergreen, { "Immergrünes Herz", "Evergreen Heart" },
          { "Heilt dich mit der Zeit", "Heals you over time" } },
        { bn::sprite_items::item_map, { "Dungeon Karte", "Dungeon Map" },
          { "Zeigt alle Räume der Etage", "Shows every room of the floor" } },
        { bn::sprite_items::item_ring, { "Schutzring mit Mondstein", "Moonstone Ward Ring" },
          { "Wehrt manche Geschosse ab", "Fends off some projectiles" } },
        { bn::sprite_items::item_eye, { "Glotzi", "Goggler" },
          { "Schützt dich erst, kämpft später", "Protects you first, fights later" } },
        { bn::sprite_items::item_skunk, { "Stinki", "Stinky" },
          { "Stinki kämpft manchmal mit", "Stinky sometimes joins the fight" } },
        { bn::sprite_items::item_fire_beetle, { "Glutkäfer", "Ember Beetle" },
          { "Treffer setzen Gegner in Brand", "Hits set enemies on fire" } },
        { bn::sprite_items::item_wine_barrel, { "Weinfass", "Wine Barrel" },
          { "Wirft schwere Fässer", "Throws heavy barrels" } },
        { bn::sprite_items::item_wasp_nest, { "Wespennest", "Wasps' Nest" },
          { "Schüsse kreisen um dich", "Shots circle around you" } },
        { bn::sprite_items::item_dartboard, { "Dartscheibe", "Dartboard" },
          { "Schüsse suchen sich Gegner", "Shots seek out enemies" } },
        { bn::sprite_items::item_lantern, { "Höllenlaterne", "Hell Lantern" },
          { "Wer dir nahe kommt, brennt", "Burns whoever comes near" } },
        { bn::sprite_items::item_rotten_egg, { "Faules Ei", "Rotten Egg" },
          { "Wer dich berührt, wird vergiftet", "Whoever touches you is poisoned" } },
        { bn::sprite_items::item_ham, { "Magischer Schinken", "Magic Ham" },
          { "Vergiftungen dauern kürzer", "Poison wears off sooner" } },
        { bn::sprite_items::item_plague_bag, { "Pestsack", "Plague Sack" },
          { "Wirft Säcke, die vergiften", "Throws sacks that poison" } },
        { bn::sprite_items::item_belladonna, { "Tollkirsche", "Deadly Nightshade" },
          { "Schüsse wechseln ihre Wirkung", "Shots keep changing their effect" } },
        { bn::sprite_items::item_game_box, { "Verzauberte Spielbox", "Enchanted Game Box" },
          { "Sie hält eine ganze Welt in sich", "It holds a whole world within" } },
        { bn::sprite_items::item_speed_book, { "Zauberbuch: Kunst des Laufens", "Spellbook: The Art of Running" },
          { "R: Etwas schneller", "R: A bit faster" } },
        { bn::sprite_items::item_range_book, { "Zauberbuch: Auf Distanz schießen", "Spellbook: Shooting from Afar" },
          { "R: Schüsse fliegen weiter", "R: Shots fly farther" } },
        { bn::sprite_items::item_damage_book, { "Zauberbuch: Schwer verletzen", "Spellbook: Grievous Wounds" },
          { "R: Mehr Schaden", "R: More damage" } },
        { bn::sprite_items::item_rate_book, { "Zauberbuch: Schneller zaubern", "Spellbook: Faster Casting" },
          { "R: Schießt öfter", "R: Shoots more often" } },
        { bn::sprite_items::item_herbs, { "Heilkräuter im Glas", "Jar of Healing Herbs" },
          { "R: Füllt alle Herzen", "R: Fills all hearts" } },
        { bn::sprite_items::item_glass_ball, { "Glaskugel", "Crystal Ball" },
          { "R: Tauscht aus, was im Raum liegt", "R: Swaps what lies in the room" } },
        { bn::sprite_items::item_cross, { "Kruzefix", "Crucifix" },
          { "R: Setzt alle Gegner in Brand", "R: Sets all enemies on fire" } },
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
        const bn::regular_bg_item* walls;          // over the water
        const bn::sprite_item& boss;
        const bn::sprite_item& thrown;
        const char* name[2];                       // German, English
    };

    constexpr LevelLook level_looks[] = {
        { bn::regular_bg_items::room_depths, nullptr, nullptr, bn::sprite_items::boss, bn::sprite_items::glob,
          { "Die Tiefen", "The Depths" } },
        { bn::regular_bg_items::room_cistern, &bn::regular_bg_items::cistern_water, &bn::regular_bg_items::cistern_walls,
          bn::sprite_items::rat, bn::sprite_items::bag, { "Zisterne", "Cistern" } },
        { bn::regular_bg_items::room_crypt, nullptr, nullptr, bn::sprite_items::spider, bn::sprite_items::web, { "Krypta", "Crypt" } },
        { bn::regular_bg_items::room_threshold, nullptr, nullptr, bn::sprite_items::troll, bn::sprite_items::bones,
          { "Schwelle", "Threshold" } },
    };
    static_assert(sizeof(level_looks) / sizeof(level_looks[0]) == game::level_count);

    // The picture of the game box. While one room gives way to the next, both lie side by side in its map
    constexpr int dissolve_greens = 8;              // steps from the own colours to the green ones
    int dissolve_step = 0;

    // The four shades of the first Game Boy, the darkest one black as the picture ends in it
    void to_box_shades(bn::span<bn::color> colours)
    {
        constexpr bn::color shades[] = { bn::color(0, 0, 0), bn::color(4, 9, 4), bn::color(11, 15, 5), bn::color(20, 23, 7) };
        const int green = bn::min(dissolve_step, dissolve_greens);
        const int darker = dissolve_step - green;

        for(bn::color& colour : colours)
        {
            // Their light, the dungeon being dark: a shade more for every few levels
            const int light = (colour.red() * 2 + colour.green() * 5 + colour.blue()) / 8;
            const int shade = light < 3 ? 0 : light < 7 ? 1 : light < 13 ? 2 : 3;
            const bn::color to = shades[bn::max(shade - darker, 0)];
            colour = bn::color(colour.red() + (to.red() - colour.red()) * green / dissolve_greens,
                               colour.green() + (to.green() - colour.green()) * green / dissolve_greens,
                               colour.blue() + (to.blue() - colour.blue()) * green / dissolve_greens);
        }
    }

    constexpr int box_map_side = 32;
    constexpr int box_width = game::box_columns;    // in tiles
    constexpr int box_height = game::box_rows + 1;  // with the row of the hearts above the room
    constexpr int box_x = 60 - bn::display::width() / 2;   // its upper left corner in the opening of the device
    constexpr int box_y = 27 - bn::display::height() / 2;
    constexpr int box_way = 350;                    // rows of the device that pass before it stands still
    constexpr int box_text_row = 12;                // of the title, two rows that blink
    enum BoxTile { box_floor = 1, box_wall, box_gate, box_letters, box_title = box_letters + 'z' - '!' + 1,
                   box_icons = box_title + box_width * box_height, box_line = box_icons + game::box_stats, box_healing };
    enum BoxFigure { box_front, box_back, box_side, box_sword = box_side + 2, box_sword_down, box_orb, box_skeleton, box_heart, box_no_heart, box_eyes, box_lying = box_eyes + 2,
                     box_bone, box_numbers = box_bone + 3 };
    enum BoxGiant { box_giant, box_giant_dazed, box_slime };
    enum BoxSprite { box_player, box_blade, box_flying, box_thrown = box_flying + game::box_most_shots, box_first_heart, box_first_number = box_first_heart + game::box_hearts + game::box_most_ups,
                     box_first_skeleton = box_first_number + 3, box_sprite_count = box_first_skeleton + game::box_most_skeletons };
    alignas(int) BN_DATA_EWRAM_BSS bn::regular_bg_map_cell box_cells[box_map_side * box_map_side];

    void put_tile(int column, int row, int tile)
    {
        bn::regular_bg_map_cell_info info;
        info.set_tile_index(tile);
        box_cells[row * box_map_side + column] = info.cell();
    }

    void put_text(int column, int row, const bn::string_view& text)
    {
        for(const char letter : text)
        {
            if(letter != ' ')
            {
                put_tile(column, row, box_letters + letter - '!');
            }

            ++column;
        }
    }

    void put_text(int row, const bn::string_view& text)
    {
        put_text((box_width - text.size()) / 2, row, text);
    }

    void put_choices(const bn::string_view* lines, int count, int chosen)
    {
        for(int i = 0; i < count; ++i)
        {
            put_text(3, 2 + 2 * i, lines[i]);
        }

        put_text(1, 2 + 2 * chosen, ">");
    }

    // At the lower edge of the menu, two beside each other
    void put_stats(const game::BoxGame& box)
    {
        constexpr bn::string_view names[] = { "DMG", "RATE", "SPD", "HP" };

        for(int column = 0; column < box_width; ++column)
        {
            put_tile(column, box_height - 6, box_line);
        }

        for(int i = 0; i < game::box_stats; ++i)
        {
            const int column = i % 2 * 8;
            const int row = box_height - 4 + i / 2 * 2;
            const bool health = game::BoxStat(i) == game::BoxStat::health;
            put_tile(column, row, box_icons + i);
            put_text(column + 1, row, names[i]);
            put_tile(column + 6, row, box_letters + '0' - '!' + (health ? box.most_hearts() : 1 + box.ups[i]));
        }
    }

    void put_room(const game::BoxGame& box, int left)
    {
        for(int row = 0; row < game::box_rows; ++row)
        {
            for(int column = 0; column < box_width; ++column)
            {
                const bool door = row == game::box_door_row && (column == 0 || column == box_width - 1);
                put_tile(left + column, 1 + row, ! box.wall(column, row) ? box_floor : door ? box_gate : box_wall);
            }
        }

        if(box.heart_lies)
        {
            put_tile(left + box.heart_column, 1 + box.heart_row, box_healing);
        }

        if(box.up_lies)
        {
            put_tile(left + box.up_column, 1 + box.up_row, box_icons + int(box.up));
        }
    }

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

    // In steps of 4 px, as every new order of a flying shot costs a hundredth of a frame
    [[nodiscard]] int shot_order(const game::Vec& position, int offset)
    {
        return depth_order(position, offset) & ~3;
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
        sprite.set_mosaic_enabled(true);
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

    // The Tollkirsche's rainbow: the colours of the figure's own palette go through all hues
    void turn_hues(const bn::sprite_ptr& figure, bool turns, int clock)
    {
        constexpr int round = 90;
        bn::sprite_palette_ptr palette = figure.palette();
        palette.set_hue_shift_intensity(turns ? bn::fixed(clock % round) / round : bn::fixed(0));
    }

    void take_look(bn::sprite_ptr& sprite, const bn::sprite_ptr& other)
    {
        sprite.set_tiles(other.shape_size(), other.tiles());
        sprite.set_palette(other.palette());
    }

    // Cheaper than finding them again
    void share_tiles(bn::sprite_ptr& sprite, const bn::sprite_ptr& other)
    {
        if(sprite.tiles() != other.tiles())
        {
            sprite.set_tiles(other.tiles());
        }
    }

    // Puts an obstacle where its footprint lies. A low one sorts by its back edge: figures behind it stay behind,
    // shots over it are in front
    void stand(bn::sprite_ptr& sprite, const game::Rect& footprint, bool low)
    {
        const int bottom = footprint.y + footprint.h;
        sprite.set_position(footprint.x + footprint.w / 2 - room_centre_x, bottom - sprite.shape_size().height() / 2 - room_centre_y);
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
                                                            &bn::sprite_items::mage, &bn::sprite_items::small_spider,
                                                            &bn::sprite_items::alchemist, &bn::sprite_items::thrower, &bn::sprite_items::slimelet,
                                                            &bn::sprite_items::ratling, &bn::sprite_items::spiderling };
        static constexpr const bn::sprite_item* wet_items[] = { &bn::sprite_items::zombie_wet, &bn::sprite_items::warrior_wet,
                                                                &bn::sprite_items::mage_wet, &bn::sprite_items::small_spider,
                                                                &bn::sprite_items::alchemist, &bn::sprite_items::thrower, &bn::sprite_items::slimelet,
                                                                &bn::sprite_items::ratling, &bn::sprite_items::spiderling };
        static_assert(sizeof(items) / sizeof(items[0]) == int(game::EnemyKind::spiderling) + 1);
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
        case game::EnemyColour::green:
            return bn::sprite_palette_items::enemy_green;
        case game::EnemyColour::black:
            return bn::sprite_palette_items::enemy_black;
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
            return (view + 1) * 4 + player.walked / (8 * game::unit) % 4;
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
        const int step = enemy.stands ? 0 : cycle[(clock / 10) % 4];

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

    // The slime's shots are yellow, the rat's red as every enemy's, the spider's white, the troll's orange as every cauldron's
    [[nodiscard]] int shot_frame(const game::World& world)
    {
        return world.room == world.floor.boss ? world.level : 1;
    }

    [[nodiscard]] int boss_frame(const game::Boss& boss, int clock)
    {
        const bool spider = boss.kind == game::BossKind::spider;

        if(boss.state == game::BossState::dying)
        {
            return (spider ? 16 : 12) + bn::min((game::boss_dying_frames - boss.timer) / 15, 3);
        }

        if(boss.attacking && boss.attack == game::BossAttack::leap)
        {
            // Crouched before and after, its legs spread in the air
            return boss.height() ? 7 : 5;
        }

        if(boss.attacking)
        {
            const bool spits = boss.attack == game::BossAttack::burst && boss.kind != game::BossKind::troll;
            const bool throws = boss.attack == game::BossAttack::globs || boss.attack == game::BossAttack::cauldron;
            const int row = boss.kind == game::BossKind::rat ? 1 : spider ? (spits ? 3 : 2) : spits || throws ? 2 : 1;
            return row * 4 + bn::min((game::boss_attack_frames - boss.attacking) / 8, 3);
        }

        return boss.rest ? 2 : (clock / 12) % 4;
    }
}

View::Stage::Stage(const bn::camera_ptr& camera) :
    player(placed(bn::sprite_items::player, camera)),
    player_shadow(shadow(bn::sprite_items::shadow, camera)),
    outline(shadow(bn::sprite_items::player_outline, camera)),
    bag(placed(bn::sprite_items::shot, camera)),
    eye(placed(bn::sprite_items::eye, camera)),
    eye_shadow(shadow(bn::sprite_items::shadow, camera)),
    skunk(placed(bn::sprite_items::skunk, camera)),
    skunk_shadow(shadow(bn::sprite_items::shadow, camera)),
    slash(placed(bn::sprite_items::slash, camera)),
    take_bar(placed(bn::sprite_items::take_bar, camera, status_order)),
    button(placed(bn::sprite_items::button_a, camera, status_order)),
    boss(placed(bn::sprite_items::boss, camera)),
    boss_shadow(shadow(bn::sprite_items::boss_shadow, camera)),
    key(fixed_icon(bn::sprite_items::key, -68, -71)),
    slot(fixed_icon(bn::sprite_items::slot, slot_x, slot_y)),
    slot_back(fixed_icon(bn::sprite_items::slot, slot_x, slot_y)),
    carried(fixed_icon(bn::sprite_items::item_herbs, slot_x, slot_y)),
    number(fixed_icon(bn::sprite_items::countdown, 0, 0)),
    drop(placed(bn::sprite_items::drop, camera)),
    tumbling(bn::sprite_affine_mat_ptr::create()),
    turning(bn::sprite_affine_mat_ptr::create()),
    swollen(bn::sprite_affine_mat_ptr::create()),
    pressed_beside(bn::sprite_affine_mat_ptr::create()),
    pressed_above(bn::sprite_affine_mat_ptr::create())
{
    show_frame(slot_back, bn::sprite_items::slot, 1);
    slot_back.set_blending_enabled(true);
    slot_back.set_z_order(status_order + 1);
    carried.set_z_order(status_order - 1);
    swollen.set_scale(swelling);

    for(int i = 0; i < game::max_hearts; ++i)
    {
        hearts.push_back(fixed_icon(bn::sprite_items::heart, -110 + i * 13, -71));
    }

    for(int i = 0; i < game::max_staffs; ++i)
    {
        staffs.push_back(placed(bn::sprite_items::staff, camera));
        masks.push_back(placed(bn::sprite_items::staff_mask, camera));
        masks.back().set_window_enabled(true);
        rings.push_back(shadow(bn::sprite_items::staff_mask, camera));
        rings.back().set_z_order(door_order + 1);
        crystals.push_back(fixed_icon(bn::sprite_items::crystal, -110 + i * 13, -56));
    }

    for(int i = 0; i < 4; ++i)
    {
        circle.push_back(placed(bn::sprite_items::lantern_mask, camera));
        circle.back().set_window_enabled(true);
        circle.back().set_horizontal_flip(i % 2);
        circle.back().set_vertical_flip(i / 2);
    }

    for(int i = 0; i < game::max_loot; ++i)
    {
        loot.push_back(placed(bn::sprite_items::pickup, camera));
    }

    for(int i = 0; i < health_cells; ++i)
    {
        health.push_back(fixed_icon(bn::sprite_items::health_bar, -28 + i * 8, 72));
    }

    for(int i = 0; i < max_sparks; ++i)
    {
        sparks.push_back(placed(bn::sprite_items::spark, camera));
        sparks.back().set_bg_priority(light_priority);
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
        shots.back().remove_camera();              // which moves hidden ones too, at a twentieth of a frame for all shots
    }

    for(int i = 0; i < game::max_enemy_shots; ++i)
    {
        enemy_shots.push_back(placed(bn::sprite_items::enemy_shot, camera));
        enemy_shots.back().remove_camera();
    }

    for(int i = 0; i < flying.max_size(); ++i)
    {
        flying.push_back(placed(bn::sprite_items::enemy_shot, camera));
        flying.back().remove_camera();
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

    // The picture before stays until it is gone
    const bool dissolves = game.screen == game::Screen::box && game.box_shown < 0;

    if(dissolves)
    {
        _dissolve(game.box_dissolved());
    }
    else if(game.screen != _screen)
    {
        _change_screen(game);
    }
    else if(game.screen == game::Screen::paused && game.events)
    {
        _write(game);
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
    else if(game.screen == game::Screen::ending)
    {
        _draw_ending(game);
    }
    else if(game.screen == game::Screen::box && ! dissolves)
    {
        _draw_box(game);
    }

    _play(game.events, game.world.level);

    if(game.screen == game::Screen::playing && game.world.bag.bursts)
    {
        _play(game::event_glob_lands, int(game::BossKind::rat));
    }
}

void View::_change_screen(const game::Game& game)
{
    const bool starts = _screen == game::Screen::title || _screen == game::Screen::story;
    _screen = game.screen;
    bn::sound::stop_all();
    bn::dmg_music::stop();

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

    _text_sprites.clear();
    _menu_icons.clear();
    _stage.reset();
    _falling.reset();
    _wader.reset();
    _opening.reset();
    bn::window::outside().set_show_all();
    _figure.clear();
    _drop_background();

    bn::sprite_palettes::set_fade_intensity(0);
    bn::blending::set_fade_alpha(0);
    bn::blending::set_transparency_alpha(0.5);
    bn::bg_palettes::set_fade(bn::color(0, 0, 0), 0);
    bn::bg_palettes::set_custom_effect(nullptr);
    bn::sprite_palettes::set_custom_effect(nullptr);
    bn::bgs_mosaic::set_stretch(0);
    bn::sprites_mosaic::set_stretch(0);

    switch(game.screen)
    {
    case game::Screen::playing:
        _make_background(game.world);
        _stage.emplace(_camera);
        bn::rect_window::internal().set_camera(_camera);
        break;

    case game::Screen::story:
        _picture = -1;
        break;

    case game::Screen::title:
        _background = bn::regular_bg_items::title.create_bg(0, 0);
        break;

    case game::Screen::ending:
        _make_ending(game.world);
        break;

    case game::Screen::box:
        _background = bn::regular_bg_items::game_box.create_bg(0, 0);
        break;

    default:
        break;
    }

    if(starts && game.screen == game::Screen::playing)
    {
        bn::sound_items::story_splash.play();
    }

    _write(game);
}

// Before every change of the picture: all go at once, as the next one needs half of the video memory in one piece
void View::_drop_background()
{
    if(_water)
    {
        bn::hdma::stop();
    }

    _water.reset();
    _walls.reset();
    _light.reset();
    _box_picture.reset();
    _box_sprites.clear();
    _box_giant.reset();
    _background.reset();
    bn::core::update();                            // only this frees the memory
}

void View::_make_background(const game::World& world)
{
    _in_well = world.in_well;
    _in_courtyard = world.in_courtyard;
    _background = (_in_well ? bn::regular_bg_items::well : _in_courtyard ? bn::regular_bg_items::courtyard :
                   level_looks[world.level].room).create_bg(0, 0);
    _background->set_camera(_camera);
    _background->set_mosaic_enabled(true);

    if(const bn::regular_bg_item* water = _in_well ? &bn::regular_bg_items::well_water : level_looks[world.level].water)
    {
        _water = water->create_bg(0, 0);
        _water->set_camera(_camera);
        _water->set_z_order(-1);
        _water->set_mosaic_enabled(true);
        _water->set_blending_enabled(true);
        _walls = (_in_well ? bn::regular_bg_items::well_walls : *level_looks[world.level].walls).create_bg(0, 0);
        _walls->set_camera(_camera);
        _walls->set_z_order(-2);
        _walls->set_mosaic_enabled(true);
    }

    if(_in_well)
    {
        _water->set_priority(water_priority);
        _walls->set_priority(water_priority);
        _wader = placed(bn::sprite_items::player_wading, _camera);
        _wader->set_bg_priority(wading_priority);
    }

    _light = bn::regular_bg_items::light.create_bg(0, 0);
    _light->set_camera(_camera);
    _light->set_z_order(-3);
    _light->set_blending_enabled(true);
    _light->set_visible(false);
    _darkens = false;
}

void View::_draw_story(const game::Game& game)
{
    if(game.story_picture() != _picture)
    {
        _picture = game.story_picture();
        _falling.reset();
        _drop_background();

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

void View::_draw_items(game::Items items, int columns, int rows, int left, int top, int down)
{
    int place = 0;

    for(int i = 0; i < game::item_count && place < columns * rows; ++i)
    {
        if(items & game::bit(game::Item(i)))
        {
            _menu_icons.push_back(item_looks[i].picture.create_sprite(left + place % columns * 22, top + place / columns * down));
            ++place;
        }
    }
}

// On black: the items of the run, beside them its figure, twice as large and without a shadow
void View::_make_ending(const game::World& world)
{
    const int count = bn::popcount(unsigned(world.items)) + bn::popcount(unsigned(world.items >> 32));
    const int columns = count > 30 ? 6 : count > 24 ? 5 : 4;
    const int rows = (count + columns - 1) / columns;
    _draw_items(world.items, columns, rows, ending_items_x - (columns - 1) * 11, -8 - (rows - 1) * 11, 22);

    bn::sprite_affine_mat_ptr twice = bn::sprite_affine_mat_ptr::create();
    twice.set_scale(2);
    _figure.push_back(bn::sprite_items::player.create_sprite(ending_figure_x, 0));

    for(int i = 0; i < game::max_shots; ++i)
    {
        _figure.push_back(bn::sprite_items::shot.create_sprite(0, 0));
    }

    for(bn::sprite_ptr& sprite : _figure)
    {
        sprite.set_affine_mat(twice);
    }
}

void View::_draw_ending(const game::Game& game)
{
    // The figure's feet; from there on all lengths are doubled
    constexpr int feet = 20;
    const game::World& world = game.world;
    show_frame(_figure[0], bn::sprite_items::player, player_frame(world.player, true, _clock));
    turn_hues(_figure[0], world.items & game::bit(game::Item::belladonna), _clock);
    _figure[0].set_y(feet - 2 * 12);

    for(int i = 0; i < game::max_shots; ++i)
    {
        const game::Shot& shot = world.shots[i];
        bn::sprite_ptr& sprite = _figure[1 + i];
        sprite.set_visible(shot.alive);

        if(shot.alive)
        {
            if(shot.barrel || shot.harder)
            {
                sprite.set_item(shot.barrel ? bn::sprite_items::wine_barrel : bn::sprite_items::chestnut);
            }
            else
            {
                sprite.set_item(bn::sprite_items::shot, world.stats.ignites);
            }

            sprite.set_position((screen(shot.position, game::orb_height + shot.lift) - screen(world.player.position)) * 2 +
                                bn::fixed_point(ending_figure_x, feet));
            sprite.set_z_order(-1);
        }
    }

    if(game.ending_asks() && _text_sprites.empty())
    {
        _write(game);
    }
}

void View::_dissolve(int frame)
{
    if(! frame)
    {
        const auto coarsen = [](auto& sprites)
        {
            for(bn::sprite_ptr& sprite : sprites)
            {
                sprite.set_mosaic_enabled(true);
            }
        };

        _background->set_mosaic_enabled(true);
        coarsen(_text_sprites);
        coarsen(_menu_icons);

        // What stays sharp on the way into the courtyard
        if(_stage)
        {
            _stage->name.clear();
            _light->set_mosaic_enabled(true);
            _stage->key.set_mosaic_enabled(true);
            _stage->slot.set_mosaic_enabled(true);
            _stage->slot_back.set_mosaic_enabled(true);
            _stage->carried.set_mosaic_enabled(true);
            coarsen(_stage->hearts);
            coarsen(_stage->crystals);
            coarsen(_stage->keys);
        }

        dissolve_step = 0;
        bn::bg_palettes::set_custom_effect(to_box_shades);
        bn::sprite_palettes::set_custom_effect(to_box_shades);
    }

    // The colours first turn green, stay so for a moment, then go out shade by shade
    constexpr int coarsest = game::box_dissolve_frames * 2 / 3;
    const bn::fixed coarse = bn::fixed(bn::min(frame, coarsest)) / coarsest;
    bn::bgs_mosaic::set_stretch(coarse);
    bn::sprites_mosaic::set_stretch(coarse);

    const int step = bn::min(frame / 4, dissolve_greens) + bn::max((frame - coarsest) / 6, 0);

    if(step != dissolve_step)
    {
        dissolve_step = step;
        bn::bg_palettes::reload_custom_effect();
        bn::sprite_palettes::reload_custom_effect();
    }
}

void View::_draw_box(const game::Game& game)
{
    // Down from above and slower towards the end, its buttons first
    const bn::fixed left = bn::fixed(bn::max(game::box_slide_in_frames - game.box_shown, 0)) / game::box_slide_in_frames;
    _background->set_y(256 - bn::display::height() / 2 - (left * left * box_way).round_integer());

    if(game.box_shown < game::box_open_frames)
    {
        return;
    }

    const game::BoxGame& box = game.box;
    const bool slides = box.state == game::BoxState::sliding;
    const bool dies = box.state == game::BoxState::dying;
    const bool ends = box.state == game::BoxState::won || box.state == game::BoxState::met;
    const bool plays = slides || dies || ends || box.state == game::BoxState::playing;

    // The fanfare ends with its scene, so the tune begins with the title
    if(box.state == game::BoxState::title && bn::dmg_music::playing_item() == bn::dmg_music_items::box_victory)
    {
        bn::dmg_music::stop();
    }

    if(ends)
    {
        if(game.events & game::event_box_won)
        {
            bn::dmg_music::play(bn::dmg_music_items::box_victory, 1, false);
        }
    }
    else if(dies || box.state == game::BoxState::over)
    {
        bn::dmg_music::stop();
    }
    else if(box.state == game::BoxState::menu || box.state == game::BoxState::debug)
    {
        if(! bn::dmg_music::paused())
        {
            bn::dmg_music::pause();
        }
    }
    else if(bn::dmg_music::paused())
    {
        bn::dmg_music::resume();
    }
    else if(! bn::dmg_music::playing())
    {
        bn::dmg_music::play(bn::dmg_music_items::box_theme);
    }

    // The room before stays in the map while the next one comes
    if(! slides)
    {
        for(int row = 0; row < box_height; ++row)
        {
            for(int column = 0; column < 2 * box_width; ++column)
            {
                const bool title = box.state == game::BoxState::title && column < box_width && (row < box_text_row || _clock % 64 < 44);
                put_tile(column, row, title ? box_title + row * box_width + column : box_floor);
            }
        }
    }

    if(plays)
    {
        put_room(box, slides ? box_width : 0);

        if(box.state == game::BoxState::met)
        {
            constexpr bn::string_view german[] = { "Tut mir", "leid, aber", "Michler ist", "in einem", "anderen", "Dungeon" };
            constexpr bn::string_view english[] = { "", "Sorry, but", "Michler is", "in another", "dungeon", "" };

            for(int i = 0; i < 6; ++i)
            {
                put_text(3 + i, _english ? english[i] : german[i]);
            }
        }
    }
    else if(box.state == game::BoxState::menu)
    {
        const bn::string_view lines[] = { _english ? "RESUME" : "WEITER", _english ? "QUIT" : "ENDE", "DEBUG" };
        put_choices(lines, box.debug ? 3 : 2, box.choice);
        put_stats(box);
    }
    else if(box.state == game::BoxState::debug)
    {
        const bn::string_view lines[] = { "ZUM BOSS", "ALLE TOETEN", "ZURUECK" };
        put_choices(lines, 3, box.choice);
    }
    else if(box.state == game::BoxState::over)
    {
        put_text(4, "GAME OVER");
        bn::string<16> rooms(_english ? "ROOMS " : "RAEUME ");
        rooms += bn::to_string<6>(int(box.rooms));
        put_text(7, rooms);
    }

    if(! _box_picture)
    {
        const bn::regular_bg_map_item map(box_cells[0], bn::size(box_map_side, box_map_side));
        _box_picture = bn::regular_bg_item(bn::regular_bg_tiles_items::box_tiles, bn::bg_palette_items::box_shades, map).create_bg(0, 0);
        _box_picture->set_z_order(1);
        _box_giant = bn::sprite_items::box_giants.create_sprite(0, 0);

        for(int i = 0; i < box_sprite_count; ++i)
        {
            _box_sprites.push_back(bn::sprite_items::box_figures.create_sprite(0, 0));
        }
    }

    const int slid = slides ? box.clock * box_width * 8 / game::box_slide_frames : 0;
    _box_picture->set_position(box_x + box_map_side * 4 - slid, box_y + box_map_side * 4);
    bn::regular_bg_map_ptr map = _box_picture->map();
    map.reload_cells_ref();

    for(bn::sprite_ptr& sprite : _box_sprites)
    {
        sprite.set_visible(false);
    }

    const auto show_giant = [&](int x, int y, int figure, bool mirrored)
    {
        _box_giant->set_visible(true);
        _box_giant->set_position(box_x + 8 + x, box_y + 8 + y);
        _box_giant->set_horizontal_flip(mirrored);
        show_frame(*_box_giant, bn::sprite_items::box_giants, figure);
    };

    _box_giant->set_visible(false);

    const auto show = [&](int index, int x, int y, int figure, bool mirrored = false, bool upside_down = false)
    {
        bn::sprite_ptr& sprite = _box_sprites[index];
        sprite.set_visible(true);
        sprite.set_position(box_x + 4 + x, box_y + 4 + y);
        sprite.set_horizontal_flip(mirrored);
        sprite.set_vertical_flip(upside_down);
        show_frame(sprite, bn::sprite_items::box_figures, figure);
    };

    if(box.state == game::BoxState::title)
    {
        // In the gate, each pair shuts and opens slowly in its own time
        constexpr game::Vec eyes[] = { { 40, 72 }, { 74, 70 }, { 51, 64 }, { 66, 62 }, { 37, 82 }, { 78, 81 } };
        constexpr int half = 16;
        constexpr int shut = 80;
        constexpr int cycle = 300;

        for(int i = 0; i < 6; ++i)
        {
            const int age = (_clock + i * 110) % cycle;

            if(age < half || age >= half + shut)
            {
                show(i, eyes[i].x, eyes[i].y, age < half || age < 2 * half + shut ? box_eyes + 1 : box_eyes);
            }
        }
    }

    if(! plays)
    {
        return;
    }

    for(int i = 0; i < box.most_hearts(); ++i)
    {
        show(box_first_heart + i, i * 8, 0, i < box.hearts ? box_heart : box_no_heart);
    }

    const bn::string<3> number = bn::to_string<3>(box.rooms + 1);

    for(int i = 0; i < number.size(); ++i)
    {
        show(box_first_number + i, (box_width - number.size() + i) * 8, 0, box_numbers + number[i] - '0');
    }

    if(slides)
    {
        // From the door of one room to that of the next
        const int from = (box_width - 1) * 8;
        show(box_player, from - (from - 8) * box.clock / game::box_slide_frames, (1 + game::box_door_row) * 8, box_side + _clock / 8 % 2);
        return;
    }

    const game::Walker& player = box.player;
    const game::Side facing = player.facing;
    const bool upright = facing == game::Side::up || facing == game::Side::down;
    const bool other_step = player.step / 4;

    if(dies)
    {
        // Around itself in quarters, alone in the room
        const int turns = box.turns();
        const bool half = turns % 4 >= 2;
        show(box_player, player.x(), 8 + player.y(), turns % 2 ? box_lying : box_front, half, half);
        return;
    }

    if(! box.hurt || _clock / 4 % 2)
    {
        show(box_player, player.x(), 8 + player.y(), upright ? (facing == game::Side::up ? box_back : box_front) : box_side + other_step,
             upright ? other_step : facing == game::Side::left);
    }

    if(box.strike)
    {
        const game::Vec ahead = game::outwards(facing);
        show(box_blade, player.x() + ahead.x * 7, 8 + player.y() + ahead.y * 7, upright ? box_sword_down : box_sword,
             facing == game::Side::left, facing == game::Side::up);
    }

    for(int i = 0; i < game::box_most_shots; ++i)
    {
        if(box.shots[i].flies)
        {
            show(box_flying + i, box.shots[i].x, 8 + box.shots[i].y, box_orb);
        }
    }

    if(ends)
    {
        show_giant((game::box_meeting_column + 2) * 8 - 4, game::box_meeting_row * 8, box_slime, false);
    }

    if(box.boss.hits && box.boss.bone_flies)
    {
        // Flat, slanting, upright, slanting the other way
        const int turn = _clock / 8 % 4;
        show(box_thrown, box.boss.bone_x / game::box_bone_unit, 8 + box.boss.bone_y / game::box_bone_unit,
             box_bone + (turn == 3 ? 1 : turn), turn == 1);
    }

    if(box.boss.hits)
    {
        const bool blinks = box.boss.shielded || box.boss.mood == game::BossMood::warns || box.ready;

        if(! blinks || _clock / 4 % 2)
        {
            show_giant(box.boss.x, 8 + box.boss.y, box.boss.mood == game::BossMood::dazed ? box_giant_dazed : box_giant,
                       (box.boss.x + box.boss.y) / 4 % 2);
        }
    }

    for(int i = 0; i < game::box_most_skeletons; ++i)
    {
        const game::Skeleton& skeleton = box.skeletons[i];

        if(skeleton.hits && (! skeleton.pushed || _clock / 2 % 2) && (! box.ready || _clock / 8 % 2))
        {
            show(box_first_skeleton + i, skeleton.x(), 8 + skeleton.y(), box_skeleton, skeleton.step / 4);
        }
    }
}

void View::_write_menu(const game::Game& game)
{
    const bool debug = game.choice >= game::choice_boss;
    _background = (debug ? bn::regular_bg_items::menu_debug : bn::regular_bg_items::menu).create_bg(0, 0);

    _menu_icons.clear();

    if(debug)
    {
        _text.generate(0, -56, "DEBUG", _text_sprites);
    }
    else
    {
        _draw_map(game.world);
        constexpr int columns = 10;
        constexpr int rows = 2;
        static_assert(columns * rows >= 3 * game::level_count);    // a run's items, only the debug menu gives more
        _draw_items(game.world.items, columns, rows, -99, 32, 24);
    }

    bn::string<16> floor("Etage ");
    floor += bn::to_string<2>(game.chosen_level + 1);

    const game::Find& find = game::finds_by_name[game.chosen_item];
    const bn::string_view item = game.choice == game::choice_item ?
                item_looks[look_of(find.kind, find.item)].name[0] : bn::string_view("Item wählen");
    const bn::string_view pause_lines[] = { _english ? "Game Box" : "Spielbox", _english ? "Reset room" : "Raum neu", _english ? "Restart" : "Neustart",
                                            _english ? "Deutsch" : "English", _english ? "Licences" : "Lizenzen", "Debug" };
    const bn::string_view debug_lines[] = { "Bossraum", "Alle töten",
                                            game.world.invincible ? "Unverwundbar: an" : "Unverwundbar: aus", floor, item, "Zurück" };
    const bn::string_view restart_lines[] = { _english ? "Restart?" : "Neustart?", _english ? "No" : "Nein", _english ? "Yes" : "Ja" };
    const bool asks = ! debug && game.choice >= game::choice_no;
    const bool boxed = game.box_found;
    const bn::string_view* lines = debug ? debug_lines : asks ? restart_lines : pause_lines + (boxed ? 0 : 1);
    const int count = debug ? 6 : asks ? 3 : 4 + boxed + game.debug_menu;
    const int chosen = debug ? game.choice - game::choice_boss : asks ? game.choice - game::choice_no + 1 : game.choice + boxed;
    const int middle = debug ? 10 : -32;
    const int rows = debug ? count : bn::min(count, 4);
    const int top = bn::clamp(chosen - 2, 0, count - rows);
    constexpr int gap = 6;
    constexpr int mark_width = 6;
    _text.set_left_alignment();

    for(int i = top; i < top + rows; ++i)
    {
        const bn::string_view& line = lines[i];
        const int width = _text.width(line);
        const int x = debug ? -width / 2 : 41;
        const int y = middle + (2 * (i - top) - rows + 1) * menu_step / 2;

        if(i == chosen)
        {
            const bool sideways = game.choice == game::choice_floor || game.choice == game::choice_item;
            _text.set_palette_item(chosen_palette);
            _text.generate(x - gap - mark_width, y, sideways ? "<" : ">", _text_sprites);

            if(sideways)
            {
                _text.generate(x + width + gap, y, ">", _text_sprites);
            }
        }

        _text.generate(x, y, line, _text_sprites);
        _text.set_palette_item(bn::sprite_items::font.palette_item());
    }

    // Arrows where more lines follow
    _text.set_palette_item(chosen_palette);

    if(top > 0)
    {
        _text.generate(107, -65, "^", _text_sprites);
    }

    if(top + rows < count)
    {
        _text.generate(107, 1, "^", _text_sprites);
        _text_sprites.back().set_vertical_flip(true);
    }

    _text.set_palette_item(bn::sprite_items::font.palette_item());
    _text.set_center_alignment();
}

void View::_write_licences(int page)
{
    _menu_icons.clear();
    _drop_background();                            // frees the last page's memory, too, as two do not fit
    _text.set_left_alignment();

    for(int i = 0; i < game::licence_page_lines; ++i)
    {
        _text.generate(-114, -70 + 14 * i, game::licence_lines[page * game::licence_page_lines + i], _text_sprites);
    }

    _text.set_center_alignment();
    bn::string<8> number = bn::to_string<8>(page + 1);
    number += '/';
    number += bn::to_string<2>(game::licence_page_count);
    _text.generate(0, 72, number, _text_sprites);
}

void View::_write(const game::Game& game)
{
    _english = game.english;
    _text_sprites.clear();

    switch(game.screen)
    {
    case game::Screen::title:
        _text.generate(0, 66, _english ? "Press START" : "START drücken", _text_sprites);
        break;

    case game::Screen::paused:
        if(game.licence_page < 0)
        {
            _write_menu(game);
        }
        else
        {
            _write_licences(game.licence_page);
        }
        break;

    case game::Screen::ending:
        if(game.ending_asks())
        {
            _text.generate(0, 70, _english ? "Title Screen" : "Titelbild", _text_sprites);
        }
        break;

    default:
        break;
    }
}

void View::_draw_map(const game::World& world)
{
    constexpr int wide = 21;
    constexpr int high = 15;
    constexpr int middle_x = -48;
    constexpr int middle_y = -32;
    enum MapFrame { unknown, visited, current, unknown_boss, boss, heart, chest, thing };
    constexpr MapFrame marks[] = { visited, heart, chest, thing };    // in the order of game::Left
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

        const int x = middle_x + room.x * wide - (left + right) * wide / 2;
        const int y = middle_y + room.y * high - (top + bottom) * high / 2;
        const game::Left left_there = world.left_in(i);
        const bool bosses = i == world.floor.boss && left_there == game::Left::nothing;
        const MapFrame frame = i == world.room ? current : bosses ? room.visited ? boss : unknown_boss :
                               room.visited ? marks[int(left_there)] : unknown;
        _menu_icons.push_back(bn::sprite_items::map.create_sprite(x, y, frame));
    }
}

void View::_draw_world(const game::World& world)
{
    if(_in_well != world.in_well || _in_courtyard != world.in_courtyard)
    {
        // In and out of the well or out into the courtyard, in the dark: what showed goes before the new pictures come
        _wader.reset();
        _stage.reset();
        _drop_background();
        _make_background(world);
        _stage.emplace(_camera);
        _stage->slash.set_bg_priority(3);
    }

    const bn::fixed_point focus = screen(world.player.position, 8);
    _camera.set_position(bn::clamp(focus.x(), bn::fixed(-camera_limit_x), bn::fixed(camera_limit_x)),
                         bn::clamp(focus.y(), bn::fixed(-camera_limit_y), bn::fixed(camera_limit_y)));

    if(_in_courtyard)
    {
        // Shut behind the player
        _stage->doors[int(world.wave_side)].set_visible(true);
    }
    else if(! _in_well)
    {
        _draw_room(world);
        _draw_drop(world);
    }

    _draw_bursts(world);
    _draw_shards(world);
    _draw_player(world);

    if(_in_well)
    {
        _draw_wader(world);
    }

    if(_water)
    {
        _move_water();
    }

    _draw_friends(world);
    _draw_enemies(world);
    _draw_boss(world);
    _step_tints();
    _draw_shots(world);
    _draw_light(world);
    _draw_status(world);

    _draw_circles(world);
    _draw_opening(world);

    if(_water)
    {
        _wave_floor();
    }

    const bn::fixed black = bn::fixed(world.fade()) / game::fade_frames;
    bn::bgs_mosaic::set_stretch(world.climbs ? black : bn::fixed(0));
    bn::sprites_mosaic::set_stretch(world.climbs ? black : bn::fixed(0));
    const bool brightens = world.white();
    const bn::color colour = brightens ? bn::color(31, 31, 31) : bn::color(0, 0, 0);
    const bn::fixed strength = brightens ? bn::fixed(world.white()) / game::courtyard_fade : black;
    bn::bg_palettes::set_fade(colour, strength);
    bn::sprite_palettes::set_fade(colour, strength);
}

void View::_draw_room(const game::World& world)
{
    Stage& stage = *_stage;

    if(stage.room != world.room || stage.level != world.level)
    {
        if(stage.room >= 0)
        {
            stage.obstacles.clear();
            stage.dust.clear();
            stage.splinters.clear();

            if(stage.level != world.level)
            {
                _drop_background();
                _make_background(world);
            }
            else
            {
                bn::core::update();
            }
        }

        stage.room = world.room;
        stage.level = world.level;
        stage.drop_age = -60;
        stage.drop.set_visible(false);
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
        const bn::sprite_item& thrown = boss_here ? level_looks[world.level].thrown : bn::sprite_items::enemy_shot;
        stage.flying[0].set_item(bn::sprite_items::enemy_shot, shot_frame(world));
        stage.flying[1].set_item(thrown);
        stage.flying[2].set_item(thrown, bn::min(1, thrown.tiles_item().graphics_count() - 1));
        // Nothing poisons in the troll's room, there it holds his bones
        stage.flying[3].set_item(bn::sprite_items::enemy_shot, boss_here && game::BossKind(world.level) == game::BossKind::troll ? 5 : 4);
        stage.flying[4].set_item(bn::sprite_items::cauldron, boss_here);
        stage.flying[5].set_item(bn::sprite_items::enemy_shot, 3);
        // The boss spider's stay white
        stage.flying[6].set_item(bn::sprite_items::enemy_shot, boss_here ? shot_frame(world) : 6);
        stage.flying[7].set_item(bn::sprite_items::bone);

        for(int i = 0; i < game::max_enemy_shots; ++i)
        {
            stage.thrown[i] = 0;
            stage.enemy_shots[i].remove_affine_mat();
            take_look(stage.enemy_shots[i], stage.flying[0]);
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
        show_frame(sprite, i % 2 ? (_water ? bn::sprite_items::door_side_wet : bn::sprite_items::door_side) :
                                   (_water ? bn::sprite_items::door_wet : bn::sprite_items::door), frame);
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

// Splinters fly, bounce once and lie. All follows from their age.
static void fly_splinter(bn::sprite_ptr& splinter, int index, int age, int x, int y, int order)
{
    // Sixteenths of a pixel per frame, and how high it is thrown
    constexpr struct { signed char x; signed char y; signed char up; } throws[] = { { -20, -3, 36 }, { 21, -2, 32 }, { 1, 6, 44 } };
    constexpr int pull = 3;
    const int up = throws[index].up;
    const int flight = 2 * up / pull;
    const int second = age - flight;
    const int height = second < 0 ? up * age - pull * age * age / 2 : bn::max(up / 2 * second - pull * second * second / 2, 0);
    const int way = bn::min(age, flight + flight / 2);
    const bool flies = second < flight / 2;
    const int turn = (flies ? (age + index) / 3 : flight / 6) + index;
    splinter.set_visible(age < game::breaking_frames - 10 || age % 4 < 2);
    splinter.set_position(x + throws[index].x * way / 16, y + (throws[index].y * way - height) / 16);

    // One in three changes its look in a frame, as finding tiles costs more than moving
    if(age <= 1 || (age + index) % 3 == 0)
    {
        splinter.set_z_order(order);
        splinter.set_horizontal_flip(turn / 4 % 2);
        show_frame(splinter, bn::sprite_items::splinter, index == 2 ? 3 : turn % 3);
    }
}

// A thrown barrel leaves its splinters and no dust. Hidden ones would hold on to a palette, so they are there only with
// the item
void View::_draw_shards(const game::World& world)
{
    Stage& stage = *_stage;

    if(! world.stats.barrels)
    {
        stage.shards.clear();
        return;
    }

    if(stage.shards.empty())
    {
        for(int i = 0; i < stage.shards.max_size(); ++i)
        {
            stage.shards.push_back(placed(bn::sprite_items::splinter, _camera));
        }
    }

    for(int i = 0; i < stage.shards.size(); ++i)
    {
        const game::Shards& broken = world.shards[i / burst_splinters];
        bn::sprite_ptr& shard = stage.shards[i];
        shard.set_visible(false);

        if(broken.left)
        {
            const int y = broken.position.y / game::unit;
            fly_splinter(shard, i % burst_splinters, game::breaking_frames - broken.left,
                         broken.position.x / game::unit - room_centre_x, y - game::shot_height - room_centre_y, room_order - y - 8);
        }
    }
}

// A broken crate bursts into splinters and a puff of dust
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
        cloud.set_position(x, y - 6);
        cloud.set_z_order(order);

        if(age % 5 <= 1)
        {
            show_frame(cloud, bn::sprite_items::dust, bn::min(age / 5, 3));
        }

        for(int j = 0; j < burst_splinters; ++j)
        {
            fly_splinter(stage.splinters[bursts * burst_splinters + j], j, age, x, y, order);
        }

        ++bursts;
    }

    for(int i = bursts; i < stage.dust.size(); ++i)
    {
        stage.dust[i].set_visible(false);
    }

    for(int i = bursts * burst_splinters; i < stage.splinters.size(); ++i)
    {
        stage.splinters[i].set_visible(false);
    }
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
    _wader->set_palette(_stage->player.palette());
    _wader->set_visible(true);
    _stage->player_shadow.set_visible(! wet);
    _stage->player_shadow.set_bg_priority(wading_priority);
    _stage->slash.set_bg_priority(wading_priority);
}

void View::_move_water()
{
    // The light wanders through the first colours, the last one is the still water
    constexpr int steps = 13;
    constexpr int step_frames = 5;

    if(_clock % step_frames == 0)
    {
        bn::bg_palette_ptr palette = _water->palette();
        bn::color colors[16];

        for(int i = 0; i < 16; ++i)
        {
            colors[i] = palette.colors()[i && i <= steps ? 1 + i % steps : i];
        }

        palette.set_colors(colors);
    }
}

// Shifts every line of the floor below the water. The hardware copies the shifts line by line
void View::_wave_floor()
{
    constexpr int lines = bn::display::height();
    constexpr int8_t shifts[] = { 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, -1, -1, -1, -1, -1, 0 };
    BN_DATA_EWRAM_BSS static uint16_t tables[2][lines];

    uint16_t* const table = tables[_clock % 2];    // the other one is on screen
    const int x = (512 - bn::display::width()) / 2 + _camera.x().shift_integer();
    const unsigned y = unsigned((256 - lines) / 2 + _camera.y().shift_integer() + _clock / 2);
    uint16_t offsets[16];

    for(int i = 0; i < 16; ++i)
    {
        offsets[i] = uint16_t(x + shifts[i]);
    }

    // Copied after the line before, the first one after the last
    table[lines - 1] = offsets[y / 4 % 16];

    for(int line = 1; line < lines; ++line)
    {
        table[line - 1] = offsets[(y + line) / 4 % 16];
    }

    // Butano gives the background behind all others the last registers
    uint16_t& floor_offset = *reinterpret_cast<uint16_t*>(0x0400001C);
    bn::hdma::start(bn::span<const uint16_t>(table, lines), floor_offset);
}

// A burning figure stays red and a poisoned one green, whoever is both red, also while they fall. How strong the colour is swells and fades
void View::_colour(bn::sprite_ptr& figure, const bn::sprite_palette_item& own, bool white,
                   const game::Status& burning, const game::Status& poisoned)
{
    Tint& tint = _stage->tints[burning.left ? 0 : 1];

    if(burning.left || poisoned.left)
    {
        tint.used = true;

        if(! tint.palette)
        {
            tint.palette = (burning.left ? burning_palette : poisoned_palette).create_new_palette();
            tint.stale = true;
        }
    }

    if(! white && (burning.left || poisoned.left))
    {
        figure.set_palette(*tint.palette);
    }
    else
    {
        figure.set_palette(own);
    }
}

// Once all figures are drawn, as one that is no longer tinted gives its palette back
void View::_step_tints()
{
    for(int i = 0; i < 2; ++i)
    {
        Tint& tint = _stage->tints[i];

        if(! tint.used && tint.palette)
        {
            // Whoever is gone still holds it
            const auto release = [&](bn::sprite_ptr& sprite)
            {
                if(sprite.palette() == *tint.palette)
                {
                    sprite.set_palette(bn::sprite_items::zombie.palette_item());
                }
            };

            for(bn::sprite_ptr& sprite : _stage->enemies)
            {
                release(sprite);
            }

            release(_stage->boss);
            tint.palette.reset();
        }
        else if(tint.used && (tint.stale || _clock % 4 == 0))
        {
            tint.stale = false;
            // Red comes and goes in two thirds of a second, green in one and a half
            const int phase = _clock * (i ? 4 : 9) % 360;
            ::tint(*tint.palette, i ? poisoned_colors : burning_colors, (24 - 8 * bn::degrees_lut_cos(phase)).round_integer());
        }

        tint.used = false;
    }
}

// A slowed player goes black as burning ones go red, but in their own palette, as they alone use it and none may be free
void View::_darken_player(const bn::sprite_palette_item& own, bool slowed)
{
    if(slowed == _stage->darkened && (! slowed || _clock % 4))
    {
        return;
    }

    if(! _stage->darkened)
    {
        _stage->player.set_palette(own);
    }

    const bn::span<const bn::color> bright = own.colors_ref();
    const int brightness = (26 + 4 * bn::degrees_lut_cos(_clock * 4 % 360)).round_integer();
    bn::array<bn::color, 16> colors;

    for(int i = 0; i < 16; ++i)
    {
        const bn::color& colour = bright[i];
        const bool eye = colour.green() > 24;
        const int grey = (colour.red() * 2 + colour.green() * 5 + colour.blue()) * brightness / 512;
        colors[i] = slowed && ! eye ? bn::color(grey, grey, grey) : colour;
    }

    bn::sprite_palette_ptr palette = _stage->player.palette();
    palette.set_colors(colors);
    _stage->darkened = slowed;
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
    const bool slowed = player.slowed && ! player.burning.left && ! player.poisoned.left && ! player.dead;
    _darken_player(item.palette_item(), slowed);

    if(! slowed)
    {
        _colour(stage.player, item.palette_item(), false, player.dead ? game::Status() : player.burning,
                player.dead ? game::Status() : player.poisoned);
    }

    const bool tinted = ! player.dead && (player.burning.left || player.poisoned.left || player.slowed);
    turn_hues(stage.player, world.items & game::bit(game::Item::belladonna) && ! tinted, _clock);
    stage.player.set_horizontal_flip(! player.dead && ! player.hurt && player.facing == game::Side::left);
    stage.player.set_z_order(depth_order(player.position, game::player_half_height));
    stage.player.set_visible(player.dead || player.hurt || (player.invulnerable / 6) % 2 == 0);
    stage.player_shadow.set_position(screen(player.position));
    stage.player_shadow.set_visible(! flooded);

    // The moonstone ring's line. A gleam crosses it every 3 s and whenever it wards a shot off
    const bool lined = world.stats.wards && ! player.dead && ! player.hurt && ! _in_well;
    stage.outline.set_visible(lined && stage.player.visible());

    if(lined)
    {
        constexpr int gleam_steps = 8;
        constexpr int gleam_pace = 4;
        constexpr int gleam_period = 180;

        const int step = stage.gleam / gleam_pace;
        const bn::sprite_item& line = armed ? bn::sprite_items::player_outline : bn::sprite_items::player_sword_outline;
        show_frame(stage.outline, line, player_frame(player, armed, _clock) + (step < gleam_steps ? step + 1 : 0) * 36);
        stage.gleam = (stage.gleam + 1) % gleam_period;

        if(const bn::optional<bn::sprite_affine_mat_ptr>& grown = stage.player.affine_mat())
        {
            stage.outline.set_affine_mat(*grown);
        }
        else if(stage.outline.affine_mat())
        {
            stage.outline.remove_affine_mat();
        }

        stage.outline.set_position(stage.player.position());
        stage.outline.set_horizontal_flip(stage.player.horizontal_flip());
        stage.outline.set_z_order(stage.player.z_order() + 1);
    }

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
    stage.button.set_visible(world.staff_marked);
    stage.button.set_position(screen(world.staffs[0].position, 32));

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
            stage.take_bar.set_position(screen(staff.position, world.staff_marked ? 44 : 36));
            show_frame(stage.take_bar, bn::sprite_items::take_bar, staff.take * 8 / game::take_frames);
        }
    }
}

void View::_draw_friends(const game::World& world)
{
    Stage& stage = *_stage;
    const bool flooded = _water && ! _in_well;
    const bool outdoors = _in_well || _in_courtyard;
    const bool orbits = world.items & game::bit(game::Item::eye) && ! world.eye_flies && ! outdoors && ! world.player.dead;
    const bool flies = world.eye.here && ! outdoors;
    stage.eye.set_visible(orbits || flies);
    stage.eye_shadow.set_visible(flies && ! flooded);

    if(flies != stage.eye_winged)
    {
        stage.eye_winged = flies;
        stage.eye.set_item(flies ? bn::sprite_items::eye_flying : bn::sprite_items::eye);
        stage.eye.set_horizontal_flip(false);
    }

    if(orbits)
    {
        const game::Vec at = world.orbiting();
        const bool behind = at.y < world.player.position.y - game::orbit_middle * game::unit;
        stage.eye.set_position(screen(at));
        stage.eye.set_z_order(depth_order(world.player.position, game::player_half_height + (behind ? -2 : 2)));
    }
    else if(flies)
    {
        constexpr int hover = 13;
        const int beat = _clock / 8 % 4;
        show_frame(stage.eye, bn::sprite_items::eye_flying, beat);
        stage.eye.set_position(screen(world.eye.position, hover + (beat == 2)));
        stage.eye.set_horizontal_flip(world.eye.facing == game::Side::left);
        stage.eye.set_z_order(depth_order(world.eye.position, game::enemy_half_height));
        stage.eye_shadow.set_position(screen(world.eye.position));
    }

    const game::Friend& skunk = world.skunk;
    const bool walks = skunk.here && ! outdoors;
    stage.skunk.set_visible(walks);
    stage.skunk_shadow.set_visible(walks && ! flooded);

    if(walks)
    {
        constexpr int steps[] = { 0, 1, 2, 1 };
        const int row = skunk.facing == game::Side::down ? 0 : skunk.facing == game::Side::up ? 1 : 2;
        const int frame = skunk.moves ? row * 3 + steps[_clock / 7 % 4] : 9 + _clock / 30 % 3;
        show_frame(stage.skunk, flooded ? bn::sprite_items::skunk_wet : bn::sprite_items::skunk, frame);
        stage.skunk.set_position(screen(skunk.position, 14));
        stage.skunk.set_horizontal_flip(skunk.moves && skunk.facing == game::Side::left);
        stage.skunk.set_z_order(depth_order(skunk.position, game::skunk_half_height));
        stage.skunk_shadow.set_position(screen(skunk.position));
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
        _colour(sprite, palette_of(enemy), enemy.flash, enemy.burning, enemy.poisoned);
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

    stage.boss.set_visible(shown);
    stage.boss_shadow.set_visible(shown && ! _water);

    if(shown)
    {
        stage.boss.set_position(screen(boss.position, 25 + boss.height()));
        const bn::sprite_item& look = level_looks[world.level].boss;
        show_frame(stage.boss, look, boss_frame(boss, _clock));
        _colour(stage.boss, boss.flash ? white_palette : look.palette_item(), boss.flash, boss.burning, boss.poisoned);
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
    const bn::fixed_point view(_camera.x().shift_integer(), _camera.y().shift_integer());
    const bn::fixed size = world.stats.swells ? swelling : bn::fixed(1);
    stage.pressed_beside.set_scale(size * bn::fixed(0.6), size * bn::fixed(1.4));
    stage.pressed_above.set_scale(size * bn::fixed(1.4), size * bn::fixed(0.6));

    if(world.stats.barrels)
    {
        stage.tumbling.set_scale(size);
        stage.tumbling.set_rotation_angle(_clock * 8 % 360);
    }

    for(int i = 0; i < game::max_shots; ++i)
    {
        const game::Shot& shot = world.shots[i];
        stage.shots[i].set_visible(shot.alive);

        if(shot.alive)
        {
            stage.shots[i].set_position(screen(shot.position, game::orb_height + shot.lift) - view);
            stage.shots[i].set_z_order(shot_order(shot.position, 6));
            stage.shots[i].set_blending_enabled(world.stats.pierces || shot.effect == game::Step::pierces);

            const int look = shot.barrel ? 2 : shot.harder ? 1 : shot.poisons ? 4 : world.stats.ignites || shot.effect == game::Step::ignites ? 3 : 0;

            if(look != stage.shot_looks[i])
            {
                // Another one that shows it has it at hand, as finding it is costly
                const int* same = std::find(stage.shot_looks, stage.shot_looks + game::max_shots, look);
                stage.shot_looks[i] = look;

                if(same != stage.shot_looks + game::max_shots)
                {
                    take_look(stage.shots[i], stage.shots[same - stage.shot_looks]);
                }
                else if(look == 1 || look == 2)
                {
                    stage.shots[i].set_item(look == 2 ? bn::sprite_items::wine_barrel : bn::sprite_items::chestnut);
                }
                else
                {
                    stage.shots[i].set_item(bn::sprite_items::shot, bn::max(look - 2, 0));
                }
            }

            if(shot.pressed)
            {
                stage.shots[i].set_affine_mat(shot.pressed_upright ? stage.pressed_beside : stage.pressed_above);
            }
            else if(look == 2)
            {
                stage.shots[i].set_affine_mat(stage.tumbling);
            }
            else if(world.stats.swells)
            {
                stage.shots[i].set_affine_mat(stage.swollen);
            }
            else if(stage.shots[i].affine_mat())
            {
                stage.shots[i].remove_affine_mat();
            }
        }
        else if(stage.shot_looks[i] == 2 && ! world.stats.barrels)
        {
            // Or it would hold on to the barrel's palette
            stage.shot_looks[i] = 0;
            stage.shots[i].set_item(bn::sprite_items::shot);
        }
    }

    if((world.bag.left != 0) != stage.bag.visible())
    {
        // Hidden it would hold on to the palette of the crates
        stage.bag.set_visible(world.bag.left);
        stage.bag.set_rotation_angle(0);
        stage.bag.set_item(world.bag.left ? bn::sprite_items::plague_bag : bn::sprite_items::shot);
    }

    if(world.bag.left)
    {
        stage.bag.set_position(screen(world.bag.position, game::orb_height));
        stage.bag.set_rotation_angle(_clock * 8 % 360);
        stage.bag.set_z_order(shot_order(world.bag.position, 6));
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

        const bool bone = world.boss.kind == game::BossKind::troll && ! shot.burns;
        const int thrown = shot.warded ? 9 : shot.bone ? 7 + shot.poisons : shot.cauldron ? 4 : shot.burns ? 5 :
                           shot.falls ? 2 : shot.glob ? 1 : shot.slows ? 6 : shot.poisons || bone ? 3 : 0;

        if(thrown != stage.thrown[i])
        {
            stage.thrown[i] = thrown;
            sprite.remove_affine_mat();

            if(shot.warded)
            {
                sprite.set_item(bn::sprite_items::ward);
            }
            else
            {
                take_look(sprite, stage.flying[bn::min(thrown, 7)]);
            }

            // Its thrower's palette, as no other is left
            if(thrown == 8)
            {
                sprite.set_palette(bn::sprite_palette_items::enemy_green);
            }

            if(shot.cauldron || (shot.bone && ! shot.warded))
            {
                sprite.set_affine_mat(stage.turning);
            }
        }

        if(shot.cauldron || shot.bone)
        {
            stage.turning.set_rotation_angle(_clock * (shot.bone ? 12 : 6) % 360);
        }

        if(shot.warded)
        {
            stage.gleam = shot.warded == game::ward_frames ? 0 : stage.gleam;
            show_frame(sprite, bn::sprite_items::ward, 3 - (shot.warded - 1) * 4 / game::ward_frames);
        }

        int height = game::shot_height + 1;

        if(shot.glob)
        {
            const int flown = shot.duration - shot.left;
            height = 24 * shot.left / shot.duration + 112 * flown * shot.left / (shot.duration * shot.duration);
        }

        if(shot.falls)
        {
            height = 5 + bn::max(shot.left, 0) * 20 / 9;
        }

        sprite.set_position(screen(shot.position, height) - view);
        // One going out shows in front of the player it met
        sprite.set_z_order(shot_order(shot.position, shot.warded ? 24 : 0));
    }
}

// A pillar of light around the player, who stands before it: it opens, shimmers and closes, and sparks rise in it
void View::_draw_light(const game::World& world)
{
    Stage& stage = *_stage;
    const int age = game::light_frames - world.light;
    stage.player.set_bg_priority(world.light ? light_priority : room_priority);
    stage.outline.set_bg_priority(stage.player.bg_priority());

    for(int i = 0; i < max_sparks; ++i)
    {
        constexpr int rise_frames = 28;
        constexpr int across[max_sparks] = { -11, 9, -3, 14, -15, 4, -8 };
        const int risen = age - 4 - i * 4;
        const bool rises = world.light && risen >= 0 && risen < rise_frames;
        stage.sparks[i].set_visible(rises);

        if(rises)
        {
            stage.sparks[i].set_position(screen(world.player.position, risen * 3 / 2) + bn::fixed_point(across[i], 0));
            show_frame(stage.sparks[i], bn::sprite_items::spark, bn::min(risen, rise_frames - 1 - risen) / 5);
        }
    }

    if(world.light)
    {
        constexpr int half = 32;                   // of the room each pillar has in the picture
        constexpr int foot = 200;                  // its row there
        const int open = bn::min(age, world.light) / 3;
        const int pillar = open < 2 ? open : 2 + age / 5 % 2;
        const bn::fixed_point feet = screen(world.player.position);
        _light->set_position(feet.x() + 256 - half - pillar * 2 * half, feet.y() + 128 - foot);
        bn::rect_window::internal().set_boundaries(-room_centre_y, feet.x() - half, feet.y() + 10, feet.x() + half);
    }
    else
    {
        bn::rect_window::internal().set_boundaries(0, 0, 0, 0);
    }
}

// The violet half of the light shows only through the staffs' masks; with the lantern it is black and shows only outside them
void View::_draw_circles(const game::World& world)
{
    const bool lantern = world.items & game::bit(game::Item::lantern) && ! _in_well && ! _in_courtyard;
    const bool darkens = lantern && ! world.light;
    bool shown = darkens;

    if(lantern != _darkens)
    {
        _darkens = lantern;
        bn::bg_palette_ptr palette = _light->palette();
        bn::array<bn::color, 32> colors;
        const bn::span<const bn::color> own = bn::regular_bg_items::light.palette_item().colors_ref();

        for(int i = 0; i < 32; ++i)
        {
            colors[i] = lantern && i > 16 ? bn::color() : own[i];
        }

        palette.set_colors(colors);
    }

    for(int i = 0; i < 4; ++i)
    {
        bn::sprite_ptr& quarter = _stage->circle[i];
        quarter.set_visible(darkens);
        quarter.set_position(screen(world.player.position, 8) + bn::fixed_point(i % 2 ? 32 : -32, i / 2 ? 32 : -32));

        if(! i)
        {
            show_frame(quarter, bn::sprite_items::lantern_mask, _clock / 6 % 5 == 0);
        }
        else
        {
            share_tiles(quarter, _stage->circle[0]);
        }
    }

    show_frame(_stage->masks[0], bn::sprite_items::staff_mask, (_clock / 6) % 8);

    for(int i = 0; i < game::max_staffs; ++i)
    {
        const game::Staff& staff = world.staffs[i];
        bn::sprite_ptr& mask = _stage->masks[i];
        const bool visible = staff.standing && ! world.light;
        mask.set_visible(visible);
        shown |= visible;

        if(visible)
        {
            mask.set_position(screen(staff.position));
            share_tiles(mask, _stage->masks[0]);
        }

        // The masks only keep the lantern's dark away, so sprites give the colour
        bn::sprite_ptr& ring = _stage->rings[i];
        ring.set_visible(visible && darkens);

        if(visible && darkens)
        {
            ring.set_position(mask.position());
            share_tiles(ring, mask);
        }
    }

    // Under the lantern's dark three tenths of the light are left
    bn::blending::set_transparency_alpha(darkens ? bn::fixed(0.7) : bn::fixed(0.5));
    _light->set_visible(world.light || shown);
    _light->set_priority(world.light || darkens ? light_priority : room_priority);
    bn::window::internal().set_show_bg(*_light, world.light);
    bn::window::sprites().set_show_bg(*_light, ! darkens);
    bn::window::outside().set_show_bg(*_light, darkens);

    if(shown)
    {
        // The streaks lie on the floor and drift; they repeat, so the violet half always covers the screen
        const int x = _camera.x().shift_integer();
        const int shift = (x + _clock / 8) & 15;
        _light->set_position(x - bn::display::width() / 2 - shift, (_clock / 6) & 31);
    }
}

// The window shows a circle around the player and nothing outside it
void View::_draw_opening(const game::World& world)
{
    constexpr int lines = bn::display::height();
    constexpr int growth = 2;                      // px per frame, to beyond the corners
    BN_DATA_EWRAM_BSS static bn::pair<bn::fixed, bn::fixed> ends[lines];

    if(! world.opening)
    {
        if(_opening)
        {
            _opening.reset();
            bn::window::outside().set_show_all();
            bn::window::outside().set_show_bg(*_light, false);
        }

        return;
    }

    const bn::fixed_point centre = screen(world.player.position, 8);
    const int row = (centre.y() - _camera.y()).round_integer() + lines / 2;
    const int radius = bn::max(game::well_open_frames - world.opening, 0) * growth;
    int half = radius;

    for(int away = 0; away < lines; ++away)
    {
        while(half && half * half + away * away > radius * radius)
        {
            --half;
        }

        for(int line : { row - away, row + away })
        {
            if(line >= 0 && line < lines)
            {
                ends[line] = { -half, half };
            }
        }
    }

    bn::rect_window window = bn::rect_window::internal();
    window.set_boundaries(-room_centre_y, centre.x(), room_centre_y, centre.x());
    bn::window::outside().set_show_nothing();

    if(_opening)
    {
        _opening->reload_deltas_ref();
    }
    else
    {
        _opening = bn::rect_window_boundaries_hbe_ptr::create_horizontal(window, ends);
    }
}

void View::_draw_status(const game::World& world)
{
    Stage& stage = *_stage;

    const int hearts = world.stats.half_hearts / 2;
    const int held = world.staffs_held();

    for(int i = 0; i < game::max_hearts; ++i)
    {
        const int halves = bn::clamp(world.player.half_hearts - i * 2, 0, 2);
        stage.hearts[i].set_visible(i < hearts);
        show_frame(stage.hearts[i], bn::sprite_items::heart, halves);
    }

    // One for each staff: bright while held, dim while it stands, blinking while the last one comes back
    for(int i = 0; i < game::max_staffs; ++i)
    {
        const bool blinks = i == 0 && (world.recharge / 16) % 2;
        stage.crystals[i].set_visible(i < world.staffs_owned || blinks);
        show_frame(stage.crystals[i], bn::sprite_items::crystal, i < held ? 0 : 1);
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

    const int named = world.found_left ? look_of(world.found_kind, world.found) : world.level_left ? game::find_count + world.level : -1;

    // A word or two or a number per frame and for up to 2 s none in or right after a costly one
    if((bn::core::last_cpu_usage() > bn::fixed(0.75) || world.events & game::event_item_drops) && ++stage.waited < 120)
    {
        return;
    }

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
    else if(named != stage.named)
    {
        stage.named = named;
        stage.name.clear();
        stage.lines_left = named >= game::find_count ? 1 : named >= 0 ? 2 : 0;
        stage.words = bn::string_view();
    }
    else if(stage.lines_left)
    {
        _write_words();
    }
    else
    {
        stage.waited = 0;
    }
}

// A word or two per frame, as a line at once takes a quarter of one; all show with the last
void View::_write_words()
{
    Stage& stage = *_stage;
    const bool floor = stage.named >= game::find_count;

    if(stage.words.empty())
    {
        stage.words = floor ? level_looks[stage.named - game::find_count].name[_english] :
                      stage.lines_left == 2 ? item_looks[stage.named].name[_english] : item_looks[stage.named].effect[_english];
        stage.words_x = -_text.width(stage.words) / 2;
        return;
    }

    int length = 1;

    while(length < stage.words.size() && (length < 8 || stage.words[length - 1] != ' '))
    {
        ++length;
    }

    const bn::string_view part = stage.words.substr(0, length);
    _text.set_left_alignment();
    _text.set_visible(false);
    _text.generate(stage.words_x, floor ? 62 : stage.lines_left == 2 ? 54 : 70, part, stage.name);
    _text.set_visible(true);
    _text.set_center_alignment();
    stage.words_x += _text.width(part);
    stage.words = stage.words.substr(length);

    if(stage.words.empty() && ! --stage.lines_left)
    {
        for(bn::sprite_ptr& sprite : stage.name)
        {
            sprite.set_visible(true);
        }
    }
}

void View::_play(unsigned long long events, int level)
{
    // Most important first: that sound keeps its channel longest when all are taken.
    // Several takes of one sound change by chance, and speed varies a little, as in the original.
    struct Entry
    {
        unsigned long long event;                  // of game::Event or game::BoxEvent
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
        { game::event_boss_dies, 1, { spider_dies, spider_dies, spider_dies }, 1, 1, 2 },
        { game::event_boss_dies, 1, { troll_dies, troll_dies, troll_dies }, 1, 1, 3 },
        { game::event_boss_appears, 1, { boss_appears, boss_appears, boss_appears }, 1, 1, 0 },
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
        { game::event_boss_shot, 2, { spider_shot_1, spider_shot_2, spider_shot_1 }, 0.8, 1, 2 },
        { game::event_boss_shot, 1, { troll_shot, troll_shot, troll_shot }, 0.8, 1, 3 },
        { game::event_enemy_dies, 1, { enemy_dies, enemy_dies, enemy_dies }, 0.8, 1 },
        { game::event_skeleton_dies, 1, { skeleton_dies, skeleton_dies, skeleton_dies }, 0.8, 1 },
        { game::event_spider_dies, 1, { spider_dies, spider_dies, spider_dies }, 0.8, 1 },
        { game::event_slimelet_dies, 1, { slimelet_dies, slimelet_dies, slimelet_dies }, 0.7, 1, 0 },
        { game::event_slimelet_dies, 1, { ratling_dies, ratling_dies, ratling_dies }, 0.7, 1, 1 },
        { game::event_slimelet_dies, 1, { spiderling_dies, spiderling_dies, spiderling_dies }, 0.7, 1, 2 },
        { game::event_alchemist_dies, 1, { alchemist_dies, alchemist_dies, alchemist_dies }, 0.8, 1 },
        { game::event_cauldron_breaks, 1, { cauldron_clank, cauldron_clank, cauldron_clank }, 0.8, 1 },
        { game::event_glob_lands, 1, { glob_splat, glob_splat, glob_splat }, 0.6, 1, 0 },
        { game::event_glob_lands, 1, { bag_split, bag_split, bag_split }, 0.6, 1, 1 },
        { game::event_glob_lands, 1, { web_rip, web_rip, web_rip }, 0.6, 1, 2 },
        { game::event_glob_lands, 1, { bone_crack, bone_crack, bone_crack }, 0.6, 1, 3 },
        { game::event_boss_idle, 2, { boss_idle_1, boss_idle_2, boss_idle_1 }, 0.7, 1, 0 },
        { game::event_boss_idle, 2, { rat_idle_1, rat_idle_2, rat_idle_1 }, 0.7, 1, 1 },
        { game::event_boss_idle, 2, { spider_idle_1, spider_idle_2, spider_idle_1 }, 0.7, 1, 2 },
        { game::event_boss_idle, 2, { troll_idle_1, troll_idle_2, troll_idle_1 }, 0.7, 1, 3 },
        { game::event_enemy_idle, 2, { enemy_idle_1, enemy_idle_2, enemy_idle_1 }, 0.6, 1 },
        { game::event_skeleton_idle, 2, { skeleton_idle_1, skeleton_idle_2, skeleton_idle_1 }, 0.6, 1 },
        { game::event_spider_idle, 2, { small_spider_idle_1, small_spider_idle_2, small_spider_idle_1 }, 0.6, 1 },
        { game::event_alchemist_idle, 2, { alchemist_idle_1, alchemist_idle_2, alchemist_idle_1 }, 0.6, 1 },
        { game::event_slimelet_idle, 2, { boss_idle_1, boss_idle_2, boss_idle_1 }, 0.4, 2, 0 },
        { game::event_slimelet_idle, 2, { rat_idle_1, rat_idle_2, rat_idle_1 }, 0.4, 2, 1 },
        { game::event_slimelet_idle, 2, { spider_idle_1, spider_idle_2, spider_idle_1 }, 0.4, 2, 2 },
        { game::event_enemy_hurt, 1, { enemy_hurt, enemy_hurt, enemy_hurt }, 0.6, 1 },
        { game::event_skeleton_hurt, 1, { skeleton_hurt, skeleton_hurt, skeleton_hurt }, 0.6, 1 },
        { game::event_spider_hurt, 1, { small_spider_hurt, small_spider_hurt, small_spider_hurt }, 0.6, 1 },
        { game::event_alchemist_hurt, 1, { alchemist_hurt, alchemist_hurt, alchemist_hurt }, 0.6, 1 },
        { game::event_impact, 3, { impact_1, impact_2, impact_3 }, 0.8, 1 },
        { game::event_shot, 1, { shot, shot, shot }, 0.6, 1 },
        { game::event_menu, 1, { menu, menu, menu }, 0.8, 1 },
        { game::event_box_on, 1, { box_on, box_on, box_on }, 0.9, 1 },
        { game::event_box_over, 1, { box_over, box_over, box_over }, 0.9, 1 },
        { game::event_box_hurt, 1, { box_hurt, box_hurt, box_hurt }, 0.9, 1 },
        { game::event_box_door, 1, { box_door, box_door, box_door }, 0.9, 1 },
        { game::event_box_dies, 1, { box_dies, box_dies, box_dies }, 0.9, 1 },
        { game::event_box_hit, 1, { box_hit, box_hit, box_hit }, 0.9, 1 },
        { game::event_box_shot, 1, { box_shot, box_shot, box_shot }, 0.9, 1 },
        { game::event_box_strike, 1, { box_strike, box_strike, box_strike }, 0.9, 1 },
        { game::event_box_heal, 1, { box_heal, box_heal, box_heal }, 0.9, 1 },
        { game::event_box_up, 1, { box_up, box_up, box_up }, 0.9, 1 },
        { game::event_box_menu, 1, { box_menu, box_menu, box_menu }, 0.9, 1 },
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
