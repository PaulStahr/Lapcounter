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

#include "themes.h"
#include "options.h"
#include "data.h"

#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cstdio>
#include <limits>

namespace {

// Geometry of the race screen: table top 30px below y=120, five equal rows,
// one column per member.
struct layout_metrics_t
{
    uint16_t table_top;
    uint16_t row_height;
    uint16_t left_border;
    uint16_t column_width;
};

layout_metrics_t compute_metrics(size_t member_count)
{
    layout_metrics_t m;
    m.table_top = 120 + 30;
    m.row_height = (display_height - 120) / 5;
    m.left_border = 5;
    m.column_width = (display_width - 2 * m.left_border) / (int)member_count;
    return m;
}

// Start-signal geometry (UI_CONCEPT.md, position adjusted above the spec's
// screen center): top-left anchors of the five 200x200 px lens images;
// glass centers 100px right/down (X 116..684 at Y 200, radius 52). The frame
// background (800x400, top edge at the top of the screen) has its socket
// centers exactly at the lens centers.
const int LENS_ANCHOR_X[5] = {16, 158, 300, 442, 584};
const int LENS_TOP = 100;
const int LENS_SIZE = 200;

// Elastic close motion for a gate (UI_CONCEPT.md section 6 replaces the
// spec's bezier with a bouncing close): the gate top falls 388 px under
// gravity over 420 ms (distance proportional to t^2), then bounces on the
// floor with restitution e = 0.5; bounce k lasts 2*e^k*T ms and peaks at
// e^(2k)*388 px until the peak drops below 1 px. Returns the offset of the
// gate top relative to the closed position (0 = closed, negative = above).
double gate_close_offset(double t_ms)
{
    const double H = 388.0;   // fall distance, px
    const double T = 420.0;   // free-fall time, ms
    const double e = 0.5;     // restitution
    if (t_ms <= 0.0)
    {
        return -H;
    }
    if (t_ms < T)
    {
        double u = t_ms / T;
        return -H * (1.0 - u * u);
    }
    t_ms -= T;
    double peak = e * e * H;
    double duration = 2.0 * e * T;
    while (peak >= 1.0)
    {
        if (t_ms < duration)
        {
            // Parabolic arc of one bounce: at the floor at both ends, peak
            // in the middle.
            double u = t_ms / duration;
            return -4.0 * peak * u * (1.0 - u);
        }
        t_ms -= duration;
        peak *= e * e;
        duration *= e;
    }
    return 0.0;
}

// Open motion: all gates open together over 850 ms from 0 to -400 with a
// smooth start and end (smoothstep approximates the spec's ease-in-out
// bezier). At -400 the gate bottom edge sits exactly at the header line
// (Y 80) and the clip hides it completely.
double gate_open_offset(double t_ms)
{
    const double OPEN_MS = 850.0;
    if (t_ms <= 0.0)
    {
        return 0.0;
    }
    if (t_ms >= OPEN_MS)
    {
        return -400.0;
    }
    double u = t_ms / OPEN_MS;
    return -400.0 * u * u * (3.0 - 2.0 * u);
}

// Draws a string with extra letter tracking, centred on x_center. The
// deficit line of the gate stencil uses +3 px tracking per the concept.
void draw_tracked_text(ALLEGRO_FONT * f, ALLEGRO_COLOR col, const char * text, float x_center, float y_top, float tracking)
{
    if (!f || !text)
    {
        return;
    }
    float total = 0.0f;
    for (const char * p = text; *p; ++p)
    {
        char c[2] = {*p, '\0'};
        total += al_get_text_width(f, c) + tracking;
    }
    if (total > tracking)
    {
        total -= tracking;   // no trailing tracking after the last glyph
    }
    float x = x_center - total / 2.0f;
    for (const char * p = text; *p; ++p)
    {
        char c[2] = {*p, '\0'};
        al_draw_textf(f, col, x, y_top, ALLEGRO_ALIGN_LEFT, "%s", c);
        x += al_get_text_width(f, c) + tracking;
    }
}
}

