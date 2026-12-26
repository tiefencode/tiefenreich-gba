// Shows cheap effects of the GBA one by one, to choose which one suits which item. Not part of the game.
#include "bn_bg_palettes.h"
#include "bn_bg_palette_ptr.h"
#include "bn_bgs_mosaic.h"
#include "bn_blending.h"
#include "bn_camera_ptr.h"
#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_math.h"
#include "bn_optional.h"
#include "bn_rect_window.h"
#include "bn_rect_window_boundaries_hbe_ptr.h"
#include "bn_regular_bg_position_hbe_ptr.h"
#include "bn_regular_bg_ptr.h"
#include "bn_sprite_palette_item.h"
#include "bn_sprite_palette_ptr.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_tiles.h"
#include "bn_sprites.h"
#include "bn_sprites_mosaic.h"
#include "bn_string.h"
#include "bn_timer.h"
#include "bn_timers.h"
#include "bn_vector.h"

#include "common_variable_8x16_sprite_font.h"

#include "bn_regular_bg_items_overlay.h"
#include "bn_regular_bg_items_room.h"
#include "bn_sprite_items_barrel.h"
#include "bn_sprite_items_column_stump.h"
#include "bn_sprite_items_crate.h"
#include "bn_sprite_items_font.h"
#include "bn_sprite_items_item_ball.h"
#include "bn_sprite_items_pickup.h"
#include "bn_sprite_items_player.h"
#include "bn_sprite_items_pots.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_shot.h"
#include "bn_sprite_items_zombie.h"

#ifdef PROBE
// Read by measure.lua, for every effect and last for none: highest and mean load in 1/100 percent, missed frames,
// line interrupts in 1/100 percent of a frame, sprites, sprite tiles, sprite palettes
extern "C" { volatile int probe[8 * 16]; volatile int probe_effect = -1; volatile int probe_t; }
#endif

namespace
{
    constexpr int zombie_count = 3;
    constexpr int spare_count = 10;
    constexpr int lines = 160;
    constexpr int past = 32;
    constexpr int right_wall = 104;
    constexpr int upper_wall = -44;
    constexpr int lower_wall = 58;
    constexpr bn::color black(0, 0, 0);
    constexpr bn::color white(31, 31, 31);
    constexpr bn::color red(31, 0, 2);
    constexpr bn::color lilac(26, 20, 31);
    constexpr bn::color healing(24, 31, 14);

    // Palettes run from dark to bright: one for figures that flash, one for the images a runner leaves behind
    struct Colors
    {
        bn::color values[16];
    };

    constexpr Colors make_colors(bool flash)
    {
        Colors result = {};

        for(int i = 0; i < 16; ++i)
        {
            result.values[i] = flash ? white : bn::color(8 + i, 4 + i, 16 + i);
        }

        return result;
    }

    constexpr Colors white_colors = make_colors(true);
    constexpr Colors ghost_colors = make_colors(false);
    constexpr bn::sprite_palette_item white_palette(white_colors.values, bn::bpp_mode::BPP_4);
    constexpr bn::sprite_palette_item ghost_palette(ghost_colors.values, bn::bpp_mode::BPP_4);

    enum Effect { time_stop, shock_wave, light_pillar, after_images, ghost_shots, rainbow, growing, heavy_hit,
                  blood_pulse, bouncing, light_cone, shimmer, mosaic, effect_count };

    struct Entry
    {
        const char* name;
        const char* item;
        int frames;
    };

    constexpr Entry entries[] = {
        { "Zeit steht still", "Räucherwerk", 240 },
        { "Druckwelle", "Schädelglocke", 110 },
        { "Lichtsäule", "Heilkräuter", 130 },
        { "Nachbilder", "Siebenmeilen-Sneaker", 100000 },
        { "Geisterspur", "Geisterpfeil", 80 },
        { "Regenbogen", "Zauberkasten", 100000 },
        { "Wachsen", "Zauberbohne", 200 },
        { "Wuchttreffer", "Kastanie", 110 },
        { "Blutpuls", "Blutnadel", 64 },
        { "Gummiball", "Hüpfball", 100000 },
        { "Lichtkegel", "kein Item: Bosse, Schwelle", 100000 },
        { "Flimmern", "kein Item: Zisterne", 100000 },
        { "Mosaik", "kein Item: Etagenwechsel", 110 },
    };
    static_assert(sizeof(entries) / sizeof(entries[0]) == effect_count);

