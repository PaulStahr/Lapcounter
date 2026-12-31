#ifndef MAIN_H
#define MAIN_H

#include "input.h"
#include "led_stripe.h"
#include "query_performance_counter.h"

#include <allegro5/allegro.h>

#include <vector>
#include <string>

class player_t;
class race_item;
struct options_t;
class RaceStateStore;
struct RaceStatus;

// --- globals shared with the race themes (defined in main.cpp) ---
extern options_t opt;
extern RaceStateStore race_store;
extern race_item *global_race;
extern nanotime_t frequency;
extern int display_width;
extern int display_height;
extern ALLEGRO_FONT *font;
extern ALLEGRO_FONT *font_small;
extern ALLEGRO_FONT *font_big;
extern ALLEGRO_FONT *font_digitech;       // Digi-Tech 7 race numbers, same sizes as above
extern ALLEGRO_FONT *font_digitech_small;
extern ALLEGRO_FONT *font_digitech_big;
extern ALLEGRO_COLOR FOREGROUND_COLOR;
extern ALLEGRO_COLOR BACKGROUND_COLOR;
extern ALLEGRO_COLOR SELECTION_COLOR;
extern ALLEGRO_COLOR COLOR_RED;
extern ALLEGRO_COLOR COLOR_GREEN;
extern ALLEGRO_BITMAP *car_bitmaps[4];
extern ALLEGRO_COLOR CAR_COLORS[4];

// race helpers (defined in main.cpp)
RaceStatus make_race_status(race_item const & race);
void play_event(const std::string & event, float volume_scale = 1.0f);
uint32_t mix_col(uint32_t a, uint32_t b, uint8_t fade);
int divf(int64_t n, uint64_t d);
nanotime_t ticks_for_ms(size_t ms);
ALLEGRO_BITMAP * load_bitmap_at_size(const char * file, int width, int height);

ALLEGRO_DISPLAY* init(InputHandler &);
int splash_screen(InputHandler &, led_stripe_t &);
int menu(InputHandler &, led_stripe_t &);
int fast_race(InputHandler &, led_stripe_t &);
int tournee(InputHandler &);
int racing_loop (uint8_t runden, std::vector<bool> const & activated, led_stripe_t &, InputHandler & handler);
int options(InputHandler & input);
int ui_settings(InputHandler & input);
int tournee_race(tournee_plan* tp);
void print_time(size_t format, nanotime_t time, std::ostream & out);
void draw_time(ALLEGRO_FONT const *font, ALLEGRO_COLOR const & color, float x, float y, int flags, size_t format, nanotime_t time);
void draw_ptime(ALLEGRO_FONT const *font, ALLEGRO_COLOR const & color, float x, float y, int flags, size_t format, nanotime_t time);
int show_tournee_plan(tournee_plan &tp, tournee_plan_creator* tpc);

#endif