void car_field_t::draw(race_item const & race)
{
    layout_metrics_t m = compute_metrics(race.member_count());
    // Background color bars, one per car: brightest under the car, fading out
    // toward both screen edges. Drawn before the cars so they stay behind.
    for (size_t i = 0; i < race.member_count(); ++i)
    {
        ALLEGRO_BITMAP *bar_bitmap = car_bitmaps[race.members[i]._slot];
        int bar_place = race.members[i].round_times.size() == 0 ? race.member_count() : race.get_current_place(race.members[i]);
        float bw = al_get_bitmap_width(bar_bitmap), bh = al_get_bitmap_height(bar_bitmap);
        float bsh = 0.25 * display_width * bh * 0.9 / bw;
        float bar_thickness = bsh / 3;
        float bar_center = bar_place * 40 + 5;
        float peak_x = m.left_border + m.column_width * i + m.column_width / 2;
        ALLEGRO_COLOR col = CAR_COLORS[race.members[i]._slot];
        for (float x = 0; x < display_width; x += 4)
        {
            float xc = x + 2;
            float alpha = std::min(xc / peak_x, (display_width - xc) / (display_width - peak_x));
            alpha = std::max(0.0f, std::min(1.0f, alpha));
            al_draw_filled_rectangle(x, bar_center - bar_thickness/2, x + 4, bar_center + bar_thickness/2,
                                     al_map_rgba_f(col.r * alpha, col.g * alpha, col.b * alpha, col.a * alpha));
        }
    }
    for (size_t i = 0; i < race.member_count(); ++i)
    {
        race_data_item const & race_member = race.members[i];
        if (opt._car_sprites)
        {
            ALLEGRO_BITMAP *bitmap = car_bitmaps[race_member._slot];
            int current_place = race_member.round_times.size() == 0 ? race.member_count() : race.get_current_place(race_member);
            float w = al_get_bitmap_width(bitmap), h = al_get_bitmap_height(bitmap);
            float sh = 0.25 * display_width * h * 0.9 / w;
            float car_top = current_place * 40 - sh/2 + 5;
            al_draw_scaled_bitmap(bitmap, 0, 0, w, h, m.left_border + m.column_width * i + m.column_width / 2 - display_width * 0.25 * 0.45, car_top, display_width * 0.25 * 0.9, sh, 0);
        }
    }
}

