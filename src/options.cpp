#include "options.h"

#include <string>
#include <algorithm>
#include <istream>
#include <ostream>

namespace opt_string
{
const char* led_stripe_start    = "led_stripe_start";
const char* led_stripe_prestart = "led_stripe_prestart";
const char* led_stripe_white    = "led_stripe_white";
const char* debug_overlay       = "debug_overlay";
const char* led_stripe_count    = "led_stripe_count";
const char* color_error         = "color_error";
const char* color_foreground    = "color_foreground";
const char* color_background    = "color_background";
const char* color_selection     = "color_selection";
const char* input_pin_          = "input_pin_";
const char* max_player          = "max_player";
const char* sensor_flash        = "sensor_flash";
const char* round_rects         = "round_rects";
const char* car_sprites         = "car_sprites";
const char* place_badges        = "place_badges";
const char* layout              = "layout";
const char* race_font           = "race_font";
}

std::istream & operator >> (std::istream & input, options_t & opt)
{
    std::string line;
    while (getline (input,line))
    {
        auto seperator = std::find(line.begin(), line.end(), ':');
        if (seperator != line.end())
        {
            std::string name(line.begin(), seperator);
            std::string value(seperator + 1, line.end());
            if (name == opt_string::led_stripe_prestart)    {opt._led_stripe_prestart = std::strtol(value.c_str(), nullptr, 16);}
            else if (name == opt_string::led_stripe_start)  {opt._led_stripe_start  = std::strtol(value.c_str(), nullptr, 16);}
            else if (name == opt_string::led_stripe_white)  {opt._led_stripe_white  = std::strtol(value.c_str(), nullptr, 16);}
            else if (name == opt_string::led_stripe_count)  {opt._led_stripe_count  = std::strtol(value.c_str(), nullptr, 10);}
            else if (name == opt_string::debug_overlay)     {opt._debug_overlay     = value == "true";}
            else if (name == opt_string::color_error)       {opt._color_error       = std::strtol(value.c_str(), nullptr, 16);}
            else if (name == opt_string::color_foreground)  {opt._color_foreground  = std::strtol(value.c_str(), nullptr, 16);}
            else if (name == opt_string::color_background)  {opt._color_background  = std::strtol(value.c_str(), nullptr, 16);}
            else if (name == opt_string::color_selection)   {opt._color_selection   = std::strtol(value.c_str(), nullptr, 16);}
            else if (name == opt_string::max_player)        {opt._max_player        = (uint8_t)(std::strtoul(value.c_str(), nullptr, 10) & 0xFF);}
            else if (name == opt_string::sensor_flash)      {opt._sensor_flash      = value == "true";}
            else if (name == opt_string::round_rects)       {opt._round_rects       = value == "true";}
            else if (name == opt_string::car_sprites)        {opt._car_sprites       = value == "true";}
            else if (name == opt_string::place_badges)       {opt._place_badges      = value == "true";}
            else if (name == opt_string::layout)             {opt._layout            = std::strtoul(value.c_str(), nullptr, 10) & 0xFF;}
            else if (name == opt_string::race_font)          {opt._race_font         = std::strtoul(value.c_str(), nullptr, 10) & 0xFF;}
            else
            {
                for (size_t i = 0; i < opt._input_pin.size(); ++i)
                {
                    if (name == opt_string::input_pin_ + std::to_string(i))
                    {
                        opt._input_pin[i] = (uint8_t)(std::strtoul(value.c_str(), nullptr, 10) & 0xFF);
                        break;
                    }
                }
            }
        }
    }
    return input;
}

std::ostream & operator << (std::ostream & out, options_t const & opt)
{
    out << std::dec;
    out << opt_string::debug_overlay        << ':' << (opt._debug_overlay ? "true" : "false") << std::endl;
    out << opt_string::led_stripe_count     << ':' << opt._led_stripe_count << std::endl;
    out << std::hex;
    out << opt_string::led_stripe_prestart  << ':' << opt._led_stripe_prestart << std::endl;
    out << opt_string::led_stripe_start     << ':' << opt._led_stripe_start << std::endl;
    out << opt_string::led_stripe_white     << ':' << opt._led_stripe_white << std::endl;
    out << opt_string::color_error          << ':' << opt._color_error      << std::endl;
    out << opt_string::color_foreground     << ':' << opt._color_foreground << std::endl;
    out << opt_string::color_background     << ':' << opt._color_background << std::endl;
    out << opt_string::color_selection      << ':' << opt._color_selection  << std::endl;
    out << std::dec;
    out << opt_string::max_player           << ':' << (unsigned)opt._max_player       << std::endl;
    out << opt_string::sensor_flash         << ':' << (opt._sensor_flash ? "true" : "false") << std::endl;
    out << opt_string::round_rects          << ':' << (opt._round_rects ? "true" : "false") << std::endl;
    out << opt_string::car_sprites           << ':' << (opt._car_sprites ? "true" : "false") << std::endl;
    out << opt_string::place_badges          << ':' << (opt._place_badges ? "true" : "false") << std::endl;
    out << opt_string::layout                 << ':' << (unsigned)opt._layout << std::endl;
    out << opt_string::race_font               << ':' << (unsigned)opt._race_font << std::endl;
    out << std::dec;
    for (size_t i = 0; i < opt._input_pin.size(); ++i)
    {
        out << opt_string::input_pin_ << std::to_string(i) << ':' << (unsigned)opt._input_pin[i] << std::endl;
    }
    return out;
}
