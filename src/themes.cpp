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
#include <cmath>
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

// Start-signal geometry (general.md section 4, positioned above the screen
// center): top-left anchors of the five 200x200 px lens images;
// glass centers 100px right/down (X 116..684 at Y 200, radius 52). The frame
// background (800x400, top edge at the top of the screen) has its socket
// centers exactly at the lens centers.
const int LENS_ANCHOR_X[5] = {16, 158, 300, 442, 584};
const int LENS_TOP = 100;
const int LENS_SIZE = 200;

// Elastic close motion for a gate (see ai-export/layout/timing.md, "Gate
// close motion"): the gate top falls 388 px under gravity over 420 ms
// (distance proportional to t^2), then bounces on the floor with restitution
// e = 0.5; bounce k lasts 2*e^k*T ms and peaks at e^(2k)*388 px until the
// peak drops below 1 px. Returns the offset of the gate top relative to the
// closed position (0 = closed, negative = above).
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

// Open motion: all gates open together over 850 ms from 0 to -400 on a
// smoothstep curve with soft start and release (per timing.md). At -400 the
// gate bottom edge sits exactly at the header line (Y 80) and the clip hides
// it completely.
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
    // (general.md section 3 wants Digi-Tech for all LED numbers), classic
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
    if (theme.empty())
    {
        // Classic layout: no start-signal assets, no lights.
        return;
    }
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
    if (!frame)
    {
        // Classic layout or failed load: nothing to draw.
        drawn = false;
        lights = 0;
        return;
    }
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
    // width, so it touches the column edges; general.md section 6 wants at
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
    // Only the slice below the header line (Y 80) is visible; the falling
    // gates emerge from behind the header like in the concept.
    al_set_clipping_rectangle(0, 80, display_width, display_height - 80);
    // Open phase: 2900 ms after the last finish the gates of the finished
    // lanes open together; unselected slots keep their permanently closed
    // gate and never open, not even when the race ends.
    double open_offset = 0.0;
    bool opening = false;
    if (all_finished_at != std::numeric_limits<nanotime_t>::max())
    {
        nanotime_t open_start = all_finished_at + ticks_for_ms(2900);
        if (now >= open_start)
        {
            opening = true;
            open_offset = gate_open_offset((now - open_start) * 1000.0 / static_cast<double>(frequency));
        }
    }
    // The themed layouts use the four fixed 200 px physical columns
    // (general.md section 1): every gate stands at 200*slot + 5, never in a
    // compressed member column. Slots without an activated member keep a
    // permanently closed gate.
    int total_slots = std::min(static_cast<int>(opt._max_player), 4);
    int member_at_slot[4] = {-1, -1, -1, -1};
    for (size_t i = 0; i < race.member_count(); ++i)
    {
        int slot = static_cast<int>(race.members[i]._slot);
        if (slot >= 0 && slot < total_slots)
        {
            member_at_slot[slot] = static_cast<int>(i);
        }
    }
    for (int slot = 0; slot < total_slots; ++slot)
    {
        int member_index = member_at_slot[slot];
        double offset;
        if (member_index >= 0 && opening)
        {
            offset = open_offset;
        }
        else if (member_index >= 0 && close_start[member_index] != 0)
        {
            offset = gate_close_offset((now - close_start[member_index]) * 1000.0 / static_cast<double>(frequency));
        }
        else if (member_index >= 0)
        {
            // This lane has not finished yet: no gate.
            continue;
        }
        else
        {
            // Unselected slot: the gate stays permanently closed.
            offset = 0.0;
        }
        int gx = 200 * slot + 5;
        int gy = 80 + static_cast<int>(offset);
        // 1. Gate face of the theme.
        al_draw_bitmap(gate, gx, gy, 0);
        if (member_index >= 0)
        {
            race_data_item const & race_member = race.members[member_index];
            ALLEGRO_COLOR col = CAR_COLORS[race_member._slot];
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
        }
        // 3. Slat joints, congruent with the gate face, above the digits.
        if (joints)
        {
            al_draw_bitmap(joints, gx, gy, 0);
        }
        // 4. Bottom band: the lane color band (tinted white mask) and the
        //    glass overlay in its original gray, only for activated lanes; a
        //    closed gate on an unselected slot has no lane colour.
        if (member_index >= 0)
        {
            if (band)
            {
                al_draw_tinted_bitmap(band, CAR_COLORS[race.members[member_index]._slot], gx, gy + 388, 0);
            }
            if (glass)
            {
                al_draw_bitmap(glass, gx, gy + 388, 0);
            }
        }
        if (bolt)
        {
            al_draw_bitmap(bolt, gx + 7, gy + 390, 0);
            al_draw_bitmap(bolt, gx + 175, gy + 390, 0);
        }
    }
    al_reset_clipping_rectangle();
}