void times_table_t::draw(race_item const & race, nanotime_t now)
{
    layout_metrics_t m = compute_metrics(race.member_count());
    int runden = (int)race.rounds;
    // Race number font: Digi-Tech when the race_font option selects it
    // (UI_CONCEPT.md section 3 wants Digi-Tech for all LED numbers), classic
    // Courier otherwise. The name row below stays Courier: it is a label, not
    // a number. init() guarantees the Digi-Tech pointers are usable (they fall
    // back to the classic fonts when the file is missing).
    ALLEGRO_FONT *num_font       = opt._race_font == 1 ? font_digitech       : font;
    ALLEGRO_FONT *num_font_small = opt._race_font == 1 ? font_digitech_small : font_small;
    ALLEGRO_FONT *num_font_big   = opt._race_font == 1 ? font_digitech_big   : font_big;
    for (size_t i = 0; i < race.member_count(); ++i)
    {
        race_data_item const & race_member = race.members[i];
        int round = race.get_round(race_member);
        size_t column_pos = m.left_border + m.column_width * i + m.column_width / 2;
        bool finished = race.has_finished(race_member);
        // Sensor flash: a short-lived rectangle in the activated column, triggered by
        // the last recorded lap time (so no flash on false starts or after finishing).
        if (opt._sensor_flash)
        {
            nanotime_t since_flash = now - race_member.get_absolut_last_time();
            nanotime_t flash_total = 3 * frequency / 10;        // 300 ms
            nanotime_t flash_fade_in = 6 * frequency / 100;     // 60 ms
            if (since_flash >= 0 && since_flash < flash_total)
            {
                float alpha = since_flash < flash_fade_in ? (float)since_flash / flash_fade_in
                                                          : 1.0f - (float)(since_flash - flash_fade_in) / (flash_total - flash_fade_in);
                ALLEGRO_COLOR col = CAR_COLORS[race_member._slot];
                float flash_w = m.column_width;
                al_draw_filled_rectangle(column_pos - flash_w/2, m.table_top, column_pos + flash_w/2, m.table_top + m.row_height*5,
                                         al_map_rgba_f(col.r * alpha, col.g * alpha, col.b * alpha, col.a * alpha));
            }
        }
        al_draw_text(font, FOREGROUND_COLOR, column_pos, m.table_top + m.row_height * 0, ALLEGRO_ALIGN_LEFT, race_member.belongs_to_player->first_name.c_str());
        if (opt._round_rects)
        {
            // Replace the round number with a row of rectangles in the player's color:
            // filled = finished rounds, striped = active round, empty = remaining rounds.
            int filled_rounds = finished ? runden : std::max(0, round - 1);
            bool show_active = !finished && round >= 1;
            if (runden > 0)
            {
                float rects_total_w = m.column_width * 0.8f;
                float gap = 4.0f;
                float rect_w = (rects_total_w - gap * (runden - 1)) / runden;
                float rect_h = 36.0f;
                float rects_left = column_pos - rects_total_w / 2;
                float rects_top = m.table_top + m.row_height * 1 + (m.row_height - rect_h) / 2;
                ALLEGRO_COLOR col = CAR_COLORS[race_member._slot];
                for (int k = 0; k < runden; ++k)
                {
                    float left = rects_left + k * (rect_w + gap);
                    if (k < filled_rounds)
                    {
                        al_draw_filled_rectangle(left, rects_top, left + rect_w, rects_top + rect_h,
                                                 al_map_rgba_f(col.r, col.g, col.b, col.a));
                        al_draw_rectangle(left, rects_top, left + rect_w, rects_top + rect_h,
                                          al_map_rgba_f(col.r, col.g, col.b, col.a), 2.0f);
                    }
                    else if (show_active && k == filled_rounds)
                    {
                        // Vertical stripes inside an outlined box mark the active round.
                        al_draw_rectangle(left, rects_top, left + rect_w, rects_top + rect_h,
                                          al_map_rgba_f(col.r, col.g, col.b, col.a), 2.0f);
                        const float inset = 2.0f;
                        for (float x = left + inset; x < left + rect_w - inset - 0.01f; x += 6.0f)
                        {
                            float x_end = std::min(x + 3.0f, left + rect_w - inset);
                            al_draw_filled_rectangle(x, rects_top + inset, x_end, rects_top + rect_h - inset,
                                                     al_map_rgba_f(col.r, col.g, col.b, col.a));
                        }
                    }
                    else
                    {
                        al_draw_rectangle(left, rects_top, left + rect_w, rects_top + rect_h,
                                          al_map_rgba_f(col.r, col.g, col.b, col.a), 2.0f);
                    }
                }
            }
        }
        else
        {
            al_draw_textf(num_font, FOREGROUND_COLOR, column_pos, m.table_top + m.row_height * 1, ALLEGRO_ALIGN_RIGHT, "%d", round);
            al_draw_textf(num_font_small, FOREGROUND_COLOR, column_pos, m.table_top + m.row_height * 1 + 20, ALLEGRO_ALIGN_LEFT, "/%d", runden);
        }

        draw_time(num_font, finished || race_member.get_best_time_index() + 1 == race_member.round_times.size() ? SELECTION_COLOR : FOREGROUND_COLOR, column_pos, m.table_top + m.row_height * 2, ALLEGRO_ALIGN_CENTER, time_format, finished ? race_member.get_best_time() : race_member.get_relative_last_time());
        draw_time(num_font, FOREGROUND_COLOR, column_pos, m.table_top + m.row_height * 3, ALLEGRO_ALIGN_CENTER, time_format, race_member.get_absolut_last_time() == std::numeric_limits<nanotime_t>::max() ? std::numeric_limits<nanotime_t>::max() : (race_member.get_absolut_last_time() - race.race_start_time));

        draw_ptime(num_font_small, FOREGROUND_COLOR, column_pos + 10, m.table_top + m.row_height * 4, ALLEGRO_ALIGN_CENTER, time_format, race.timediff_to_first(race_member));
        if (opt._place_badges && finished)
        {
            int place = race.get_place(race_member);
            if (place != -1)
            {
                al_draw_filled_circle(column_pos, m.table_top + m.row_height * 0 + 30, 30, al_map_rgb(200, 200, 200));
                al_draw_textf(num_font_big, COLOR_RED, column_pos, m.table_top + m.row_height * 0, ALLEGRO_ALIGN_CENTRE, "%d", place);
            }
        }
    }
}

