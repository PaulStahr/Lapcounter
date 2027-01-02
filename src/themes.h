/*
Copyright (c) 2019 Paul Stahr

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#ifndef THEMES_H
#define THEMES_H

// main.h relies on its includer to have provided the Allegro font/graphics
// headers and the tournee types it references; themes.h supplies them so it is
// self-contained.
#include <allegro5/allegro.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>

#include "tournee_plan_creator.h"

#include "main.h"

#include <cstdint>
#include <vector>

// Layout elements for the classic race screen: each draws one part of the
// screen, a layout composes them, and the race loop in main.cpp drives them.

// Countdown lights band: colored band and five circles. A dumb renderer of
// race.start_signal (timing and sounds are owned by the racing loop in
// main.cpp); once race.start_signal.slide reaches 1 the band has slid up out
// of the window and nothing is drawn. Which of the three starting-lights looks
// (this band, Pit Wall LED, Shoji) is drawn is the independent "start_lights"
// option; the race loop resolves it and draws exactly one renderer.
class starting_lights_t
{
public:
    void draw(race_item const & race);
};

// Themed start signal ("Startampel", general.md section 4): the theme's
// start-frame PNG (top edge at the top of the screen) with five glass lenses
// (off/red/green states) in its sockets. A dumb renderer of race.start_signal,
// updated by the racing loop; slides up out of the window once
// race.start_signal.slide reaches 1.
class start_signal_t
{
public:
    explicit start_signal_t(const std::string & theme);
    ~start_signal_t();
    void draw(race_item const & race, nanotime_t now);
    bool is_drawn() const { return drawn; }
    size_t light_count() const { return lights; }
    int x() const;
    int y() const;
    int width() const;
    int height() const;
private:
    ALLEGRO_BITMAP *frame = nullptr;
    ALLEGRO_BITMAP *lens_off = nullptr;
    ALLEGRO_BITMAP *lens_red = nullptr;
    ALLEGRO_BITMAP *lens_green = nullptr;
    bool drawn = false;
    size_t lights = 0;
};

// Goal gates (general.md section 6): one gate per physical slot; it closes
// over the lane when its driver finishes (elastic bouncing motion) and the
// finished lanes' gates open together 2900 ms after the last finish. Unfilled
// slots keep a permanently closed gate. A dumb renderer: the racing loop owns
// the timing and passes the timestamps in. An empty theme string means "no
// gates" (classic layout).
class gates_t
{
public:
    explicit gates_t(const std::string & theme);
    ~gates_t();
    void draw(race_item const & race, nanotime_t now,
              std::vector<nanotime_t> const & close_start,
              nanotime_t all_finished_at);
private:
    ALLEGRO_BITMAP *gate = nullptr;      // theme gate face, 190x400
    ALLEGRO_BITMAP *joints = nullptr;    // theme slat joints, 190x400
    ALLEGRO_BITMAP *band = nullptr;      // lane band, white tint mask, 190x12
    ALLEGRO_BITMAP *glass = nullptr;     // band glass overlay, original gray
    ALLEGRO_BITMAP *bolt = nullptr;      // lane bolt, 8x8 (Pit Wall LED only)
    ALLEGRO_FONT *place_font = nullptr;  // Capture-It, size 214 (final place)
    ALLEGRO_FONT *gap_font = nullptr;    // Capture-It, size 66 (deficit)
};

// Themed background: the opaque theme board (800x400, lane area below the
// header line) and header (800x80) PNGs. Pit Wall LED additionally has
// header-result.png, which replaces the header in the result view; Shōji keeps
// the race header (the ERGEBNIS title is drawn over it at runtime).
class theme_background_t
{
public:
    explicit theme_background_t(const std::string & theme);
    ~theme_background_t();
    void draw(bool results);
private:
    ALLEGRO_BITMAP *board = nullptr;
    ALLEGRO_BITMAP *header = nullptr;
    ALLEGRO_BITMAP *header_result = nullptr;  // Pit Wall LED only
};

// Full-width faded color bars (one per car) plus the car sprites.
class car_field_t
{
public:
    void draw(race_item const & race);
};

// Results table per car column: flash, name, round progress, times, place badge.
class times_table_t
{
public:
    void draw(race_item const & race, nanotime_t now);
private:
    size_t time_format = 1;
};

// LED number strings (general.md section 3, "LED set"): every glyph sits in a
// cell of its own width (digits and dash 0.625, dot 0.20, colon 0.22, plus
// 0.46 times the font size); a string wider than max_width is scaled
// width-only to exactly that width, shorter strings stay centred, the
// baseline never moves. All glyphs come from the Digi-Tech font, which
// carries the LED style for '.' ':' '+' itself. `font` must be loaded at
// `font_size`: the cell maths assumes the em box matches it.
class led_strings_t
{
public:
    led_strings_t();
    ~led_strings_t();
    void draw(ALLEGRO_FONT *font, ALLEGRO_COLOR col, const char *text,
              float x_center, float y_baseline, float font_size, float max_width);
private:
    ALLEGRO_BITMAP *scratch;  // width-compression surface, grown on demand
    void ensure_scratch(int w, int h);
    // Draws the glyphs of text at the computed cell positions onto the current
    // target: x0 is the left edge of the first cell, baseline_y the shared
    // baseline. Everything uses the font (pen at the cell's left edge, so the
    // font's own metrics place the ink — the seven-segment '1' stays
    // right-aligned in its cell; the punctuation glyphs are centred in theirs).
    void draw_cells(ALLEGRO_FONT *font, ALLEGRO_COLOR col, const char *text,
                    float x0, float baseline_y, float font_size);
};

// Race clock in the header centre: the current race time, formatted M:SS.HH
// (timing.md "Time format"), Digi-Tech 7 size 59, max width 238 px, centred
// at X 400, baseline Y 66, in the theme's header colour. Hidden once the race
// is over — the result view takes the header over.
class header_clock_t
{
public:
    explicit header_clock_t(const std::string & theme);
    ~header_clock_t();
    void draw(race_item const & race, nanotime_t now);
private:
    led_strings_t strings;
    ALLEGRO_FONT *font = nullptr;   // Digi-Tech 7, size 59
    ALLEGRO_COLOR col;
};

// Themed race-view lane elements (general.md section 5): the lane colour bar
// with sheen, the per-lane number stack (placement with dot, last lap, gap)
// and the lap housing with one window per lap. The lanes are the four fixed
// 200 px columns (section 1) — they never move, only the digits change.
class lane_stack_t
{
public:
    explicit lane_stack_t(const std::string & theme);
    ~lane_stack_t();
    void draw(race_item const & race);
private:
    led_strings_t strings;
    ALLEGRO_FONT *place_font = nullptr;  // Digi-Tech 7, size 96
    ALLEGRO_FONT *lap_font = nullptr;    // Digi-Tech 7, size 60
    ALLEGRO_FONT *gap_font = nullptr;    // Digi-Tech 7, size 64
    ALLEGRO_BITMAP *band[4] = {};        // lane-tinted colour bar, 190x12
    ALLEGRO_BITMAP *sheen = nullptr;     // untinted sheen overlay, 190x12
    ALLEGRO_BITMAP *housing = nullptr;   // lap housing, 166x35
    ALLEGRO_BITMAP *bevel = nullptr;     // wide window bevel (rim + inner margin), 120x25
    ALLEGRO_BITMAP *glare = nullptr;     // wide low-alpha glare strip (white 12 %), 120x6
    ALLEGRO_BITMAP *lap[4] = {};         // completed window, 44x19, lane-tinted
    ALLEGRO_BITMAP *hatch[4] = {};       // current-window hatch mask, 148x19, lane-tinted
    ALLEGRO_BITMAP *glass = nullptr;     // window glass overlay, 44x19
    ALLEGRO_COLOR pending;               // pending window fill, theme-specific
    ALLEGRO_COLOR white;                 // #F4F6FA
    ALLEGRO_COLOR amber;                 // #FFBD40, personal best
};

// Themed result view (general.md section 7): the ERGEBNIS title in the
// header, then per lane the placement with dot, the GESAMT total time, the
// BESTZEIT best lap (amber with record-crown on the absolute-best lane) and
// the ABSTAND gap — replaced by the winner cup at position 1.
class result_view_t
{
public:
    explicit result_view_t(const std::string & theme);
    ~result_view_t();
    void draw(race_item const & race);
private:
    led_strings_t strings;
    ALLEGRO_FONT *title_font = nullptr;  // BarlowCondensed-Bold, 38
    ALLEGRO_FONT *label_font = nullptr;  // BarlowCondensed-Medium, 26
    ALLEGRO_FONT *place_font = nullptr;  // Digi-Tech 7, 55
    ALLEGRO_FONT *total_font = nullptr;  // Digi-Tech 7, 52
    ALLEGRO_FONT *best_font = nullptr;   // Digi-Tech 7, 54
    ALLEGRO_FONT *gap_font = nullptr;    // Digi-Tech 7, 56
    ALLEGRO_BITMAP *band[4] = {};        // lane-tinted colour bar, 190x12
    ALLEGRO_BITMAP *sheen = nullptr;     // untinted sheen overlay, 190x12
    ALLEGRO_BITMAP *cup = nullptr;       // winner cup, 80x68, gold remapped
    ALLEGRO_BITMAP *crown = nullptr;     // record crown, 32x25, gold remapped
    ALLEGRO_COLOR header;                // ERGEBNIS title colour, theme header
    ALLEGRO_COLOR white;                 // #F4F6FA
    ALLEGRO_COLOR amber;                 // #FFBD40
};

// The classic layout: car field and results table. The starting lights are no
// longer part of it: their look is an independent option (start_lights) and the
// race loop in main.cpp draws the resolved renderer in front of the layout.
class classic_layout_t
{
public:
    void draw(race_item const & race, nanotime_t now)
    {
        car_field.draw(race);
        times_table.draw(race, now);
    }
private:
    car_field_t car_field;
    times_table_t times_table;
};

// The themed race screen layout (Pit Wall LED, Shoji): the themed background
// (board + header), the themed per-lane number stack during the race and the
// themed result view once all drivers have finished. No car field: the themed
// views are clean per-lane stacks (general.md sections 5 and 7). The themed
// start signal is a separate element (start_signal_t) that the racing loop in
// main.cpp draws in front of the goal gates (general.md section 1).
class themed_layout_t
{
public:
    explicit themed_layout_t(const std::string & theme)
        : background(theme), clock(theme), lanes(theme), results(theme) {}
    void draw(race_item const & race, nanotime_t now);
private:
    theme_background_t background;
    header_clock_t clock;
    lane_stack_t lanes;
    result_view_t results;
};

#endif