    // As in the game: Butano's font with the German letters it lacks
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

    using Line = bn::pair<bn::fixed, bn::fixed>;

    // The left and right end of a circle on every line of the screen
    void circle(Line* ends, bn::fixed_point centre, int radius)
    {
        const int x = centre.x().integer();
        const int y = centre.y().integer() + lines / 2;
        int half = radius;

        for(int i = 0; i < lines; ++i)
        {
            ends[i] = Line(0, 0);
        }

        for(int dy = 0; dy < radius; ++dy)
        {
            while(half * half > radius * radius - dy * dy)
            {
                --half;
            }

            const Line line(bn::clamp(x - half, -120, 120), bn::clamp(x + half, -120, 120));

            if(y + dy >= 0 && y + dy < lines)
            {
                ends[y + dy] = line;
            }

            if(y - dy >= 0 && y - dy < lines)
            {
                ends[y - dy] = line;
            }
        }
    }

    [[nodiscard]] bn::fixed wave(int t, int period)
    {
        return bn::degrees_lut_sin(bn::fixed(t % period * 360 / period));
    }

    BN_DATA_EWRAM Line outer_ends[lines];
    BN_DATA_EWRAM Line inner_ends[lines];
    BN_DATA_EWRAM bn::fixed shifts[lines];

    struct Zombie
    {
        bn::sprite_ptr sprite;
        bn::sprite_ptr shadow;
        bn::fixed home_x;
        bn::fixed home_y;
        bn::fixed push = 0;
        int white = 0;
    };

    class Demo
    {
    public:
        Demo() :
            _camera(bn::camera_ptr::create(0, 0)),
            _room(bn::regular_bg_items::room.create_bg(0, 0)),
            _overlay(bn::regular_bg_items::overlay.create_bg(0, 0)),
            _player(make(bn::sprite_items::player)),
            _shadow(make(bn::sprite_items::shadow)),
            _text(font)
        {
            bn::bg_palettes::set_transparent_color(black);
            bn::blending::set_transparency_alpha(0.5);     // the game's one strength, for all effects
            _room.set_camera(_camera);
            _room.set_mosaic_enabled(true);
            _overlay.set_priority(1);
            _overlay.set_blending_enabled(true);
            _shadow.set_blending_enabled(true);
            _shadow.set_z_order(1000);
            _player.set_mosaic_enabled(true);
            _text.set_center_alignment();
            _text.set_bg_priority(0);

            constexpr int homes[zombie_count][2] = { { 28, 6 }, { 60, 0 }, { 90, 8 } };

            for(const auto& home : homes)
            {
                Zombie zombie = { make(bn::sprite_items::zombie), make(bn::sprite_items::shadow), home[0], home[1] };
                zombie.shadow.set_blending_enabled(true);
                zombie.shadow.set_z_order(1000);
                zombie.shadow.set_tiles(bn::sprite_items::shadow.tiles_item(), 1);
                zombie.sprite.set_mosaic_enabled(true);
                _zombies.push_back(bn::move(zombie));
            }

            constexpr struct { const bn::sprite_item& item; int x; int y; } things[] = {
                { bn::sprite_items::crate, -88, -34 }, { bn::sprite_items::barrel, -62, -40 },
                { bn::sprite_items::column_stump, 78, -40 }, { bn::sprite_items::pots, -84, 34 },
                { bn::sprite_items::crate, 86, 34 } };

            for(const auto& thing : things)
            {
                bn::sprite_ptr sprite = make(thing.item);
                sprite.set_position(thing.x, thing.y);
                sprite.set_mosaic_enabled(true);
                sprite.set_z_order(-thing.y - 20);
                _things.push_back(bn::move(sprite));
            }

            for(int i = 0; i < spare_count; ++i)
            {
                _spare.push_back(make(bn::sprite_items::shot));
            }

            start(0);
        }

