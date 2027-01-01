#pragma once

#include "bn_camera_ptr.h"
#include "bn_optional.h"
#include "bn_random.h"
#include "bn_rect_window_boundaries_hbe_ptr.h"
#include "bn_regular_bg_ptr.h"
#include "bn_sprite_affine_mat_ptr.h"
#include "bn_sprite_palette_ptr.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_text_generator.h"
#include "bn_string_view.h"
#include "bn_vector.h"

#include "world.h"

// Draws a Game and plays its sounds. Holds no game rule.
class View
{
public:
    View();

    void update(const game::Game& game);

private:
    static constexpr int health_cells = 8;
    static constexpr int max_sparks = 7;
    static constexpr int max_bursts = 3;           // crates seen breaking at once
    static constexpr int burst_splinters = 3;

    // The colour of all burning or all poisoned figures
    struct Tint
    {
        bn::optional<bn::sprite_palette_ptr> palette;
        bool used = false;                         // in this frame
        bool stale = false;                        // still in its first colours
    };

    // The sprites of a running game, made when it starts and dropped with it
    struct Stage
    {
        explicit Stage(const bn::camera_ptr& camera);

        bn::sprite_ptr player;
        bn::sprite_ptr player_shadow;
        bn::sprite_ptr outline;                    // of the player with the moonstone ring
        bn::sprite_ptr bag;                        // thrown by the player
        bn::sprite_ptr eye;                        // on its round or flying
        bn::sprite_ptr eye_shadow;
        bn::sprite_ptr skunk;
        bn::sprite_ptr skunk_shadow;
        bn::sprite_ptr slash;
        bn::sprite_ptr take_bar;
        bn::sprite_ptr button;                     // over the first staff, until it is taken up
        bn::sprite_ptr boss;
        bn::sprite_ptr boss_shadow;
        bn::sprite_ptr key;
        bn::sprite_ptr slot;                       // the frame around the one-use item
        bn::sprite_ptr slot_back;
        bn::sprite_ptr carried;                    // the one-use item
        bn::sprite_ptr number;                     // of the countdown before a wave
        bn::sprite_ptr drop;                       // of water, falling now and then
        bn::vector<bn::sprite_ptr, game::max_hearts> hearts;
        bn::vector<bn::sprite_ptr, game::max_staffs> staffs;
        bn::vector<bn::sprite_ptr, game::max_staffs> masks;     // of the light under them
        bn::vector<bn::sprite_ptr, game::max_staffs> rings;     // the same in violet, for the lantern
        Tint tints[2];                             // red and green
        bool darkened = false;                     // whether the player's own palette is dark, as slowed
        bn::vector<bn::sprite_ptr, 4> circle;      // of the lantern's light, a quarter each
        bn::vector<bn::sprite_ptr, game::max_staffs> crystals;
        bn::vector<bn::sprite_ptr, game::max_loot> loot;
        bn::vector<bn::sprite_ptr, health_cells> health;
        bn::vector<bn::sprite_ptr, max_sparks> sparks; // in the pillar of light
        bn::vector<bn::sprite_ptr, 4> doors;
        bn::vector<bn::sprite_ptr, game::max_enemies> enemies;
        bn::vector<bn::sprite_ptr, game::max_enemies> enemy_shadows;
        bn::vector<bn::sprite_ptr, game::max_shots> shots;
        bn::vector<bn::sprite_ptr, game::max_enemy_shots> enemy_shots;
        bn::vector<bn::sprite_ptr, 8> flying;      // never seen: they hold the looks of enemy shots, as finding one is costly
        bn::vector<bn::sprite_ptr, game::max_obstacles> obstacles;
        bn::vector<bn::sprite_ptr, max_bursts> dust;
        bn::vector<bn::sprite_ptr, max_bursts * burst_splinters> splinters;
        bn::vector<bn::sprite_ptr, game::max_shards * burst_splinters> shards; // of thrown barrels
        bn::sprite_affine_mat_ptr tumbling;        // shared by all thrown barrels
        bn::sprite_affine_mat_ptr turning;         // of cauldrons and bones
        bn::sprite_affine_mat_ptr swollen;         // shared by all shots with the frog
        bn::sprite_affine_mat_ptr pressed_beside;  // shared by all shots that have just bounced
        bn::sprite_affine_mat_ptr pressed_above;
        int thrown[game::max_enemy_shots] = {};        // 0 for a shot, 1 for a glob, 2 for a pile of bones, 3 for one that poisons or a bone, 4 for a cauldron, 5 for one that burns, 6 for one that slows, 7 for a thrown bone, 8 for one that poisons, 9 for one going out
        int shot_looks[game::max_shots] = {};      // 0 for an orb, 1 for a chestnut, 2 for a barrel, 3 for one that ignites, 4 for one that poisons
        int lying[game::max_loot] = { -1, -1, -1, -1 }; // what each sprite of loot shows
        bool eye_winged = false;                   // whether its sprite shows the flying one
        int gleam = 0;                             // frames since it last began to cross the player's outline
        int room = -1;
        int level = -1;
        game::Vec drop_spot;
        int drop_age = 0;                          // frames since it began to fall, below 0 until the next one
        int named = -1;                            // the item or floor whose text shows
        int lines_left = 0;                        // of the text, still to be written
        bn::string_view words;                     // of the line being written
        int words_x = 0;
        int waited = 0;                            // frames a text has been put off
        int counts = -1;                           // the keys, hearts and one-use item that show
        bn::vector<bn::sprite_ptr, 32> name;
        bn::vector<bn::sprite_ptr, 2> keys;
    };

