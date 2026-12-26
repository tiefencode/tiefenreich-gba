// Shows what the GBA's picture hardware can do, one technique after the other with variants. Not part of the game.
#include "bn_bg_palettes.h"
#include "bn_bg_palette_color_hbe_ptr.h"
#include "bn_bg_palette_ptr.h"
#include "bn_bgs_mosaic.h"
#include "bn_blending.h"
#include "bn_blending_fade_alpha.h"
#include "bn_blending_fade_alpha_hbe_ptr.h"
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
#include "bn_sprite_items_player.h"
#include "bn_sprite_items_pots.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_shot.h"
#include "bn_sprite_items_zombie.h"

#ifdef PROBE
// Read by measure.lua, eight numbers for every technique and variant, the last eight for none: highest and mean load
// in 1/100 percent, missed frames, ticks of a loop that line interrupts slow down, sprites, sprite tiles and palettes
extern "C" { volatile int probe[8 * 73]; volatile int probe_effect = -1; volatile int probe_t; }
#endif

namespace
{
    constexpr int zombie_count = 3;
    constexpr int spare_count = 3;
    constexpr int lines = 160;
    constexpr int past = 32;
    constexpr int right_wall = 104;
    constexpr int upper_wall = -44;
    constexpr int lower_wall = 58;
    constexpr bn::color black(0, 0, 0);
    constexpr bn::color white(31, 31, 31);
    constexpr bn::color red(31, 0, 2);
    constexpr bn::color lilac(26, 20, 31);
    constexpr bn::color green(20, 31, 14);
    constexpr bn::color blue(4, 10, 31);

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

    constexpr int most_variants = 6;

    struct Technique
    {
        const char* name;
        const char* hint;
        const char* variants[most_variants];
    };

    enum { palettes, transparency, windows, turning, line_shift, line_colour, mosaic, brightness, camera_and_time,
           technique_count };

    constexpr Technique techniques[] = {
        { "Farbpalette", "Nur die Farbtabelle ändert sich",
          { "Grau", "Umgekehrt", "Farbkreis, alles", "Farbkreis, nur Spieler", "Rot einfärben", "Weißer Blitz" } },
        { "Halbtransparenz", "Eine Stärke für das ganze Bild",
          { "Nachbilder", "Spieler als Geist", "Farbige Folie", "Stärke 25 %", "Stärke wechselt" } },
        { "Fenster", "Eine Form schneidet Ebenen aus",
          { "Lichtkreis", "Lichtkegel nach vorn", "Ring", "Säule", "Schwarze Blende" } },
        { "Drehen und Skalieren", "Nur Figuren, nicht der Raum",
          { "Wachsen", "Drehen", "Quetschen", "Umklappen", "Schräg ziehen" } },
        { "Zeilen verschieben", "Nur der Raum, Figuren stehen fest",
          { "Sanfte Welle", "Starke Welle", "Hitze, senkrecht", "Zittern", "Riss" } },
        { "Farbe pro Zeile", "160 Farben mit einer Palettenfarbe",
          { "Abendlicht", "Glut von unten", "Regenbogen", "Bunter Lichtkreis" } },
        { "Mosaik", "Raum und Figuren getrennt regelbar",
          { "Alles", "Nur der Raum", "Nur Figuren", "Nur waagrecht" } },
        { "Hell und dunkel", "Schließt Halbtransparenz aus",
          { "Abdunkeln", "Aufhellen", "Verlauf pro Zeile", "Lichtband" } },
        { "Kamera und Zeit", "Fast ohne Rechenzeit",
          { "Wackeln", "Treffer mit Stopp", "Zeitlupe" } },
    };
    static_assert(sizeof(techniques) / sizeof(techniques[0]) == technique_count);

    [[nodiscard]] int variants_of(int technique)
    {
        int count = 0;

        while(count < most_variants && techniques[technique].variants[count])
        {
            ++count;
        }

        return count;
    }

    // The variant shown, as one number
    [[nodiscard]] constexpr int show(int technique, int variant)
    {
        return technique * 8 + variant;
    }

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
    BN_DATA_EWRAM bn::color colors[lines];
    BN_DATA_EWRAM bn::blending_fade_alpha alphas[lines];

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