        void start(int effect)
        {
            _effect = effect;
            _t = 0;
            clean();
            _x = -60;
            _y = 8;
            _left = false;
            _idle = 60;

            for(int i = 0; i < past; ++i)
            {
                _past[i] = { _x, _y, 0, false };
            }

            _label.clear();

            if(effect >= 0)
            {
                const Entry& entry = entries[effect];
                bn::string<48> title = bn::to_string<48>(effect + 1);
                title += "/";
                title += bn::to_string<4>(int(effect_count));
                title += "  ";
                title += entry.name;
                _text.generate(0, -70, title, _label);
                _text.generate(0, 56, entry.item, _label);
            }

            _text.generate(0, 71, "L/R: Effekt   A: nochmal   B: ohne", _label);
        }

        void update()
        {
            if(bn::keypad::r_pressed() || bn::keypad::l_pressed())
            {
                start((_effect + (bn::keypad::r_pressed() ? 1 : effect_count - 1)) % effect_count);
            }
            else if(bn::keypad::a_pressed() || ( _effect >= 0 && _t >= entries[_effect].frames))
            {
                _t = 0;
                clean();
            }

            ++_clock;
            _off = bn::keypad::b_held();

            if(_off)
            {
                clean();
                _t = 0;
            }

            const bool frozen = ! _off && ((_effect == time_stop && _t < 190) ||
                                           (_effect == heavy_hit && _t >= 30 && _t < 36));
            move_player(frozen && _effect == heavy_hit);
            move_zombies(frozen);

            if(! _off)
            {
                play();
                ++_t;
            }
        }

        [[nodiscard]] int effect() const { return _effect; }
        [[nodiscard]] int time() const { return _t; }

    private:
        struct Moment
        {
            bn::fixed x;
            bn::fixed y;
            int frame;
            bool left;
        };

        bn::camera_ptr _camera;
        bn::regular_bg_ptr _room;
        bn::regular_bg_ptr _overlay;
        bn::sprite_ptr _player;
        bn::sprite_ptr _shadow;
        bn::sprite_text_generator _text;
        bn::vector<bn::sprite_ptr, 80> _label;
        bn::vector<Zombie, zombie_count> _zombies;
        bn::vector<bn::sprite_ptr, 5> _things;
        bn::vector<bn::sprite_ptr, spare_count> _spare;
        bn::optional<bn::rect_window_boundaries_hbe_ptr> _outer;
        bn::optional<bn::rect_window_boundaries_hbe_ptr> _inner;
        bn::optional<bn::regular_bg_position_hbe_ptr> _waves;
        Moment _past[past];
        bn::fixed _x;
        bn::fixed _y;
        bn::fixed _ball_x;
        bn::fixed _ball_y;
        bn::fixed _ball_dx;
        bn::fixed _ball_dy;
        int _squash = 0;
        bool _squash_wide = false;
        int _effect = 0;
        int _t = 0;
        int _clock = 0;
        int _idle = 0;
        bool _left = false;
        bool _off = false;

        [[nodiscard]] bn::sprite_ptr make(const bn::sprite_item& item)
        {
            bn::sprite_ptr sprite = item.create_sprite(0, 0);
            sprite.set_camera(_camera);
            return sprite;
        }