    bn::camera_ptr _camera;
    bn::sprite_text_generator _text;
    bn::vector<bn::sprite_ptr, 80> _text_sprites;
    bn::vector<bn::sprite_ptr, 72> _menu_icons;    // the map and the items
    bn::optional<bn::regular_bg_ptr> _background;
    bn::optional<bn::regular_bg_ptr> _water;       // over the floor, under the figures
    bn::optional<bn::regular_bg_ptr> _walls;       // of a flooded room, over the water
    bn::optional<bn::sprite_ptr> _wader;           // what shows of the player above the water
    bn::optional<bn::regular_bg_ptr> _light;       // over everything but the status, seen only through a window
    bool _darkens = false;                         // the light, with the lantern
    bn::optional<bn::rect_window_boundaries_hbe_ptr> _opening;  // the circle a run starts in, black around it
    bool _in_well = false;
    bool _in_courtyard = false;
    bn::optional<Stage> _stage;
    bn::optional<bn::regular_bg_ptr> _box_picture; // on the screen of the game box
    bn::optional<bn::sprite_ptr> _box_giant;       // there its big skeleton or slime
    bn::vector<bn::sprite_ptr, 25> _box_sprites;   // its figures, hearts and number
    bn::vector<bn::sprite_ptr, 1 + game::max_shots> _figure;    // of the ending, and its shots
    bn::optional<bn::sprite_ptr> _falling;         // the figure in the shaft of the story
    game::Screen _screen = game::Screen::playing;
    bool _english = false;
    int _picture = 0;                              // of the story
    int _clock = 0;
    bn::random _random;

    void _change_screen(const game::Game& game);
    void _drop_background();
    void _make_background(const game::World& world);
    void _draw_story(const game::Game& game);
    void _write(const game::Game& game);
    void _write_menu(const game::Game& game);
    void _write_licences(int page);
    void _draw_items(game::Items items, int columns, int rows, int left, int top, int down);
    void _make_ending(const game::World& world);
    void _draw_ending(const game::Game& game);
    void _dissolve(int frame);
    void _draw_box(const game::Game& game);
    void _draw_map(const game::World& world);
    void _draw_world(const game::World& world);
    void _draw_room(const game::World& world);
    void _draw_drop(const game::World& world);
    void _draw_bursts(const game::World& world);
    void _draw_shards(const game::World& world);
    void _draw_wader(const game::World& world);
    void _move_water();
    void _wave_floor();
    void _colour(bn::sprite_ptr& figure, const bn::sprite_palette_item& own, bool white,
                 const game::Status& burning, const game::Status& poisoned);
    void _step_tints();
    void _darken_player(const bn::sprite_palette_item& own, bool slowed);
    void _draw_player(const game::World& world);
    void _draw_friends(const game::World& world);
    void _draw_enemies(const game::World& world);
    void _draw_boss(const game::World& world);
    void _draw_shots(const game::World& world);
    void _draw_light(const game::World& world);
    void _draw_circles(const game::World& world);
    void _draw_opening(const game::World& world);
    void _draw_status(const game::World& world);
    void _write_words();
    void _play(unsigned long long events, int level);
};
