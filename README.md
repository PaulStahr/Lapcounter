# Lapcounter

![Splash screen](images/splash.png)

![Arcade race screen](images/race-arcade.png)

This is an manual how to build a lapcounter for slotcars with the raspberry pi.
This project contains an example how to built a Photoelectric barrier and a small program for the raspberry pi which covers the main functionality. For a complete documentation have a look into https://github.com/PaulStahr/Lapcounter/blob/master/doc/documentation.pdf

## Developer notes

Notes for people continuing the work, not a user manual.

### Code map

- `src/main.cpp`: the bulk of the app — display, menus, race loop.
- `src/themes.cpp/.h`: the race screen layouts (classic, Pit Wall LED, Shoji) — times table, car sprites, starting lights, start signal and finish gates. Dumb renderers: the race loop in main.cpp owns all timing and state.
- `src/options.cpp/.h`: `options.txt` parsing and write-back.
- `src/tournee_plan*.cpp`: race schedule generation (brute force / approximation).
- `src/server.cpp`: the web UI (cpp-httplib).
- `src/input.cpp`: the input handler that ties sources to the event queue.

### Build

- `make program` builds the desktop binary, `make programpi` the Raspberry Pi one. The Makefile switches on `uname -m`: armv7l adds `-DLEDSTRIPE` and links wiringPi plus the WS2811 LED stripe.
- C++14 with Allegro 5 (primitives/ttf/font/audio/addons), boost_thread, OpenMP.
- Theme artwork: SVG sources in `ai-export/` are rendered to PNG under `build/themes/` with inkscape (a make target per SVG). The theme fonts live in `fonts/` and are loaded directly. The visual spec for the layouts lives in `ai-export/layout/`.
- Third-party code (cpp-httplib, Nayuki qrcodegen) is vendored in `third_party/` on purpose: the build must work offline at race venues. Update by re-vendoring and committing.

### One event stream for all input

Every screen consumes the same destinations (DUP/DDOWN/DLEFT/DRIGHT/DENTER/DBACK/DSENSOR0..3). Three sources feed them — keep new input paths converting into these instead of inventing new ones:

- Raspberry Pi: GPIO rising-edge interrupts via wiringPi (`-DRASPBERRY_PI`).
- Desktop keyboard: arrows navigate, Enter selects, Esc goes back, keys 1-4 act as the four sensors.
- Web UI on port 2223: POST `/api/control` accepts enter/down/up/left/right/escape/sensor1-4, GET `/api/status` returns the race state as JSON. The menu shows a scannable QR code with the URL.

### Race model semantics

- Crossings = laps + 1: the first crossing only starts the race; an N-lap race finishes on the (N+1)-th crossing.
- The start signal (Startampel) runs on a fixed sequence; all-green lands exactly on `race_start_time`, so a crossing before green is a false start. All layouts render the same state (owned by the race loop) in their own style, and the web API publishes it.
- `sensorN` maps to slot N-1.
- Car body colours are defined in code (`CAR_COLORS` in main.cpp), matched to the car sprites; they are not sampled from the bitmaps.

### Configuration

- `options.txt` is `key:value`; it is only rewritten when the user saves from the in-app options menu.
- Adding an option means: a field in `options_t` (src/options.h), a name constant plus parse and write-back lines in src/options.cpp, a key in options.txt, and a guard where it is used (mostly main.cpp).
- `layout` (0 Classic / 1 Arcade / 2 Japanese) and `race_font` (0 classic / 1 Digi-Tech) select the race screen preset and the race-number font; they are changed in the "UI Settings" screen reached from the options menu.
- `start_lights` (0 Preset / 1 Classic / 2 Arcade / 3 Japanese) picks the starting-lights look independently of the race screen: 0 follows `layout` (classic layout → countdown band, arcade → Pit Wall LED frame, japanese → Shoji frame), the other values force one look. The UI Settings screen exposes it as a "Starting lights" row; a stale options.txt without the key behaves as Preset.
- Toggleable display elements (`debug_overlay`, `sensor_flash`, `round_rects`, `car_sprites`, `place_badges`) are three-state: `preset`, `true` or `false` in options.txt (the parser also accepts `yes`/`on`/`no`/`off`). `preset` follows the layout preset's default (`preset_defaults` in src/options.h), so a stale options.txt with missing or unfamiliar keys keeps working: it resolves to the preset instead of falling back to false. The UI Settings screen exposes each element as a preset/on/off row plus a "Set to preset defaults" reset.

### Testing

- `make test` runs the scripts in `scripts/` (sound, screenshot, race screenshot, click test) against the built binary.
- `make race-view-shot` regenerates `images/race-arcade.png`, the arcade race screen screenshot at the top of this file; the crossing intervals come from a fixed-seed RNG, so the lap times vary naturally while the recorded race state stays reproducible.
- They run headless on an X display (Xvfb :99) and assume the app window is 800x480 at (0,0); click_test.sh additionally needs python3-xlib.
- The scripts drive races through the web API — that is the easiest way to reproduce race states without any hardware.