        void clean()
        {
            _outer.reset();
            _inner.reset();
            _waves.reset();
            _overlay.set_visible(false);
            _camera.set_position(0, 0);
            bn::bgs_mosaic::set_stretch(0);
            bn::sprites_mosaic::set_stretch(0);
            bn::window::outside().set_show_all();

            for(bn::rect_window window : { bn::rect_window::internal(), bn::rect_window::external() })
            {
                window.set_show_all();
                window.set_boundaries(0, 0, 0, 0);
            }

            grey(0);
            bn::bg_palette_ptr room = _room.palette();
            room.set_fade(white, 0);
            bn::sprite_palette_ptr palette = bn::sprite_items::player.palette_item().create_palette();
            _player.set_palette(palette);
            palette.set_hue_shift_intensity(0);
            palette.set_fade(red, 0);
            _player.set_bg_priority(3);
            _player.set_scale(1);
            _shadow.set_scale(1);

            for(bn::sprite_ptr& sprite : _spare)
            {
                sprite.set_item(bn::sprite_items::shot);
                sprite.set_visible(false);
                sprite.set_bg_priority(3);
                sprite.set_blending_enabled(false);
                sprite.set_scale(1);
                sprite.set_rotation_angle(0);
                sprite.set_z_order(-100);
            }

            _ball_x = -40;
            _ball_y = 20;
            _ball_dx = 2.2;
            _ball_dy = -1.6;
            _squash = 0;
        }

        // All but the player and the text
        void grey(bn::fixed intensity)
        {
            bn::bg_palette_ptr room = _room.palette();
            room.set_grayscale_intensity(intensity);

            for(Zombie& zombie : _zombies)
            {
                bn::sprite_palette_ptr palette = zombie.sprite.palette();
                palette.set_grayscale_intensity(intensity);
            }

            for(bn::sprite_ptr& thing : _things)
            {
                bn::sprite_palette_ptr palette = thing.palette();
                palette.set_grayscale_intensity(intensity);
            }
        }

        void move_player(bool frozen)
        {
            const bool fast = _effect == after_images && ! _off;
            const bn::fixed speed = fast ? 2.4 : 1.2;
            bn::fixed dx = bn::keypad::right_held() - bn::keypad::left_held();
            bn::fixed dy = bn::keypad::down_held() - bn::keypad::up_held();
            _idle = dx != 0 || dy != 0 ? 0 : _idle + 1;

            // Without a direction the player walks alone where the effect needs it
            if(_idle > 60 && (_effect == after_images || _effect == light_cone))
            {
                dx = _left ? -1 : 1;
                dy = (8 + wave(_clock, 180) * 20 - _y) / 16;

                if(bn::abs(_x) >= right_wall)
                {
                    dx = _x > 0 ? -1 : 1;
                }
            }

            const bool walks = ! frozen && (dx != 0 || dy != 0);

            if(walks)
            {
                _x = bn::clamp(_x + dx * speed, bn::fixed(-right_wall), bn::fixed(right_wall));
                _y = bn::clamp(_y + dy * speed, bn::fixed(upper_wall), bn::fixed(lower_wall));

                if(dx != 0)
                {
                    _left = dx < 0;
                }
            }

            const int frame = walks ? 16 + (_clock / (fast ? 4 : 8)) % 4 : 12 + (_clock / 30) % 2;
            _past[_clock % past] = { _x, _y, frame, _left };
            pose(_player, _past[_clock % past]);
            _shadow.set_position(_x, _y);
        }

        void pose(bn::sprite_ptr& sprite, const Moment& moment)
        {
            sprite.set_position(moment.x, moment.y - 12);
            sprite.set_horizontal_flip(moment.left);
            sprite.set_tiles(bn::sprite_items::player.tiles_item(), moment.frame);
            sprite.set_z_order(-moment.y.integer());
        }

        void move_zombies(bool frozen)
        {
            constexpr int cycle[] = { 0, 1, 2, 1 };

            for(int i = 0; i < zombie_count; ++i)
            {
                Zombie& zombie = _zombies[i];

                if(! frozen)
                {
                    zombie.push -= zombie.push / 16;
                    const bn::fixed x = bn::min(zombie.home_x + zombie.push + wave(_clock + i * 70, 240) * 7, bn::fixed(108));
                    zombie.sprite.set_position(x, zombie.home_y - 12);
                    zombie.sprite.set_z_order(-zombie.home_y.integer());
                    zombie.sprite.set_horizontal_flip(true);
                    zombie.sprite.set_tiles(bn::sprite_items::zombie.tiles_item(), 3 + cycle[(_clock / 10 + i) % 4]);
                    zombie.shadow.set_position(x, zombie.home_y);
                    zombie.white = bn::max(zombie.white - 1, 0);
                }

                if(zombie.white)
                {
                    zombie.sprite.set_palette(white_palette);
                }
                else
                {
                    zombie.sprite.set_palette(bn::sprite_items::zombie.palette_item());
                }
            }
        }