theme_background_t::theme_background_t(const std::string & theme)
{
    board  = al_load_bitmap(("build/themes/" + theme + "/board.png").c_str());
    header = al_load_bitmap(("build/themes/" + theme + "/header.png").c_str());
    // Only the Pit Wall LED theme has a result header; Shōji keeps the race
    // header for both views.
    if (theme == "pit-wall-led")
    {
        header_result = al_load_bitmap(("build/themes/" + theme + "/header-result.png").c_str());
    }
    if (!board || !header)
    {
        std::cerr << "Error loading the theme background (theme '" << theme << "')." << std::endl;
    }
}

theme_background_t::~theme_background_t()
{
    if (board)         al_destroy_bitmap(board);
    if (header)        al_destroy_bitmap(header);
    if (header_result) al_destroy_bitmap(header_result);
}

void theme_background_t::draw(bool results)
{
    // Both PNGs are fully opaque, so together board + header are the whole
    // background: the board covers the lane area below the header line, the
    // header the strip at the top of the screen.
    if (board)
    {
        int header_h = header ? al_get_bitmap_height(header) : 80;
        al_draw_bitmap(board, 0, header_h, 0);
    }
    ALLEGRO_BITMAP *hdr = (results && header_result) ? header_result : header;
    if (hdr)
    {
        al_draw_bitmap(hdr, 0, 0, 0);
    }
}

header_clock_t::header_clock_t(const std::string & theme)
    : col(theme == "shoji" ? al_map_rgb(255, 229, 172)   // #FFE5AC, shoji.md
                           : al_map_rgb(255, 189, 64))    // #FFBD40, pit-wall amber
{
    font = al_load_font("build/themes/fonts/digit-tech.7.otf", 59, 0);
    if (!font)
    {
        std::cerr << "Error loading the Digi-Tech font for the header clock." << std::endl;
    }
}

header_clock_t::~header_clock_t()
{
    if (font) al_destroy_font(font);
}

void header_clock_t::draw(race_item const & race, nanotime_t now)
{
    // The result view takes the header over (header-result.png), so the race
    // clock only stands during the race itself.
    if (race.all_finished())
    {
        return;
    }
    // race_start_time lies in the future until the official start (the racing
    // loop seeds it with now + 7 s), so clamp the elapsed time at zero.
    nanotime_t elapsed = now > race.race_start_time ? now - race.race_start_time : 0;
    // Themed time format (timing.md "Time format"): one minute digit, two
    // second digits, two hundredth digits — M:SS.HH. print_time's format 0
    // keeps two minute digits, so the themed string is formatted here.
    char text[16];
    snprintf(text, sizeof(text), "%u:%02u.%02u",
             static_cast<unsigned>(elapsed / frequency / 60),
             static_cast<unsigned>(elapsed / frequency % 60),
             static_cast<unsigned>(elapsed * 100 / frequency % 100));
    // general.md section 5: centred at X 400, baseline Y 66, max width 238.
    strings.draw(font, col, text, 400, 66, 59.0f, 238.0f);
}

namespace {

// Themed lane palette (general.md section 1), indexed by a member's _slot —
// deliberately distinct from the classic CAR_COLORS.
const ALLEGRO_COLOR LANE_COLORS[4] =
{
    al_map_rgb(255, 83, 85),   // #FF5355 red
    al_map_rgb(68, 243, 140),  // #44F38C green
    al_map_rgb(51, 229, 255),  // #33E5FF cyan
    al_map_rgb(255, 226, 65)   // #FFE241 yellow
};

// Pre-tints a white mask bitmap to col at load time, so the per-frame work
// stays a plain bitmap draw.
ALLEGRO_BITMAP * tint_bitmap(ALLEGRO_BITMAP * mask, ALLEGRO_COLOR col, int w, int h)
{
    ALLEGRO_BITMAP * out = al_create_bitmap(w, h);
    ALLEGRO_BITMAP * prev = al_get_target_bitmap();
    al_set_target_bitmap(out);
    al_draw_tinted_bitmap(mask, col, 0, 0, 0);
    al_set_target_bitmap(prev);
    return out;
}

}

