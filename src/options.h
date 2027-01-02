#ifndef OPTIONS_H
#define OPTIONS_H

#include <cstdint>
#include <array>
#include <iosfwd>

// Three-state value for a toggleable display element: "preset" follows the
// default of the current layout preset, "on"/"off" force the element. A
// missing key in options.txt leaves the value at its default initialiser,
// i.e. "preset", so stale option files pick up new defaults automatically.
struct tri_state
{
    int8_t _v = -1;   // -1 = preset, 0 = off, 1 = on

    tri_state() = default;
    tri_state(int8_t v) : _v(v) {}

    // Effective value: preset resolves to the element's preset default.
    bool resolve(bool preset_default) const { return _v < 0 ? preset_default : _v != 0; }
    // Advance preset -> on -> off -> preset (forward / backward).
    void cycle()     { _v = _v < 0 ? 1 : (_v == 1 ? 0 : -1); }
    void cycle_rev() { _v = _v < 0 ? 0 : (_v == 0 ? 1 : -1); }
    // Display name used by the settings screen: "preset", "on" or "off".
    const char * name() const { return _v < 0 ? "preset" : (_v != 0 ? "on" : "off"); }
};

// Preset defaults for the tri-state element options: what "preset" resolves
// to at draw time. All layout presets currently share these; if a preset ever
// needs different defaults, this becomes a per-preset table.
namespace preset_defaults
{
constexpr bool sensor_flash  = true;
constexpr bool round_rects   = true;
constexpr bool car_sprites   = true;
constexpr bool place_badges  = true;
constexpr bool debug_overlay = false;
}

// Default member initialisers mirror the shipped options.txt, so "set to
// preset defaults" (options_t{}) reproduces the factory configuration and a
// fresh install without an options.txt behaves the same.
struct options_t
{
    uint32_t    _led_stripe_white = 0x70FFFF;
    uint32_t    _led_stripe_count = 0;
    uint32_t    _led_stripe_start = 0x70FFFF;
    uint32_t    _led_stripe_prestart = 0x70FFFF;
    tri_state    _debug_overlay;      // default: preset
    uint32_t    _color_error = 0xFF0000;
    uint32_t    _color_background = 0x000000;
    uint32_t    _color_foreground = 0xFFFFFF;
    uint32_t    _color_selection = 0xFFFF00;
    uint8_t     _max_player = 4;
    tri_state    _sensor_flash;        // default: preset
    tri_state    _round_rects;          // default: preset
    tri_state    _car_sprites;           // default: preset
    tri_state    _place_badges;          // default: preset
    uint8_t     _layout = 2;         // race screen preset: 0 = classic, 1 = arcade (Pit Wall LED), 2 = japanese (Shoji)
    uint8_t     _race_font = 1;       // race number font: 0 = classic (Courier), 1 = Digi-Tech
    uint8_t     _start_lights = 0;    // starting-lights look: 0 = preset (follows _layout), 1 = classic band, 2 = arcade (Pit Wall LED), 3 = japanese (Shoji)
    std::array<uint8_t, 4> _input_pin = {0, 2, 3, 4};
};

std::istream & operator >> (std::istream & input, options_t & opt);

std::ostream & operator << (std::ostream & output, options_t const & opt);

#endif