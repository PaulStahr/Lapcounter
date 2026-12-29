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
// of the window and nothing is drawn.
class starting_lights_t
{
public:
    void draw(race_item const & race);
};

// Themed start signal ("Startampel") per UI_CONCEPT.md: the theme-specific
// start-frame PNG as background (top edge at the top of the screen) with five
// glass lenses (off/red/green PNG states) in its sockets. A dumb renderer:
// the racing loop in main.cpp owns the sequence timing and the sounds and
// stores the current state in race.start_signal; this element only draws it,
// and slides the whole element (frame + lenses) up out of the window once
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

// Goal gates per UI_CONCEPT.md section 6: one gate per lane closes over the
// lane when a driver finishes, with an elastic bouncing close motion, and all
// gates open together 2900 ms after the last finish. A dumb renderer: the
// racing loop in main.cpp owns the timing (when each lane closed, when the
// race ended) and passes the timestamps in; this element computes the
// per-gate offset per draw call and draws the gate layers (face, stencil
// text, joints, bottom band). An empty theme string means "no gates"
// (classic layout); draw() then does nothing.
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

// The classic layout: car field, results table, countdown lights.
class classic_layout_t
{
public:
    void draw(race_item const & race, nanotime_t now)
    {
        car_field.draw(race);
        times_table.draw(race, now);
        starting_lights.draw(race);
    }
private:
    car_field_t car_field;
    times_table_t times_table;
    starting_lights_t starting_lights;
};

// The themed race screen layout (Pit Wall LED, Shoji): the classic race data
// (car field, results table), but the countdown band is replaced by the
// themed start signal (UI_CONCEPT.md section 4).
class themed_layout_t
{
public:
    explicit themed_layout_t(const std::string & theme) : start_signal(theme) {}
    void draw(race_item const & race, nanotime_t now)
    {
        car_field.draw(race);
        times_table.draw(race, now);
        start_signal.draw(race, now);
    }
    // The start signal, so the racing logic can query its state
    // (is_drawn / light_count / draw position).
    start_signal_t & signal() { return start_signal; }
private:
    car_field_t car_field;
    times_table_t times_table;
    start_signal_t start_signal;
};

#endif