lane_stack_t::lane_stack_t(const std::string & theme)
    : pending(theme == "shoji" ? al_map_rgb(41, 38, 38)    // #292626, shoji.md
                                : al_map_rgb(36, 39, 42)), // #24272A, pit-wall-led.md
      white(al_map_rgb(244, 246, 250)),            // #F4F6FA
      amber(al_map_rgb(255, 189, 64))              // #FFBD40
{
    // Steel assets for the Pit Wall LED theme, wood for Shōji.
    std::string const mat = (theme == "shoji") ? "wood" : "steel";
    ALLEGRO_BITMAP * band_mask  = al_load_bitmap("build/themes/lane/band.png");
    ALLEGRO_BITMAP * lap_mask   = al_load_bitmap(("build/themes/lane/" + mat + "-lap.png").c_str());
    ALLEGRO_BITMAP * hatch_mask = al_load_bitmap(("build/themes/lane/" + mat + "-lap-hatch.png").c_str());
    // The white masks are tinted once, per lane colour.
    for (int s = 0; s < 4; ++s)
    {
        if (band_mask)  band[s]  = tint_bitmap(band_mask,  LANE_COLORS[s], 190, 12);
        if (lap_mask)   lap[s]   = tint_bitmap(lap_mask,   LANE_COLORS[s], 44, 19);
        if (hatch_mask) hatch[s] = tint_bitmap(hatch_mask, LANE_COLORS[s], 148, 19);
    }
    if (band_mask)  al_destroy_bitmap(band_mask);
    if (lap_mask)   al_destroy_bitmap(lap_mask);
    if (hatch_mask) al_destroy_bitmap(hatch_mask);
    // The sheen and window glass are semi-transparent and stay untinted;
    // the housing is fully coloured per theme.
    sheen   = al_load_bitmap(("build/themes/lane/" + mat + "-band-sheen.png").c_str());
    glass   = al_load_bitmap(("build/themes/lane/" + mat + "-lap-glass.png").c_str());
    housing = al_load_bitmap(("build/themes/" + theme + "/lap-housing.png").c_str());
    bevel   = al_load_bitmap(("build/themes/lane/" + mat + "-lap-bevel.png").c_str());
    glare   = al_load_bitmap("build/themes/lane/lap-glare.png");
    place_font = al_load_font("build/themes/fonts/digit-tech.7.otf", 96, 0);
    lap_font   = al_load_font("build/themes/fonts/digit-tech.7.otf", 60, 0);
    gap_font   = al_load_font("build/themes/fonts/digit-tech.7.otf", 64, 0);
    if (!place_font || !lap_font || !gap_font || !housing || !band[0] || !lap[0] || !hatch[0])
    {
        std::cerr << "Error loading the lane stack images or fonts (theme '" << theme << "')." << std::endl;
    }
}

lane_stack_t::~lane_stack_t()
{
    for (int s = 0; s < 4; ++s)
    {
        if (band[s])  al_destroy_bitmap(band[s]);
        if (lap[s])   al_destroy_bitmap(lap[s]);
        if (hatch[s]) al_destroy_bitmap(hatch[s]);
    }
    if (sheen)      al_destroy_bitmap(sheen);
    if (housing)    al_destroy_bitmap(housing);
    if (glass)      al_destroy_bitmap(glass);
    if (bevel)      al_destroy_bitmap(bevel);
    if (glare)      al_destroy_bitmap(glare);
    if (place_font) al_destroy_font(place_font);
    if (lap_font)   al_destroy_font(lap_font);
    if (gap_font)   al_destroy_font(gap_font);
}