void starting_lights_t::draw(race_item const & race)
{
    // Dumb renderer: the racing loop in main.cpp owns the sequence timing
    // and the sounds, and stores the current state in race.start_signal.
    start_signal_state_t const & s = race.start_signal;
    // The whole band slides up out of the window: the circles rest at
    // y=50 and travel 100 px, so the band (0..100) is gone at slide=1.
    if (s.slide >= 1.0)
    {
        return;
    }
    int32_t ylightpos = static_cast<int32_t>(50.0 - 100.0 * s.slide);
    al_draw_filled_rectangle (display_width/2 - 250, 0, display_width/2 + 250, ylightpos + 50, FOREGROUND_COLOR);
    for (size_t i = 0; i < 5; i++)
    {
        ALLEGRO_COLOR col = s.all_green ? COLOR_GREEN : i < s.red_count ? COLOR_RED : FOREGROUND_COLOR;
        al_draw_filled_circle(100*i + display_width/2 - 200, ylightpos, 40, col);
    }
}

start_signal_t::start_signal_t(const std::string & theme)
{
    frame      = al_load_bitmap(("build/themes/" + theme + "/start-frame.png").c_str());
    lens_off   = al_load_bitmap("build/themes/common/lens-off.png");
    lens_red   = al_load_bitmap("build/themes/common/lens-red.png");
    lens_green = al_load_bitmap("build/themes/common/lens-green.png");
    if (!frame || !lens_off || !lens_red || !lens_green)
    {
        std::cerr << "Error loading the start signal images (theme '" << theme << "')." << std::endl;
    }
}

start_signal_t::~start_signal_t()
{
    if (frame)      al_destroy_bitmap(frame);
    if (lens_off)   al_destroy_bitmap(lens_off);
    if (lens_red)   al_destroy_bitmap(lens_red);
    if (lens_green) al_destroy_bitmap(lens_green);
}

void start_signal_t::draw(race_item const & race, nanotime_t now)
{
    (void)now;
    // Dumb renderer: the racing loop in main.cpp owns the sequence timing and
    // the sounds, and stores the current state in race.start_signal.
    start_signal_state_t const & s = race.start_signal;
    if (s.slide >= 1.0)
    {
        drawn = false;
        lights = 0;
        return;
    }
    drawn = true;
    // The whole element (frame background + lenses) slides up out of the
    // window: 0 at rest, the frame height once the exit slide is complete.
    double offset = s.slide * (frame ? (double)al_get_bitmap_height(frame) : (double)(LENS_TOP + LENS_SIZE));
    if (frame)
    {
        al_draw_bitmap(frame, 0, -offset, 0);
    }
    for (size_t i = 0; i < 5; ++i)
    {
        ALLEGRO_BITMAP *bmp = lens_off;
        if (s.all_green)
        {
            bmp = lens_green;
        }
        else if (i < s.red_count)
        {
            bmp = lens_red;
        }
        al_draw_bitmap(bmp, LENS_ANCHOR_X[i], LENS_TOP - offset, 0);
    }
    lights = s.all_green ? 5 : s.red_count;
}

int start_signal_t::x() const { return LENS_ANCHOR_X[0]; }
int start_signal_t::y() const { return LENS_TOP; }
int start_signal_t::width() const { return LENS_ANCHOR_X[4] + LENS_SIZE - LENS_ANCHOR_X[0]; }
int start_signal_t::height() const { return LENS_SIZE; }

gates_t::gates_t(const std::string & theme)
{
    if (theme.empty())
    {
        // Classic layout: no gate assets, no gates.
        return;
    }
    gate      = al_load_bitmap(("build/themes/" + theme + "/gate.png").c_str());
    joints    = al_load_bitmap(("build/themes/" + theme + "/gate-joints.png").c_str());
    band      = al_load_bitmap("build/themes/lane/band.png");
    glass     = al_load_bitmap("build/themes/lane/gate-band-glass.png");
    // The Pit Wall LED theme adds two bolts at the bottom band.
    if (theme == "pit-wall-led")
    {
        bolt = al_load_bitmap("build/themes/lane/gate-bolt.png");
    }
    place_font = al_load_font("build/themes/fonts/Capture-It.ttf", 214, 0);
    // TODO (cosmetic, deliberately not changed yet): at size 66 plus the +3 px
    // tracking the gap line ("+00.32") measures ~190 px, i.e. exactly the gate
    // width, so it touches the column edges; UI_CONCEPT.md section 6 wants at
    // most 160 px (the concept compresses it horizontally). If it looks wrong,
    // the cheap fixes are a smaller gap font, less tracking, or a per-gate
    // horizontal clip.
    gap_font   = al_load_font("build/themes/fonts/Capture-It.ttf", 66, 0);
    if (!gate || !joints || !band || !glass || (theme == "pit-wall-led" && !bolt))
    {
        std::cerr << "Error loading the gate images (theme '" << theme << "')." << std::endl;
    }
}

