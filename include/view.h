#pragma once

#include "bn_camera_ptr.h"
#include "bn_optional.h"
#include "bn_random.h"
#include "bn_regular_bg_ptr.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_text_generator.h"
#include "bn_vector.h"

#include "world.h"

// Draws a Game and plays its sounds. Holds no game rule.
class View
{
public:
    View();

    void update(const game::Game& game);

private:
    static constexpr int heart_count = game::player_half_hearts / 2;
    static constexpr int health_cells = 8;

    // The sprites of a running game, made when it starts and dropped with it
    struct Stage
    {
        explicit Stage(const bn::camera_ptr& camera);

        bn::sprite_ptr player;
        bn::sprite_ptr player_shadow;
        bn::sprite_ptr slash;
        bn::sprite_ptr staff;
        bn::sprite_ptr take_bar;
        bn::sprite_ptr boss;
        bn::sprite_ptr boss_shadow;
        bn::sprite_ptr pickup;
        bn::sprite_ptr key;
        bn::sprite_ptr crystal;
        bn::vector<bn::sprite_ptr, heart_count> hearts;
        bn::vector<bn::sprite_ptr, health_cells> health;
        bn::vector<bn::sprite_ptr, 4> doors;
        bn::vector<bn::sprite_ptr, game::max_enemies> enemies;
        bn::vector<bn::sprite_ptr, game::max_enemies> enemy_shadows;
        bn::vector<bn::sprite_ptr, game::max_shots> shots;
        bn::vector<bn::sprite_ptr, game::max_enemy_shots> enemy_shots;
        bn::vector<bn::sprite_ptr, game::max_obstacles> obstacles;
        bool globs[game::max_enemy_shots] = {};
        int room = -1;
    };

    bn::camera_ptr _camera;
    bn::sprite_text_generator _text;
    bn::vector<bn::sprite_ptr, 40> _text_sprites;
    bn::optional<bn::regular_bg_ptr> _background;
    bn::optional<Stage> _stage;
    game::Screen _screen = game::Screen::title;
    bool _drawn = false;
    int _choice = 0;
    int _clock = 0;
    bn::random _random;

    void _change_screen(const game::Game& game);
    void _write(const game::Game& game);
    void _draw_world(const game::World& world);
    void _draw_room(const game::World& world);
    void _draw_player(const game::World& world);
    void _draw_enemies(const game::World& world);
    void _draw_boss(const game::World& world);
    void _draw_shots(const game::World& world);
    void _draw_status(const game::World& world);
    void _play(unsigned events);
};