void lane_stack_t::draw(race_item const & race)
{
    if (!place_font || !lap_font || !gap_font)
    {
        return;
    }
    for (size_t i = 0; i < race.member_count(); ++i)
    {
        race_data_item const & member = race.members[i];
        size_t slot = member._slot;
        ALLEGRO_COLOR col = LANE_COLORS[slot];
        // The lanes are the four fixed 200 px physical columns (general.md
        // section 1); unselected slots keep their column empty.
        int x0 = 200 * static_cast<int>(slot);
        int cx = x0 + 100;
        // Lane colour band with the sheen overlay (local 5,0).
        if (band[slot])
        {
            al_draw_bitmap(band[slot], x0 + 5, 80, 0);
        }
        if (sheen)
        {
            al_draw_bitmap(sheen, x0 + 5, 80, 0);
        }
        size_t size = member.round_times.size();
        char text[16];
        // Placement with dot (baseline 192, max width 148): a single dash
        // until the first scored lap, then the current place — it is always
        // defined, unlike the final place.
        if (size < 2)
        {
            std::snprintf(text, sizeof(text), "-");
        }
        else
        {
            std::snprintf(text, sizeof(text), "%u.", static_cast<unsigned>(race.get_current_place(member)));
        }
        strings.draw(place_font, col, text, cx, 192, 96.0f, 148.0f);
        // Lap housing (local 17,130) with its windows: completed laps
        // full in the lane colour, the lap in progress hatched, the remaining
        // windows in the theme's pending colour; the glass sits on top of all.
        if (housing)
        {
            al_draw_bitmap(housing, x0 + 17, 210, 0);
        }
        // Completed laps: every crossing after the departure scores one lap.
        size_t completed = (size > 0) ? std::min(size - 1, race.rounds) : 0;
        // One window per lap (N = race.rounds), fitted into the fixed 148 px
        // housing interior: N=3 reproduces the housing PNG's own three holes
        // exactly (44 px windows, 8 px gaps); other counts shrink or widen the
        // windows and centre the group inside the interior.
        int rounds = static_cast<int>(race.rounds);
        if (rounds > 0)
        {
            int gap_x = (rounds > 1) ? std::min(8, (148 - rounds) / (rounds - 1)) : 0;
            int ww = std::max(1, std::min(44, (148 - (rounds - 1) * gap_x) / rounds));
            int group_w = rounds * ww + (rounds - 1) * gap_x;
            int wx0 = x0 + 26 + (148 - group_w) / 2;
            for (int w = 0; w < rounds; ++w)
            {
                int wx = wx0 + w * (ww + gap_x);
                int wy = 218;
                // Bevel rim and the dark inner margin around the fill: the
                // wide bevel asset (a rounded end each side, long flat band
                // between) cut 1:1 from both ends — ww+3 px from the left
                // (left corner plus flat band) and ww+3 px from the right
                // (right corner plus flat band). Nothing is ever scaled, so
                // the rim stays pixel-exact at any window width.
                if (bevel)
                {
                    int cut = ww + 3;
                    al_draw_bitmap_region(bevel, 0, 0, cut, 25, wx - 3, wy - 3, 0);
                    al_draw_bitmap_region(bevel, al_get_bitmap_width(bevel) - cut, 0,
                                           cut, 25, wx, wy - 3, 0);
                }
                if (static_cast<size_t>(w) < completed)
                {
                    if (lap[slot])
                    {
                        al_draw_bitmap_region(lap[slot], 0, 0, ww, 19, wx, wy, 0);
                    }
                }
                else if (size > 0 && static_cast<size_t>(w) == completed)
                {
                    // The 148 px hatch mask carries the diagonal pattern; crop
                    // this window's slice from its left edge — always in range
                    // for any count/width, and the phase stays uniform.
                    if (hatch[slot])
                    {
                        al_draw_bitmap_region(hatch[slot], 0, 0, ww, 19, wx, wy, 0);
                    }
                }
                else
                {
                    al_draw_rectangle(wx, wy, wx + ww, wy + 19, pending, 1.0f);
                }
                if (glass)
                {
                    al_draw_bitmap_region(glass, 0, 0, ww, 19, wx, wy, 0);
                }
            }
            // Per-window glare: a white ~12 % box in the top area of each
            // window, drawn in a second pass after all windows so every
            // window gets its reflection regardless of fill state. Same
            // wide-asset trick as the bevel — the 120x6 strip cut 1:1 from
            // both ends (half the box width each, rounded corners included)
            // — because this Allegro build's primitives ignore the colour's
            // alpha channel, while bitmap blits honour the PNG's.
            if (glare && ww > 12)
            {
                int const W = ww - 4;                  // glare box width
                int const L = W / 2;                   // left cut (incl. left corner)
                for (int w = 0; w < rounds; ++w)
                {
                    int wx = wx0 + w * (ww + gap_x);
                    int wy = 218;
                    al_draw_bitmap_region(glare, 0, 0, L, 6, wx + 2, wy + 2, 0);
                    al_draw_bitmap_region(glare, al_get_bitmap_width(glare) - (W - L), 0,
                                          W - L, 6, wx + 2 + L, wy + 2, 0);
                }
            }
        }
        // Last lap (baseline 344, max width 164): a single dash until the
        // first scored lap. White, except amber when the last lap is a
        // personal best — only possible from the second lap on.
        ALLEGRO_COLOR lap_col = white;
        if (size < 2)
        {
            std::snprintf(text, sizeof(text), "-");
        }
        else
        {
            nanotime_t last = member.get_relative_last_time();
            if (size >= 3 && last == member.get_best_time())
            {
                lap_col = amber;
            }
            std::snprintf(text, sizeof(text), "%u:%02u.%02u",
                          static_cast<unsigned>(last / frequency / 60),
                          static_cast<unsigned>(last / frequency % 60),
                          static_cast<unsigned>(last * 100 / frequency % 100));
        }
        strings.draw(lap_font, lap_col, text, cx, 344, 60.0f, 164.0f);
        // Gap to the leader (baseline 451, max width 164, lane colour): empty
        // before the first scored lap and while in the lead.
        if (size >= 2 && race.get_current_place(member) != 1)
        {
            nanotime_t gap = race.timediff_to_first(member);
            if (gap == std::numeric_limits<nanotime_t>::max())
            {
                std::snprintf(text, sizeof(text), "+--.--");
            }
            else
            {
                std::snprintf(text, sizeof(text), "+%u.%02u",
                              static_cast<unsigned>(gap / frequency),
                              static_cast<unsigned>((gap * 100 / frequency) % 100));
            }
            strings.draw(gap_font, col, text, cx, 451, 64.0f, 164.0f);
        }
    }
}

