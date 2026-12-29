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

#ifndef LED_STRIPE_H
#define LED_STRIPE_H

#include <cstddef>
#include <cstdint>
#include <vector>

#ifdef LEDSTRIPE
extern "C" {
#include "ws2811.h"
}
extern ws2811_t *ws2811;
struct led_stripe_t
{
    bool _dirty = false;
    uint32_t * begin()              {return ws2811->channel[0].leds;}
    uint32_t * end()                {return ws2811->channel[0].leds + ws2811->channel[0].count;}
    uint32_t const * begin() const  {return ws2811->channel[0].leds;}
    uint32_t const * end()   const  {return ws2811->channel[0].leds + ws2811->channel[0].count;}
    size_t size() const             {return ws2811->channel[0].count;}
    void render()                   {if (_dirty){ws2811_render(ws2811);_dirty = false;}}
    uint32_t        & operator[] (size_t index)      {return ws2811->channel[0].leds[index];}
    uint32_t const  & operator[] (size_t index) const{return ws2811->channel[0].leds[index];}
};
#else
struct led_stripe_t
{
    bool _dirty;
    std::vector<uint32_t> _leds = std::vector<uint32_t>(10);
    uint32_t * begin()              {return _leds.data();}
    uint32_t * end()                {return _leds.data() + _leds.size();}
    uint32_t const * begin() const  {return _leds.data();}
    uint32_t const * end()   const  {return _leds.data() + _leds.size();}
    size_t size() const             {return _leds.size();}
    void render(){_dirty = false;}
    uint32_t        & operator[] (size_t index)     {return _leds[index];}
    uint32_t const  & operator[] (size_t index)const{return _leds[index];}
};
#endif

#endif
