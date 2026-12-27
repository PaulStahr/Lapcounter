# Lapcounter

![Splash screen](images/splash.png)

This is an manual how to build a lapcounter for slotcars with the raspberry pi.
This project contains an example how to built a Photoelectric barrier and a small program for the raspberry pi which covers the main functionality. For a complete documentation have a look into https://github.com/PaulStahr/Lapcounter/blob/master/doc/documentation.pdf

## Developer notes

Notes for people continuing the work, not a user manual.

### Code map

- `src/main.cpp`: the bulk of the app — display, menus, race loop, drawing.
- `src/options.cpp/.h`: `options.txt` parsing and write-back.
- `src/tournee_plan*.cpp`: race schedule generation (brute force / approximation).
- `src/server.cpp`: the web UI (cpp-httplib).
- `src/input.cpp`: the input handler that ties sources to the event queue.

### Build

- `make program` builds the desktop binary, `make programpi` the Raspberry Pi one. The Makefile switches on `uname -m`: armv7l adds `-DLEDSTRIPE` and links wiringPi plus the WS2811 LED stripe.
- C++14 with Allegro 5 (primitives/ttf/font/audio/addons), boost_thread, OpenMP.
- Third-party code (cpp-httplib, Nayuki qrcodegen) is vendored in `third_party/` on purpose: the build must work offline at race venues. Update by re-vendoring and committing.

### One event stream for all input

Every screen consumes the same destinations (DUP/DDOWN/DLEFT/DRIGHT/DENTER/DBACK/DSENSOR0..3). Three sources feed them — keep new input paths converting into these instead of inventing new ones:

- Raspberry Pi: GPIO rising-edge interrupts via wiringPi (`-DRASPBERRY_PI`).
- Desktop keyboard: arrows navigate, Enter selects, Esc goes back, keys 1-4 act as the four sensors.
- Web UI on port 2223: POST `/api/control` accepts enter/down/up/left/right/escape/sensor1-4, GET `/api/status` returns the race state as JSON. The menu shows a scannable QR code with the URL.

### Race model semantics

- Crossings = laps + 1: the first crossing only starts the race; an N-lap race finishes on the (N+1)-th crossing.
- `sensorN` maps to slot N-1.
- Car body colours are defined in code (`CAR_COLORS` in main.cpp), matched to the car sprites; they are not sampled from the bitmaps.

### Configuration

- `options.txt` is `key:value`; it is only rewritten when the user saves from the in-app options menu.
- Adding an option means: a field in `options_t` (src/options.h), a name constant plus parse and write-back lines in src/options.cpp, a key in options.txt, and a guard where it is used (mostly main.cpp).
- Known pre-existing bugs in the save path of src/options.cpp, deliberately left alone: `max_player` is also written once with the `debug_overlay` value, and uint8_t fields are streamed as raw bytes.

### Testing

- `make test` runs the scripts in `scripts/` (sound, screenshot, race screenshot, click test) against the built binary.
- They run headless on an X display (Xvfb :99) and assume the app window is 800x480 at (0,0); click_test.sh additionally needs python3-xlib.
- The scripts drive races through the web API — that is the easiest way to reproduce race states without any hardware.