result_view_t::result_view_t(const std::string & theme)
    : header(theme == "shoji" ? al_map_rgb(255, 229, 172)    // #FFE5AC, shoji.md
                               : al_map_rgb(255, 189, 64)),   // #FFBD40, pit-wall-led.md
      white(al_map_rgb(244, 246, 250)),            // #F4F6FA
      amber(al_map_rgb(255, 189, 64))              // #FFBD40
{
    std::string const mat = (theme == "shoji") ? "wood" : "steel";
    // Lane colour band, tinted per lane.
    ALLEGRO_BITMAP * band_mask = al_load_bitmap("build/themes/lane/band.png");
    for (int s = 0; s < 4; ++s)
    {
        if (band_mask) band[s] = tint_bitmap(band_mask, LANE_COLORS[s], 190, 12);
    }
    if (band_mask) al_destroy_bitmap(band_mask);
    // Sheen overlay (semi-transparent, stays untinted).
    sheen = al_load_bitmap(("build/themes/lane/" + mat + "-band-sheen.png").c_str());
    // Winner cup: remap the white/grey mask to gold at load time.
    {
        ALLEGRO_BITMAP * raw = al_load_bitmap("build/themes/lane/winner-cup.png");
        if (raw)
        {
            cup = al_create_bitmap(80, 68);
            ALLEGRO_BITMAP * prev = al_get_target_bitmap();
            al_set_target_bitmap(cup);
            for (int y = 0; y < 68; ++y)
            {
                for (int x = 0; x < 80; ++x)
                {
                    ALLEGRO_COLOR c = al_get_pixel(raw, x, y);
                    unsigned char r, g, b, a;
                    al_unmap_rgba(c, &r, &g, &b, &a);
                    if (a == 0) continue;
                    unsigned lum = (r + g + b) / 3;
                    // Body (pure white) → #FFCA50, handles + AA edges → #FFBF40.
                    ALLEGRO_COLOR out = (lum >= 248)
                        ? al_map_rgba(255, 202, 80, a)   // #FFCA50
                        : al_map_rgba(255, 191, 64, a);  // #FFBF40
                    al_put_pixel(x, y, out);
                }
            }
            al_set_target_bitmap(prev);
            al_destroy_bitmap(raw);
        }
    }
    // Record crown: remap the grayscale gradient to a gold gradient at load.
    {
        ALLEGRO_BITMAP * raw = al_load_bitmap("build/themes/lane/record-crown.png");
        if (raw)
        {
            crown = al_create_bitmap(32, 25);
            ALLEGRO_BITMAP * prev = al_get_target_bitmap();
            al_set_target_bitmap(crown);
            for (int y = 0; y < 25; ++y)
            {
                for (int x = 0; x < 32; ++x)
                {
                    ALLEGRO_COLOR c = al_get_pixel(raw, x, y);
                    unsigned char sr, sg, sb, sa;
                    al_unmap_rgba(c, &sr, &sg, &sb, &sa);
                    if (sa == 0) continue;
                    unsigned lum = (sr + sg + sb) / 3;
                    // Piecewise: ≤85 #E47B1A, 85–170 → #FFBF46, 170–255 → #FFF1B1.
                    unsigned char r, g, b;
                    if (lum <= 85)
                    {
                        r = 0xE4; g = 0x7B; b = 0x1A;
                    }
                    else if (lum <= 170)
                    {
                        unsigned t = (lum - 85) * 255 / 85;
                        r = (unsigned char)(0xE4 + (0xFF - 0xE4) * t / 255);
                        g = (unsigned char)(0x7B + (0xBF - 0x7B) * t / 255);
                        b = (unsigned char)(0x1A + (0x46 - 0x1A) * t / 255);
                    }
                    else
                    {
                        unsigned t = (lum - 170) * 255 / 85;
                        r = 0xFF;
                        g = (unsigned char)(0xBF + (0xF1 - 0xBF) * t / 255);
                        b = (unsigned char)(0x46 + (0xB1 - 0x46) * t / 255);
                    }
                    al_put_pixel(x, y, al_map_rgba(r, g, b, sa));
                }
            }
            al_set_target_bitmap(prev);
            al_destroy_bitmap(raw);
        }
    }
    title_font = al_load_font("build/themes/fonts/BarlowCondensed-Bold.ttf", 38, 0);
    label_font = al_load_font("build/themes/fonts/BarlowCondensed-Medium.ttf", 26, 0);
    place_font = al_load_font("build/themes/fonts/digit-tech.7.otf", 55, 0);
    total_font = al_load_font("build/themes/fonts/digit-tech.7.otf", 52, 0);
    best_font  = al_load_font("build/themes/fonts/digit-tech.7.otf", 54, 0);
    gap_font   = al_load_font("build/themes/fonts/digit-tech.7.otf", 56, 0);
    if (!title_font || !label_font || !place_font || !total_font || !best_font || !gap_font || !band[0])
    {
        std::cerr << "Error loading the result view images or fonts (theme '" << theme << "')." << std::endl;
    }
}