        void shake(int left)
        {
            _camera.set_position(left > 0 ? (left % 4 < 2 ? left : -left) / 3 : 0, left > 0 ? (left % 3 - 1) * left / 5 : 0);
        }

        void light(bn::color color)
        {
            bn::bg_palette_ptr palette = _overlay.palette();
            palette.set_color(1, color);
            _overlay.set_visible(true);
        }

        void play()
        {
            bn::rect_window inside = bn::rect_window::internal();
            bn::rect_window around = bn::rect_window::external();
            bn::window outside = bn::window::outside();
            bn::bg_palette_ptr room = _room.palette();
            bn::sprite_palette_ptr palette = _player.palette();
            const bn::fixed_point middle(_x, _y - 8);

            switch(_effect)
            {
            case time_stop:
                if(_t <= 20)
                {
                    grey(bn::fixed(_t) / 20);
                }
                else if(_t >= 190 && _t <= 210)
                {
                    grey(bn::fixed(210 - _t) / 20);
                }
                break;

            case shock_wave:
                if(_t == 0)
                {
                    light(lilac);
                    outside.set_show_bg(_overlay, false);
                    inside.set_show_bg(_overlay, false);
                    inside.set_boundaries(-80, 0, 80, 0);
                    around.set_boundaries(-80, 0, 80, 0);
                    circle(outer_ends, middle, 1);
                    circle(inner_ends, middle, 1);
                    _outer = bn::rect_window_boundaries_hbe_ptr::create_horizontal(around, outer_ends);
                    _inner = bn::rect_window_boundaries_hbe_ptr::create_horizontal(inside, inner_ends);
                }
                else if(_t < 44)
                {
                    const int radius = _t * 5;
                    circle(outer_ends, middle, radius);
                    circle(inner_ends, middle, bn::max(radius - 6 - _t / 3, 1));
                    _outer->reload_deltas_ref();
                    _inner->reload_deltas_ref();

                    for(Zombie& zombie : _zombies)
                    {
                        const bn::fixed distance = zombie.sprite.x() - _x;

                        if(bn::abs(distance) >= radius - 5 && bn::abs(distance) < radius)
                        {
                            zombie.push = distance > 0 ? 32 : -32;
                            zombie.white = 6;
                        }
                    }
                }
                else if(_t == 44)
                {
                    _outer.reset();
                    _inner.reset();
                    _overlay.set_visible(false);
                }

                shake(14 - _t);
                break;

            case light_pillar:
            {
                const int width = _t < 10 ? _t * 2 : _t < 70 ? 18 + _t % 4 / 2 : 20 - (_t - 70) * 2;

                if(_t == 0)
                {
                    light(healing);
                    _player.set_bg_priority(1);
                    outside.set_show_bg(_overlay, false);
                }

                inside.set_boundaries(-80, _x - bn::max(width, 0), _y + 3, _x + bn::max(width, 0));
                _overlay.set_visible(width > 0);

                for(int i = 0; i < 3; ++i)
                {
                    const int age = _t - 12 - i * 14;
                    bn::sprite_ptr& heart = _spare[i];

                    if(age == 0)
                    {
                        heart.set_item(bn::sprite_items::pickup, 1);
                        heart.set_bg_priority(1);
                    }

                    heart.set_visible(age >= 0 && age < 45);
                    heart.set_position(_x + (i - 1) * 9 + wave(age + 100, 40) * 3, _y - 14 - bn::max(age, 0));
                }
                break;
            }

            case after_images:
                for(int i = 0; i < 3; ++i)
                {
                    bn::sprite_ptr& ghost = _spare[i];

                    if(_t == 0)
                    {
                        ghost.set_item(bn::sprite_items::player);
                        ghost.set_palette(ghost_palette);
                        ghost.set_blending_enabled(true);
                    }

                    const Moment& moment = _past[(_clock + past - 5 * (i + 1)) % past];
                    pose(ghost, moment);
                    ghost.set_z_order(500 + i);
                    ghost.set_visible(_t > 16 && (moment.x != _x || moment.y != _y));
                }
                break;

            case ghost_shots:
                for(int i = 0; i < 9; ++i)
                {
                    bn::sprite_ptr& sprite = _spare[i];
                    const int age = _t - i * 2;
                    const bn::fixed x = _x + 10 + age * 3;

                    if(_t == 0)
                    {
                        sprite.set_blending_enabled(i);
                        sprite.set_z_order(-100 + i);
                    }

                    sprite.set_visible(age >= 0 && x < 118);
                    sprite.set_position(bn::min(x, bn::fixed(118)), _y - 10 + (i ? wave(bn::max(age, 0) * 12 + i * 20, 120) * i / 3 : bn::fixed(0)));
                }

                for(Zombie& zombie : _zombies)
                {
                    if(_spare[0].visible() && bn::abs(zombie.sprite.x() - _spare[0].x()) < 2)
                    {
                        zombie.white = 7;
                    }
                }
                break;

            case rainbow:
                palette.set_hue_shift_intensity(bn::fixed(_t % 90) / 90);
                break;

            case growing:
            {
                constexpr bn::fixed large = 1.5;
                bn::fixed scale = 1;

                if(_t < 40)
                {
                    scale = 1 + (large - 1) * _t / 40 + wave(_t, 14) / 8;
                }
                else if(_t < 150)
                {
                    scale = large;
                }
                else
                {
                    scale = bn::max(large - (large - 1) * (_t - 150) / 20, bn::fixed(1));
                }

                _player.set_scale(scale);
                _shadow.set_scale(scale);
                _player.set_y(_y - 12 * scale);
                break;
            }

            case heavy_hit:
            {
                Zombie& zombie = _zombies[0];
                bn::sprite_ptr& shot = _spare[0];

                if(_t < 30)
                {
                    const bn::fixed from = _x + 10;
                    shot.set_position(from + (zombie.sprite.x() - 6 - from) * _t / 30, _y - 10);
                    shot.set_scale(2);
                    shot.set_visible(true);
                }
                else if(_t == 30)
                {
                    shot.set_visible(false);
                    zombie.push = 42;
                    zombie.white = 10;
                    zombie.sprite.set_palette(white_palette);
                }

                if(_t >= 30 && _t <= 40)
                {
                    room.set_fade(white, bn::fixed(40 - _t) / 20);
                }

                shake(_t < 30 ? 0 : 50 - _t);
                break;
            }

            case blood_pulse:
            {
                const int beat = _t < 16 ? 16 - _t : _t < 40 ? 40 - _t : 0;
                room.set_fade(red, bn::fixed(beat) / 100);
                palette.set_fade(red, bn::fixed(beat) / 50);
                break;
            }

            case bouncing:
            {
                bn::sprite_ptr& ball = _spare[0];

                if(_t == 0)
                {
                    ball.set_item(bn::sprite_items::item_ball);
                    ball.set_visible(true);
                }

                _ball_x += _ball_dx;
                _ball_y += _ball_dy;

                if(bn::abs(_ball_x) > right_wall)
                {
                    _ball_dx = _ball_x > 0 ? bn::fixed(-2.2) : bn::fixed(2.2);
                    _squash = 12;
                    _squash_wide = false;
                }

                if(_ball_y > lower_wall - 6 || _ball_y < upper_wall)
                {
                    _ball_dy = _ball_y > 0 ? bn::fixed(-1.6) : bn::fixed(1.6);
                    _squash = 12;
                    _squash_wide = true;
                }

                _squash = bn::max(_squash - 1, 0);
                const bn::fixed more = 1 + bn::fixed(_squash) / 20;
                const bn::fixed less = 1 - bn::fixed(_squash) / 24;
                ball.set_scale(_squash_wide ? more : less, _squash_wide ? less : more);
                ball.set_rotation_angle(_squash ? bn::fixed(0) : bn::fixed(_t * 9 % 360));
                ball.set_position(_ball_x, _ball_y);
                break;
            }

            case light_cone:
            {
                const int radius = 44 + (_clock / 6 % 5 == 0);
                circle(inner_ends, middle, radius);

                if(_t == 0)
                {
                    light(black);
                    inside.set_show_bg(_overlay, false);
                    inside.set_boundaries(-80, 0, 80, 0);
                    _inner = bn::rect_window_boundaries_hbe_ptr::create_horizontal(inside, inner_ends);
                }
                else
                {
                    _inner->reload_deltas_ref();
                }
                break;
            }

            case shimmer:
                for(int i = 0; i < lines; ++i)
                {
                    shifts[i] = bn::degrees_lut_sin(bn::fixed((i * 6 + _t * 4) % 360)) * 2;
                }

                if(_t == 0)
                {
                    _waves = bn::regular_bg_position_hbe_ptr::create_horizontal(_room, shifts);
                }
                else
                {
                    _waves->reload_deltas_ref();
                }
                break;

            case mosaic:
            {
                const int size = _t < 30 ? _t : _t < 60 ? 60 - _t : 0;
                bn::bgs_mosaic::set_stretch(bn::fixed(size) / 30);
                bn::sprites_mosaic::set_stretch(bn::fixed(size) / 30);
                break;
            }

            default:
                break;
            }
        }
    };

#ifdef PROBE
    // Line interrupts also run while the game waits for the next frame, where the load does not count them:
    // the same loop is timed over 80 lines, with and without them
    [[nodiscard]] int loop_ticks()
    {
        volatile uint16_t& line = *reinterpret_cast<volatile uint16_t*>(0x4000006);

        while(line >= 70)
        {
        }

        bn::timer timer;

        for(volatile int i = 0; i < 3000; i = i + 1)
        {
        }

        return timer.elapsed_ticks();
    }