            start(0, 0);
        }

        void start(int technique, int variant)
        {
            _technique = technique;
            _shown = technique < 0 ? -1 : show(technique, variant);
            _variant = variant;
            _t = 0;
            clean();
            _x = -60;
            _y = 8;
            _left = false;
            _idle = 60;

            for(int i = 0; i < past; ++i)
            {
                _past[i] = { _x, _y, 12, false };
            }

            _label.clear();

            if(technique >= 0)
            {
                const Technique& entry = techniques[technique];
                bn::string<64> title("< L   ");
                title += bn::to_string<4>(technique + 1);
                title += "/";
                title += bn::to_string<4>(int(technique_count));
                title += "  ";
                title += entry.name;
                title += "   R >";
                _text.generate(0, -70, title, _label);
                title = "A: ";
                title += bn::to_string<4>(variant + 1);
                title += "/";
                title += bn::to_string<4>(variants_of(technique));
                title += "  ";
                title += entry.variants[variant];
                _text.generate(0, 55, title, _label);
                _text.generate(0, 71, entry.hint, _label);
            }
        }

        void update()
        {
            if(bn::keypad::r_pressed() || bn::keypad::l_pressed())
            {
                start((_technique + (bn::keypad::r_pressed() ? 1 : technique_count - 1)) % technique_count, 0);
            }
            else if(bn::keypad::a_pressed())
            {
                start(_technique, (_variant + 1) % variants_of(_technique));
            }

            ++_clock;
            _off = bn::keypad::b_held();

            if(_off)
            {
                clean();
                _t = 0;
            }

            const int hit = _t % 120;
            const bool frozen = ! _off && ((_shown == show(camera_and_time, 1) && hit >= 30 && hit < 40) ||
                                           (_shown == show(camera_and_time, 2) && _t % 180 < 120 && _t % 4));
            move_player(frozen);
            move_zombies(frozen);

            if(! _off && _shown >= 0)
            {
                play();
                ++_t;
            }
        }

        [[nodiscard]] int shown() const { return _shown; }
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
        bn::vector<bn::sprite_ptr, 90> _label;
        bn::vector<Zombie, zombie_count> _zombies;
        bn::vector<bn::sprite_ptr, 5> _things;
        bn::vector<bn::sprite_ptr, spare_count> _spare;
        bn::optional<bn::rect_window_boundaries_hbe_ptr> _outer;
        bn::optional<bn::rect_window_boundaries_hbe_ptr> _inner;
        bn::optional<bn::regular_bg_position_hbe_ptr> _waves;
        bn::optional<bn::bg_palette_color_hbe_ptr> _line_colors;
        bn::optional<bn::blending_fade_alpha_hbe_ptr> _line_alphas;
        Moment _past[past];
        bn::fixed _x;
        bn::fixed _y;
        int _technique = 0;
        int _variant = 0;
        int _shown = 0;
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
            _line_colors.reset();
            _line_alphas.reset();
            bn::blending::set_fade_alpha(0);
            bn::blending::set_transparency_alpha(0.5);
            _room.set_blending_enabled(false);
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

            const auto plain = [](auto palette)
            {
                palette.set_grayscale_intensity(0);
                palette.set_hue_shift_intensity(0);
                palette.set_inverted(false);
                palette.set_fade(white, 0);
            };
            all_palettes(plain);
            _player.set_blending_enabled(false);
            _player.set_shear(0);
            _player.set_scale(1);
            _player.set_rotation_angle(0);
            _shadow.set_scale(1);

            for(Zombie& zombie : _zombies)
            {
                zombie.sprite.set_shear(0);
                zombie.sprite.set_scale(1);
                zombie.sprite.set_rotation_angle(0);
            }

            for(bn::sprite_ptr& sprite : _spare)
            {
                sprite.set_item(bn::sprite_items::shot);
                sprite.set_visible(false);
                sprite.set_blending_enabled(false);
                sprite.set_scale(1);
                sprite.set_z_order(-100);
            }
        }

        // The room's palette and those of the figures and things, not the text's
        template<typename Change>
        void all_palettes(const Change& change)
        {
            change(_room.palette());
            change(_player.palette());

            for(Zombie& zombie : _zombies)
            {
                change(zombie.sprite.palette());
            }

            for(bn::sprite_ptr& thing : _things)
            {
                change(thing.palette());
            }
        }

        void move_player(bool frozen)
        {
            const bool fast = _shown == show(transparency, 0) && ! _off;
            const bn::fixed speed = fast ? 2.4 : 1.2;
            bn::fixed dx = bn::keypad::right_held() - bn::keypad::left_held();
            bn::fixed dy = bn::keypad::down_held() - bn::keypad::up_held();
            _idle = dx != 0 || dy != 0 ? 0 : _idle + 1;

            // Without a direction the player walks alone where the effect needs it
            if(_idle > 60 && ! frozen && (_technique == transparency || _technique == windows ||
                                             _shown == show(line_colour, 3) || _shown == show(camera_and_time, 2)))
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

        // Lets both windows follow the given circles
        void follow(bool two)
        {
            if(_t)
            {
                _inner->reload_deltas_ref();

                if(two)
                {
                    _outer->reload_deltas_ref();
                }

                return;
            }

            bn::rect_window inside = bn::rect_window::internal();
            inside.set_boundaries(-80, 0, 80, 0);
            _inner = bn::rect_window_boundaries_hbe_ptr::create_horizontal(inside, inner_ends);

            if(two)
            {
                bn::rect_window around = bn::rect_window::external();
                around.set_boundaries(-80, 0, 80, 0);
                _outer = bn::rect_window_boundaries_hbe_ptr::create_horizontal(around, outer_ends);
            }
        }

        void shift_lines(bool upright)
        {
            if(_t)
            {
                _waves->reload_deltas_ref();
            }
            else
            {
                _waves = upright ? bn::regular_bg_position_hbe_ptr::create_vertical(_room, shifts) :
                                   bn::regular_bg_position_hbe_ptr::create_horizontal(_room, shifts);
            }
        }

        void color_lines()
        {
            if(_t)
            {
                _line_colors->reload_colors_ref();
            }
            else
            {
                light(black);
                _line_colors = bn::bg_palette_color_hbe_ptr::create(_overlay.palette(), 1, colors);
            }
        }

        // Darkens or lightens the room; half transparent things cannot be shown meanwhile
        void fade_room(bool to_black, bn::fixed alpha)
        {
            if(! _t)
            {
                bn::blending::set_transparency_alpha(1);
                bn::blending::set_fade_color(to_black ? bn::blending::fade_color_type::BLACK :
                                                        bn::blending::fade_color_type::WHITE);
                _room.set_blending_enabled(true);
            }

            bn::blending::set_fade_alpha(alpha);
        }

        void fade_lines()
        {
            if(_t)
            {
                _line_alphas->reload_alphas_ref();
            }
            else
            {
                _line_alphas = bn::blending_fade_alpha_hbe_ptr::create(alphas);
            }
        }

        [[nodiscard]] static bn::color rainbow(int step)
        {
            const int part = step % 96;
            const int up = part % 32;
            return part < 32 ? bn::color(31 - up, up, 0) : part < 64 ? bn::color(0, 31 - up, up) : bn::color(up, 0, 31 - up);
        }

        void play()
        {
            bn::rect_window inside = bn::rect_window::internal();
            bn::rect_window around = bn::rect_window::external();
            bn::window outside = bn::window::outside();
            const bn::fixed_point middle(_x, _y - 8);
            const bn::fixed swing = (1 - bn::degrees_lut_cos(bn::fixed(_t % 120 * 3))) / 2;     // 0 to 1 and back in 2 s

            switch(_shown)
            {
            case show(palettes, 0):
                all_palettes([&](auto palette) { palette.set_grayscale_intensity(swing); });
                break;

            case show(palettes, 1):
                all_palettes([&](auto palette) { palette.set_inverted(_t % 120 < 60); });
                break;

            case show(palettes, 2):
                all_palettes([&](auto palette) { palette.set_hue_shift_intensity(bn::fixed(_t % 180) / 180); });
                break;

            case show(palettes, 3):
            {
                bn::sprite_palette_ptr palette = _player.palette();
                palette.set_hue_shift_intensity(bn::fixed(_t % 90) / 90);
                break;
            }

            case show(palettes, 4):
                all_palettes([&](auto palette) { palette.set_fade(red, swing / 2); });
                break;

            case show(palettes, 5):
                all_palettes([&](auto palette) { palette.set_fade(white, bn::fixed(bn::max(20 - _t % 120, 0)) / 25); });
                break;

            case show(transparency, 0):
                for(int i = 0; i < spare_count; ++i)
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

            case show(transparency, 1):
                _player.set_blending_enabled(true);
                break;

            case show(transparency, 2):
                light(_t % 240 < 80 ? blue : _t % 240 < 160 ? green : red);
                break;

            case show(transparency, 3):
                _player.set_blending_enabled(true);
                light(blue);
                bn::blending::set_transparency_alpha(0.25);
                break;

            case show(transparency, 4):
                _player.set_blending_enabled(true);
                light(blue);
                bn::blending::set_transparency_alpha(swing);
                break;

            case show(windows, 0):
                circle(inner_ends, middle, 44 + (_clock / 6 % 5 == 0));
                light(black);
                inside.set_show_bg(_overlay, false);
                follow(false);
                break;

            case show(windows, 1):
            {
                constexpr int reach = 110;
                light(black);
                inside.set_show_bg(_overlay, false);
                around.set_show_bg(_overlay, false);
                circle(inner_ends, middle, 16);
                circle(outer_ends, middle, reach);

                for(int i = 0; i < lines; ++i)
                {
                    const int away = bn::abs(i - lines / 2 - middle.y().integer());
                    const bn::fixed near = away * 2 - 8;
                    Line& line = outer_ends[i];

                    if(near >= reach - away / 2)
                    {
                        line = Line(0, 0);
                    }
                    else if(_left)
                    {
                        line.second = bn::max(line.first, bn::clamp(_x - near, bn::fixed(-120), bn::fixed(120)));
                    }
                    else
                    {
                        line.first = bn::min(line.second, bn::clamp(_x + near, bn::fixed(-120), bn::fixed(120)));
                    }
                }

                follow(true);
                break;
            }

            case show(windows, 2):
            {
                const int radius = 2 + _t % 60 * 3;
                light(lilac);
                outside.set_show_bg(_overlay, false);
                inside.set_show_bg(_overlay, false);
                circle(outer_ends, middle, radius);
                circle(inner_ends, middle, bn::max(radius - 12, 1));
                follow(true);
                break;
            }

            case show(windows, 3):
            {
                const int width = 2 + (swing * 18).integer();
                light(green);
                outside.set_show_bg(_overlay, false);
                inside.set_boundaries(-80, _x - width, _y + 3, _x + width);
                break;
            }

            case show(windows, 4):
                circle(inner_ends, middle, 1 + ((1 - swing) * 150).integer());
                outside.set_show_bg(_room, false);
                outside.set_show_sprites(false);
                follow(false);
                break;

            case show(turning, 0):
            {
                const bn::fixed size = 1 + swing;
                _player.set_scale(size);
                _shadow.set_scale(size);
                _player.set_y(_y - 12 * size);
                break;
            }

            case show(turning, 1):
                _player.set_rotation_angle(_t * 6 % 360);

                for(Zombie& zombie : _zombies)
                {
                    zombie.sprite.set_rotation_angle(360 - _t * 3 % 360);
                }
                break;

            case show(turning, 2):
            {
                const bn::fixed press = wave(_t, 40) * bn::fixed(0.3);
                _player.set_scale(1 - press, 1 + press);
                _player.set_y(_y - 12 - 12 * press);
                break;
            }

            case show(turning, 3):
            {
                // A scale of 0 is not allowed: the edge stays a line
                const bn::fixed side = bn::degrees_lut_cos(bn::fixed(_t * 4 % 360));
                _player.set_horizontal_scale(bn::max(bn::abs(side), bn::fixed(0.1)));
                _player.set_horizontal_flip(side < 0);
                break;
            }

            case show(turning, 4):
                _player.set_horizontal_shear(wave(_t, 90) / 2);

                for(Zombie& zombie : _zombies)
                {
                    zombie.sprite.set_horizontal_shear(wave(_t, 60) / 2);
                }
                break;

            case show(line_shift, 0):
            case show(line_shift, 1):
            case show(line_shift, 2):
                for(int i = 0; i < lines; ++i)
                {
                    shifts[i] = bn::degrees_lut_sin(bn::fixed((i * 6 + _t * 4) % 360)) * (_variant == 1 ? 10 : 2);
                }

                shift_lines(_variant == 2);
                break;

            case show(line_shift, 3):
                for(int i = 0; i < lines; ++i)
                {
                    shifts[i] = _t % 60 < 30 ? (i * 7919 / 13 + _t * 31) % 9 - 4 : 0;
                }

                shift_lines(false);
                break;

            case show(line_shift, 4):
                for(int i = 0; i < lines; ++i)
                {
                    shifts[i] = i < lines / 2 ? swing * 24 : -swing * 24;
                }

                shift_lines(false);
                break;

            case show(line_colour, 0):
                for(int i = 0; i < lines; ++i)
                {
                    colors[i] = bn::color(8 + i * 23 / lines, 4 + i * 12 / lines, 24 - i * 20 / lines);
                }

                color_lines();
                break;

            case show(line_colour, 1):
                for(int i = 0; i < lines; ++i)
                {
                    const int heat = bn::clamp((i - 60) / 3 + (wave(_t + i / 2, 60) * 3).integer(), 0, 31);
                    colors[i] = bn::color(heat, heat / 3, 0);
                }

                color_lines();
                break;

            case show(line_colour, 2):
            case show(line_colour, 3):
                for(int i = 0; i < lines; ++i)
                {
                    colors[i] = rainbow(i + _t);
                }

                color_lines();

                if(_variant == 3)
                {
                    outside.set_show_bg(_overlay, false);
                    circle(inner_ends, middle, 44);
                    follow(false);
                }
                break;

            case show(mosaic, 0):
                bn::bgs_mosaic::set_stretch(swing);
                bn::sprites_mosaic::set_stretch(swing);
                break;

            case show(mosaic, 1):
                bn::bgs_mosaic::set_stretch(swing);
                break;

            case show(mosaic, 2):
                bn::sprites_mosaic::set_stretch(swing);
                break;

            case show(mosaic, 3):
                bn::bgs_mosaic::set_horizontal_stretch(swing);
                bn::sprites_mosaic::set_horizontal_stretch(swing);
                break;

            case show(brightness, 0):
            case show(brightness, 1):
                fade_room(_variant == 0, swing);
                break;

            case show(brightness, 2):
                for(int i = 0; i < lines; ++i)
                {
                    alphas[i].set_value(bn::fixed(i) / lines);
                }

                fade_room(true, 1);
                fade_lines();
                break;

            case show(brightness, 3):
                for(int i = 0; i < lines; ++i)
                {
                    const int away = bn::abs(i - (_t * 2 % 220 - 30));
                    alphas[i].set_value(bn::fixed(bn::max(24 - away, 0)) / 40);
                }

                fade_room(false, 1);
                fade_lines();
                break;

            case show(camera_and_time, 0):
                shake(24 - _t % 60);
                break;

            case show(camera_and_time, 1):
            {
                const int hit = _t % 120;
                Zombie& zombie = _zombies[0];
                bn::sprite_ptr& shot = _spare[0];
                shot.set_visible(hit < 30);
                shot.set_scale(2);

                if(hit < 30)
                {
                    const bn::fixed from = _x + 10;
                    shot.set_position(from + (zombie.sprite.x() - 6 - from) * hit / 30, _y - 10);
                }
                else if(hit == 30)
                {
                    zombie.push = 42;
                    zombie.white = 8;
                    zombie.sprite.set_palette(white_palette);
                }

                shake(hit < 40 ? 0 : 54 - hit);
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
        const int slot = demo.shown() < 0 ? 72 : demo.shown();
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
    demo.start(-1, 0);
#endif

    while(true)
    {
#ifdef PROBE
        if(probe_effect != asked)
        {
            asked = probe_effect;
            demo.start(asked < 0 ? -1 : asked / 8, asked < 0 ? 0 : asked % 8);
        }
#endif
        demo.update();
        bn::core::update();
#ifdef PROBE
        measure(demo);
#endif
    }
}