result_view_t::~result_view_t()
{
    for (int s = 0; s < 4; ++s)
    {
        if (band[s]) al_destroy_bitmap(band[s]);
    }
    if (sheen)  al_destroy_bitmap(sheen);
    if (cup)    al_destroy_bitmap(cup);
    if (crown)  al_destroy_bitmap(crown);
    if (title_font) al_destroy_font(title_font);
    if (label_font) al_destroy_font(label_font);
    if (place_font) al_destroy_font(place_font);
    if (total_font) al_destroy_font(total_font);
    if (best_font)  al_destroy_font(best_font);
    if (gap_font)   al_destroy_font(gap_font);
}

void result_view_t::draw(race_item const & race)
{
    if (!place_font || !total_font || !best_font || !gap_font || !label_font || !title_font)
    {
        return;
    }
    // Winner: the member with place 1 (all members finished here).
    size_t winner = 0;
    for (size_t i = 0; i < race.member_count(); ++i)
    {
        if (race.get_place(race.members[i]) == 1) { winner = i; break; }
    }
    nanotime_t winner_total = race.members[winner].get_absolut_last_time() - race.race_start_time;
    // Absolute-best lane: min get_best_time(); tie → earliest best-lap completion.
    size_t best_lane = 0;
    {
        nanotime_t best_time = std::numeric_limits<nanotime_t>::max();
        nanotime_t best_done = std::numeric_limits<nanotime_t>::max();
        for (size_t i = 0; i < race.member_count(); ++i)
        {
            race_data_item const & m = race.members[i];
            nanotime_t bt = m.get_best_time();
            if (bt >= std::numeric_limits<nanotime_t>::max()) continue;
            // When was this driver's best lap completed (absolute time)?
            nanotime_t done = std::numeric_limits<nanotime_t>::max();
            for (size_t k = 1; k < m.round_times.size(); ++k)
            {
                if (m.round_times[k] - m.round_times[k - 1] == bt)
                {
                    done = std::min(done, m.round_times[k]);
                }
            }
            if (bt < best_time || (bt == best_time && done < best_done))
            {
                best_time = bt;
                best_done = done;
                best_lane = i;
            }
        }
    }
    // ERGEBNIS title in the header (BarlowCondensed-Bold 38, tracking +2).
    draw_tracked_text(title_font, header, "ERGEBNIS",
                      400.0f, 54.0f - al_get_font_ascent(title_font), 2.0f);
    for (size_t i = 0; i < race.member_count(); ++i)
    {
        race_data_item const & member = race.members[i];
        size_t slot = member._slot;
        ALLEGRO_COLOR col = LANE_COLORS[slot];
        // Physical slot column, like lane_stack_t.
        int x0 = 200 * static_cast<int>(slot);
        int cx = x0 + 100;
        // Lane colour band with the sheen overlay (local 5,0).
        if (band[slot]) al_draw_bitmap(band[slot], x0 + 5, 80, 0);
        if (sheen)      al_draw_bitmap(sheen, x0 + 5, 80, 0);
        char text[16];
        unsigned place = static_cast<unsigned>(race.get_place(member));
        // Placement with dot (Digi 55, max 80, baseline 149, lane colour).
        std::snprintf(text, sizeof(text), "%u.", place);
        strings.draw(place_font, col, text, cx, 149, 55.0f, 80.0f);
        // GESAMT label (BarlowCondensed-Medium 26, white, baseline 181).
        al_draw_textf(label_font, white, cx, 181.0f - al_get_font_ascent(label_font),
                      ALLEGRO_ALIGN_CENTRE, "GESAMT");
        // Total time (Digi 52, max 164, baseline 240, lane colour).
        nanotime_t total = member.get_absolut_last_time() - race.race_start_time;
        std::snprintf(text, sizeof(text), "%u:%02u.%02u",
                      static_cast<unsigned>(total / frequency / 60),
                      static_cast<unsigned>(total / frequency % 60),
                      static_cast<unsigned>(total * 100 / frequency % 100));
        strings.draw(total_font, col, text, cx, 240, 52.0f, 164.0f);
        // BESTE RUNDE / BESTZEIT label (BarlowCondensed-Medium 26, baseline 291).
        if (i == best_lane)
        {
            // BESTZEIT in amber, centred at local X 119 (not 100).
            al_draw_textf(label_font, amber, x0 + 119, 291.0f - al_get_font_ascent(label_font),
                          ALLEGRO_ALIGN_CENTRE, "BESTZEIT");
            // Record crown (32x25, lane-local 35,188 → screen (200i+35, 268)).
            if (crown) al_draw_bitmap(crown, x0 + 35, 268, 0);
        }
        else
        {
            al_draw_textf(label_font, white, cx, 291.0f - al_get_font_ascent(label_font),
                          ALLEGRO_ALIGN_CENTRE, "BESTE RUNDE");
        }
        // Best lap time (Digi 54, max 164, baseline 351, always white).
        nanotime_t best = member.get_best_time();
        if (best >= std::numeric_limits<nanotime_t>::max())
        {
            std::snprintf(text, sizeof(text), "-");
        }
        else
        {
            std::snprintf(text, sizeof(text), "%u:%02u.%02u",
                          static_cast<unsigned>(best / frequency / 60),
                          static_cast<unsigned>(best / frequency % 60),
                          static_cast<unsigned>(best * 100 / frequency % 100));
        }
        strings.draw(best_font, white, text, cx, 351, 54.0f, 164.0f);
        // Winner cup (place 1) or ABSTAND label + gap (places 2+).
        if (place == 1)
        {
            if (cup) al_draw_bitmap(cup, x0 + 60, 392, 0);
        }
        else
        {
            // ABSTAND label (BarlowCondensed-Medium 26, white, baseline 404).
            al_draw_textf(label_font, white, cx, 404.0f - al_get_font_ascent(label_font),
                          ALLEGRO_ALIGN_CENTRE, "ABSTAND");
            // Gap to the winner (Digi 56, max 164, baseline 464, lane colour).
            nanotime_t gap = total - winner_total;
            std::snprintf(text, sizeof(text), "+%u.%02u",
                          static_cast<unsigned>(gap / frequency),
                          static_cast<unsigned>((gap * 100 / frequency) % 100));
            strings.draw(gap_font, col, text, cx, 464, 56.0f, 164.0f);
        }
    }
}