    void measure(const Demo& demo)
    {
        static int last = -2;
        static int settled = 0;
        static int frames = 0;
        static int sum = 0;
        const int slot = demo.effect() < 0 ? int(effect_count) : demo.effect();
        volatile int* values = probe + slot * 8;
        settled = slot == last ? settled + 1 : 0;

        if(settled == 0)
        {
            frames = 0;
            sum = 0;
        }

        last = slot;
        probe_t = demo.time();

        if(settled < 10)
        {
            return;
        }

        // The loop runs in every eighth frame, the load is taken from the others
        static bool looped = false;

        if(! looped)
        {
            const int load = bn::core::last_cpu_ticks() * 10000 / bn::timers::ticks_per_frame();
            values[0] = bn::max(int(values[0]), load);
            sum += load;
            ++frames;
            values[1] = sum / frames;
            values[2] = values[2] + bn::core::last_missed_frames();
        }

        looped = settled % 8 == 0;

        if(looped)
        {
            values[3] = bn::max(int(values[3]), loop_ticks());
        }

        values[4] = bn::max(int(values[4]), bn::sprites::used_items_count());
        values[5] = bn::max(int(values[5]), bn::sprite_tiles::used_tiles_count());
        values[6] = bn::max(int(values[6]), bn::sprite_palettes::used_colors_count() / 16);
    }
#endif
}

int main()
{
    bn::core::init();
    static Demo demo;

#ifdef PROBE
    int asked = -1;
    demo.start(-1);
#endif

    while(true)
    {
#ifdef PROBE
        if(probe_effect != asked)
        {
            asked = probe_effect;
            demo.start(asked);
        }
#endif
        demo.update();
        bn::core::update();
#ifdef PROBE
        measure(demo);
#endif
    }
}