gates_t::~gates_t()
{
    if (gate)       al_destroy_bitmap(gate);
    if (joints)     al_destroy_bitmap(joints);
    if (band)       al_destroy_bitmap(band);
    if (glass)      al_destroy_bitmap(glass);
    if (bolt)       al_destroy_bitmap(bolt);
    if (place_font) al_destroy_font(place_font);
    if (gap_font)   al_destroy_font(gap_font);
}

void gates_t::draw(race_item const & race, nanotime_t now,
                   std::vector<nanotime_t> const & close_start,
                   nanotime_t all_finished_at)
{
    if (!gate)
    {
        // Classic layout or failed load: nothing to draw.
        return;
    }
    layout_metrics_t m = compute_metrics(race.member_count());
    int gate_w = al_get_bitmap_width(gate);
    // Only the slice below the header line (Y 80) is visible; the falling
    // gates emerge from behind the header like in the concept.
    al_set_clipping_rectangle(0, 80, display_width, display_height - 80);
    // Open phase: 2900 ms after the last finish all gates open together.
    // The offset is the same for every gate, so compute it once.
    double open_offset = 0.0;
    bool opening = false;
    if (all_finished_at != std::numeric_limits<nanotime_t>::max())
    {
        nanotime_t open_start = all_finished_at + ticks_for_ms(2900);
        if (now >= open_start)
        {
            opening = true;
            open_offset = gate_open_offset((now - open_start) * 1000.0 / static_cast<double>(frequency));
            if (open_offset <= -400.0)
            {
                // Fully hidden behind the header line.
                al_reset_clipping_rectangle();
                return;
            }
        }
    }
    for (size_t i = 0; i < race.member_count(); ++i)
    {
        double offset;
        if (opening)
        {
            offset = open_offset;
        }
        else if (close_start[i] != 0)
        {
            offset = gate_close_offset((now - close_start[i]) * 1000.0 / static_cast<double>(frequency));
        }
        else
        {
            // This lane has not finished yet: no gate.
            continue;
        }
        race_data_item const & race_member = race.members[i];
        ALLEGRO_COLOR col = CAR_COLORS[race_member._slot];
        int gx = m.left_border + m.column_width * i + (m.column_width - gate_w) / 2;
        int gy = 80 + static_cast<int>(offset);
        // 1. Gate face of the theme.
        al_draw_bitmap(gate, gx, gy, 0);
        // 2. Stencil text in the lane color, centred at gate-local X 95:
        //    the final place (size 214, baseline gate-local Y 234) and the
        //    deficit to the first (size 66, baseline Y 324, empty on the
        //    winner's gate). Baselines are converted to text tops via the
        //    font ascent.
        int place = race.get_place(race_member);
        if (place_font && place >= 1)
        {
            int top = gy + 234 - al_get_font_ascent(place_font);
            al_draw_textf(place_font, col, gx + 95, top, ALLEGRO_ALIGN_CENTRE, "%d", place);
        }
        if (gap_font && place > 1)
        {
            nanotime_t gap = race.timediff_to_first(race_member);
            char buf[32];
            if (gap == std::numeric_limits<nanotime_t>::max())
            {
                std::snprintf(buf, sizeof(buf), "+--.--");
            }
            else
            {
                std::snprintf(buf, sizeof(buf), "+%02u.%02u",
                              static_cast<unsigned>(gap / frequency),
                              static_cast<unsigned>((gap * 100 / frequency) % 100));
            }
            int top = gy + 324 - al_get_font_ascent(gap_font);
            draw_tracked_text(gap_font, col, buf, gx + 95, top, 3.0f);
        }
        // 3. Slat joints, congruent with the gate face, above the digits.
        if (joints)
        {
            al_draw_bitmap(joints, gx, gy, 0);
        }
        // 4. Bottom band: the lane color band (tinted white mask), the
        //    glass overlay in its original gray, and the two bolts (Pit
        //    Wall LED) at gate-local X 7/175, Y 390.
        if (band)
        {
            al_draw_tinted_bitmap(band, col, gx, gy + 388, 0);
        }
        if (glass)
        {
            al_draw_bitmap(glass, gx, gy + 388, 0);
        }
        if (bolt)
        {
            al_draw_bitmap(bolt, gx + 7, gy + 390, 0);
            al_draw_bitmap(bolt, gx + 175, gy + 390, 0);
        }
    }
    al_reset_clipping_rectangle();
}