void themed_layout_t::draw(race_item const & race, nanotime_t now)
{
    // Result view: once the last driver has finished, the per-lane number
    // stack switches to the result view. TODO: align this with the
    // gate-open moment (+2900 ms after the last finish).
    bool show_results = race.all_finished();
    background.draw(show_results);
    clock.draw(race, now);
    if (show_results)
    {
        results.draw(race);
    }
    else
    {
        lanes.draw(race);
    }
}

namespace {

// Cell width of one LED-string character in em units (general.md section 3,
// "LED set"): digits and the placeholder dash 0.625, dot 0.20, colon 0.22,
// plus 0.46 times the font size. The cells give the pen rhythm; the font
// provides every glyph, punctuation centred in its cell.
float led_cell_width(char c)
{
    switch (c)
    {
    case '.': return 0.20f;
    case ':': return 0.22f;
    case '+': return 0.46f;
    default:  return 0.625f;
    }
}

}

led_strings_t::led_strings_t()
    : scratch(nullptr)
{
}

led_strings_t::~led_strings_t()
{
    if (scratch) al_destroy_bitmap(scratch);
}

void led_strings_t::ensure_scratch(int w, int h)
{
    if (scratch && al_get_bitmap_width(scratch) >= w && al_get_bitmap_height(scratch) >= h)
    {
        return;
    }
    if (scratch)
    {
        al_destroy_bitmap(scratch);
    }
    scratch = al_create_bitmap(w, h);
    if (!scratch)
    {
        std::cerr << "Error creating the LED string scratch surface." << std::endl;
    }
}

void led_strings_t::draw_cells(ALLEGRO_FONT *font, ALLEGRO_COLOR col, const char *text,
                               float x0, float baseline_y, float font_size)
{
    // al_draw_text's y is the top of the ascent box, so the baseline sits at
    // y + ascent; convert the shared baseline once.
    float y_top = baseline_y - al_get_font_ascent(font);
    float pen_x = x0;
    for (const char *p = text; *p; ++p)
    {
        char c = *p;
        float cell = led_cell_width(c) * font_size;
        char s[2] = {c, '\0'};
        if (c == '.' || c == ':' || c == '+')
        {
            // Punctuation: the font's own hard-edged glyph, centred in its
            // cell. The font keeps '.' ':' '+' symmetric about their pen
            // centre, so centre-aligned drawing centres the ink.
            al_draw_textf(font, col, pen_x + cell / 2.0f, y_top,
                          ALLEGRO_ALIGN_CENTRE, "%s", s);
        }
        else
        {
            // Digits and the placeholder dash: the font's own glyph, pen at the
            // cell's left edge, so the font's metrics place the ink (the
            // seven-segment '1' stays right-aligned in its cell).
            al_draw_textf(font, col, pen_x, y_top, ALLEGRO_ALIGN_LEFT, "%s", s);
        }
        pen_x += cell;
    }
}

void led_strings_t::draw(ALLEGRO_FONT *font, ALLEGRO_COLOR col, const char *text,
                         float x_center, float y_baseline, float font_size, float max_width)
{
    if (!font || !text)
    {
        return;
    }
    // Natural width: the sum of the cell widths (general.md section 3).
    float natural = 0.0f;
    for (const char *p = text; *p; ++p)
    {
        natural += led_cell_width(*p) * font_size;
    }
    float scale_x = 1.0f;
    if (natural > max_width && natural > 0.0f)
    {
        scale_x = max_width / natural;
    }
    float drawn_width = natural * scale_x;
    float x0 = x_center - drawn_width / 2.0f;
    if (scale_x >= 1.0f)
    {
        // Fits: centred at natural width, baseline unchanged.
        draw_cells(font, col, text, x0, y_baseline, font_size);
        return;
    }
    // Too wide: render the string at natural width into the scratch surface and
    // blit it width-only scaled to exactly max_width. The baseline never moves:
    // the scratch surface's baseline sits at its ascent line.
    int sw = static_cast<int>(std::ceil(natural));
    int ascent = al_get_font_ascent(font);
    int descent = al_get_font_descent(font);
    ensure_scratch(sw, ascent + descent);
    if (!scratch)
    {
        // No surface: fall back to the uncompressed draw.
        draw_cells(font, col, text, x_center - natural / 2.0f, y_baseline, font_size);
        return;
    }
    ALLEGRO_BITMAP *previous = al_get_target_bitmap();
    al_set_target_bitmap(scratch);
    al_clear_to_color(al_map_rgba(0, 0, 0, 0));
    draw_cells(font, col, text, 0.0f, static_cast<float>(ascent), font_size);
    al_set_target_bitmap(previous);
    al_draw_scaled_bitmap(scratch, 0, 0, sw, ascent + descent,
                          x0, y_baseline - static_cast<float>(ascent),
                          drawn_width, ascent + descent, 0);
}
